// *********************************************************************************************
/// @file integrators.hpp
/// @version 0.20
/// @date 2026-08-21
/// @author Kyle Webster
/// @brief PathIntegrator definitions
// ******************************
#pragma once

#include "base/transport.hpp"
#include "base/utils.hpp"
#include "core/aggregates.hpp"
#include "core/film.hpp"
#include "core/lights.hpp"
#include "core/lightsamplers.hpp"
#include "core/numsamplers.hpp"
#include "core/primitive.hpp"
#include "core/scatteringfunctions.hpp"
#include "core/scene.hpp"

#include <vector>

namespace eos {

class PathIntegrator; // forward declaration

// *********************************************************************************************
/// @section integrator structs and enums

/// @brief integrator type enum for runtime instantiation
enum PathIntegratorType {
  DIRECT_ILLUM,
  SURF_SCATTERING,
  VOL_SCATTERING,
  SURF_VOL_SCATTERING,
  BIDIRECTIONAL_SURF_SCATTERING,
};

/// @brief integrator config
struct PathIntegratorConfig {
  PathIntegratorType type;         ///< integrator type to use
  u32                max_segments; ///< maximum number of segments per path

  /// @brief creates an integrator from the current configuration
  std::unique_ptr<PathIntegrator> instantiate(ReqPtr<Scene> scene) const;
};

// *********************************************************************************************
/// @section path integrator definitions

/// @brief path integrator base class
class PathIntegrator {
protected:
  ReqPtr<Camera>             camera;          ///< scene camera
  ReqPtr<Aggregate>          aggregate;       ///< scene aggregate
  LightSampler               light_sampler;   ///< light sampler
  std::vector<ReqPtr<Light>> infinite_lights; ///< environment and directional lights

public:
  virtual ~PathIntegrator() = default;
  PathIntegrator(ReqPtr<Scene> scene)
      : camera(scene->getCamera()), aggregate(scene->aggregates[0].get()),
        light_sampler(scene->lights) {
    for (const auto &light : scene->lights) {
      if (light->infinite) { infinite_lights.push_back(light.get()); }
    }
  }

  /// @brief integrates differential irradiance along a ray
  virtual Radiance Li(const Ray &ray, NumSampler &sampler) const = 0;

  /// @brief integrates a sample contribution into a stratum of the film
  virtual void integrate(Film *film, const N2 &stratum, NumSampler &sampler) const {
    // generate camera sample
    const R4 xi      = sampler.R4();
    const R2 uv_film = {
      (stratum.x + xi.x) / film->px.w, (film->px.h - stratum.y - xi.y) / film->px.h};
    const R2 U_lens = {xi.z, xi.w};

    const CameraSampleCtx cs_ctx     = {uv_film, U_lens};
    const auto            cam_sample = camera->sampleRay(cs_ctx);
    const Radiance        L          = Li(cam_sample.ray, sampler) * cam_sample.weight;
    film->splat(stratum.x, stratum.y, L.val);
  }
};

/// @brief direct illumination integration only
class DIPathIntegrator : public PathIntegrator {
public:
  using PathIntegrator::PathIntegrator;
  Radiance Li(const Ray &ray, NumSampler &sampler) const override;
};

/// @brief surface scattering radiance integrator
class SurfaceScatteringPathIntegrator : public PathIntegrator {
  u32 max_segs; ///< maximum number of segments to integrate

public:
  SurfaceScatteringPathIntegrator(ReqPtr<Scene> scene, u32 N)
      : PathIntegrator(scene), max_segs(N) {}
  Radiance Li(const Ray &ray, NumSampler &sampler) const override;
};

/// @brief volume scattering radiance integrator
class VolumeScatteringPathIntegrator : public PathIntegrator {
  u32 max_segs; ///< maximum number of segments to integrate

public:
  VolumeScatteringPathIntegrator(ReqPtr<Scene> scene, u32 N)
      : PathIntegrator(scene), max_segs(N) {}

  Radiance Li(const Ray &ray, NumSampler &sampler) const override;
  Radiance sampleLd(const LightSampleCtx &ctx, const Vec3 &w_o, const PhaseFunction &pf,
    ReqPtr<Medium> medium, NumSampler &sampler) const;
};

/// @brief surface and volume scattering path integrator
class SurfVolScatteringPathIntegrator : public PathIntegrator {
  u32 max_segs;

public:
  SurfVolScatteringPathIntegrator(ReqPtr<Scene> scene, u32 N)
      : PathIntegrator(scene), max_segs(N) {}

  Radiance Li(const Ray &ray, NumSampler &sampler) const override;
  Radiance Li(const Ray &ray, u8 channel, NumSampler &sampler) const;
  Radiance sampleLd(const LightSampleCtx &ctx, const Vec3 &w_o, const ScatteringFunction &sf,
    ReqPtr<Medium> medium, const Medium *transmission_medium, NumSampler &sampler,
    const Attenuation &beta_p, const R3 &p_p, u8 channel) const;
};

// *********************************************************************************************
/// @section bidirectional integrators

/// @brief type of path vertex
enum VertexType { CAMERA, SURFACE, MEDIUM, LIGHT };

/// @brief type of subpath
enum SubpathType { LIGHT, CAMERA };

/// @brief path information at a vertex
struct PathVertex {
  VertexType type;  ///< vertex type
  Pnt3       p;     ///< position of the vertex
  Basis      basis; ///< tangent space at vertex
  union {
    Attenuation f;  ///< bxdf attenuation for this vertex
    Attenuation We; ///< emitted importance from camera vertex
    Radiance    Le; ///< emitted radiance from light vertex
  };
  union {
    R1 dPdProjSig_o; ///< projected solid angle pdf of outgoing direction
    R1 dPdA_cam;     ///< area measure pdf of camera vertex position
  };
  union {
    R1 dPdProjSig_i; ///< projected solid angle pdf of incoming direction
    R1 dPdA_light;   ///< area measure pdf of light vertex position
  };
  union {
    ScatteringFunction sf;     ///< scattering function at interior vertex
    OptPtr<Camera>     camera; ///< camera for importance evaluation at camera vertex
    OptPtr<Light>      light;  ///< light for radiance evaluation at light vertex
  };
  bool delta_scatter; ///< delta scattering event flag
};
using PathVertices = std::vector<PathVertex>;

/// @brief wrapper for full path indexing
struct ConnectedSubpaths {
  const PathVertices &cam_verts;
  const PathVertices &light_verts;
  const u32           n_C;
  const u32           n_L;
  const u32           N;

  ConnectedSubpaths(const PathVertices &_cam_verts, const PathVertices &_light_verts)
      : cam_verts(_cam_verts), light_verts(_light_verts), n_C(_cam_verts.size()),
        n_L(_light_verts.size()), N(n_C + n_L) {}

  /// @brief gets the tth camera vertex of the connected subpaths
  inline const PathVertex &z(u32 t) const {
    if (t < n_C) {
      return cam_verts[t];
    } else {
      return light_verts[n_L - 1 - (t - n_C)];
    }
  }

  /// @brief gets the sth light vertex of the connected subpaths
  inline const PathVertex &y(u32 s) const {
    if (s < n_L) {
      return light_verts[s];
    } else {
      return cam_verts[n_C - 1 - (s - n_L)];
    }
  }
};

/// @brief table of subpath attenuation factors
struct SubpathAttenuations {
  const SubpathType        type;
  const ConnectedSubpaths  path;
  std::vector<Attenuation> alpha;

  SubpathAttenuations(SubpathType _type, ConnectedSubpaths _path)
      : type(_type), path(_path), alpha(_path.N) {
    Attenuation alpha_i = 1;
    alpha.push_back(alpha_i);
    for (u32 i = 2; i < path.N; i++) {
      if (type == SubpathType::LIGHT) {
        auto y_i = path.y(i);
        alpha_i *= y_i.f / y_i.dPdProjSig_o;
      } else { // SubpathType::CAMERA
        auto z_i = path.z(i);
        alpha_i *= z_i.f / z_i.dPdProjSig_i;
      }
      alpha.push_back(alpha_i);
    }
  }

  inline const Attenuation &operator[](u32 i) const { return alpha[i]; }
};

/// @brief connects vertex z1 to y1 without testing visibility, z1 and y1 must not be endpoints
inline Attenuation connectVertices(
  const PathVertex &z0, PathVertex &z1, PathVertex &y1, const PathVertex &y0) {
  // cannot connect with delta scatter endpoints
  assert(!z1.delta_scatter);
  assert(!y1.delta_scatter);

  // get connection geometry
  const Vec3 u   = y1.p - z1.p;
  const Vec3 wz  = z1.basis.toBasis(u).normalized();
  const Vec3 wy  = y1.basis.toBasis(-u).normalized();
  const Vec3 wz0 = z1.basis.toBasis(z0.p - z1.p).normalized();
  const Vec3 wy0 = y1.basis.toBasis(y0.p - y1.p).normalized();

  // check if f_z is zero
  const Attenuation f_z =
    z1.sf.type == SFType::BXDF ? bxdf::f(z1.sf.bxdf, wz, wz0) : pf::phi(z1.sf.pf, wz, wz0);
  if (!f_z.nonzero()) { return 0; }

  // check if f_y is zero
  const Attenuation f_y =
    y1.sf.type == SFType::BXDF ? bxdf::f(y1.sf.bxdf, wy0, wy) : pf::phi(y1.sf.pf, wy0, wy);
  if (!f_y.nonzero()) { return 0; }

  // compute geometry term (assuming visibility)
  R1 G = R1(1) / u.normSquared();
  if (z1.type == VertexType::SURFACE) { G *= abs(wz.z); }
  if (y1.type == VertexType::SURFACE) { G *= abs(wy.z); }

  // set vertex projected solid-angle pdfs for connected subpath
  z1.dPdProjSig_i = z1.sf.type == SFType::BXDF ? bxdf::pdfDir(z1.sf.bxdf, wz, wz0) / abs(wz.z)
                                               : pf::pdfDir(z1.sf.pf, wz, wz0);
  z1.dPdProjSig_o = z1.sf.type == SFType::BXDF ? bxdf::pdfDir(z1.sf.bxdf, wz0, wz) / abs(wz0.z)
                                               : pf::pdfDir(z1.sf.pf, wz0, wz);
  y1.dPdProjSig_i = y1.sf.type == SFType::BXDF ? bxdf::pdfDir(y1.sf.bxdf, wy0, wy) / abs(wy0.z)
                                               : pf::pdfDir(y1.sf.pf, wy0, wy);
  y1.dPdProjSig_o = y1.sf.type == SFType::BXDF ? bxdf::pdfDir(y1.sf.bxdf, wy, wy0) / abs(wy.z)
                                               : pf::pdfDir(y1.sf.pf, wy, wy0);

  return f_z * G * f_y;
}

/// @brief bidirectional path integrator
class SurfBPTIntegrator : public PathIntegrator {
  u32 max_cam_segs;
  u32 max_light_segs;

public:
  SurfBPTIntegrator(ReqPtr<Scene> scene, u32 N_cam, u32 N_light)
      : PathIntegrator(scene), max_cam_segs(N_cam), max_light_segs(N_light) {}

  PathVertices sampleCameraSubpath(
    const CameraRaySample &cam_sample, NumSampler &sampler) const;
  PathVertices sampleLightSubpath(const LightSampleCtx &ctx, NumSampler &sampler) const;
  void         randomWalk(PathVertices &verts, const Ray &ray, NumSampler &sampler,
    TransportType transport_sample_type) const;

  void contributeTwoOrThreeVertexPaths(
    Film *film, const N2 &px, const CameraRaySample &c_sample) const;
  void contributeFourOrMoreVertexPaths(Film *film, const N2 &px, const PathVertices &cam_verts,
    const PathVertices &light_verts) const;

  /// @warning BPT integrator does not use Li(ray, sampler) method
  Radiance Li(const Ray &ray, NumSampler &sampler) const override { return 0; }

  void integrate(Film *film, const N2 &stratum, NumSampler &sampler) const override {
    // generate camera subpath
    const R4 xi      = sampler.R4();
    const R2 uv_film = {
      (stratum.x + xi.x) / film->px.w, (film->px.h - stratum.y - xi.y) / film->px.h};
    const R2 U_lens = {xi.z, xi.w};

    const CameraSampleCtx cs_ctx     = {uv_film, U_lens};
    const auto            cam_sample = camera->sampleRay(cs_ctx);

    // add contribution from two or three vertex paths
    contributeTwoOrThreeVertexPaths(film, stratum, cam_sample);

    // generate subpaths with at least 2 vertices each
    const auto           cam_subpath   = sampleCameraSubpath(cam_sample, sampler);
    const LightSampleCtx ls_ctx        = camera->getLightSampleCtx(U_lens);
    const auto           light_subpath = sampleLightSubpath(ls_ctx, sampler);

    // add contribution from all connection strategies for 4 or more vertex paths
    contributeFourOrMoreVertexPaths(film, stratum, cam_subpath, light_subpath);
  }
};

} // namespace eos
