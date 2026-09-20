// *********************************************************************************************
/// @file integrators.hpp
/// @version 0.19
/// @date 2026-08-20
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

/// @brief path information at a vertex
struct PathVertex {
  VertexType type; ///< vertex type
  Pnt3       p;    ///< position of the vertex
  Nrm3       n;    ///< normal at vertex (not set for medium vertex)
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
  u32                 s; ///< number of camera vertices, can be greater than n_c
  u32                 t; ///< number of light vertices, can be greater than n_l
  u32                 n; ///< total number of vertices, s+t
  const PathVertices &cam_verts;
  const PathVertices &light_verts;

  /// @brief gets the ith camera vertex of the connected subpaths
  inline const PathVertex &y(u32 i) const {
    if (i < cam_verts.size()) {
      return cam_verts[i];
    } else {
      return light_verts[t - (i - cam_verts.size())];
    }
  }

  /// @brief gets the ith light vertex of the connected subpaths
  inline const PathVertex &z(u32 i) const {
    if (i < light_verts.size()) {
      return light_verts[i];
    } else {
      return cam_verts[s - (i - light_verts.size())];
    }
  }
};

/// @brief bidirectional path integrator
class SurfBPTIntegrator : public PathIntegrator {
  u32 max_cam_segs;
  u32 max_light_segs;

public:
  SurfBPTIntegrator(ReqPtr<Scene> scene, u32 N_cam, u32 N_light)
      : PathIntegrator(scene), max_cam_segs(N_cam), max_light_segs(N_light) {}

  PathVertices sampleCameraSubpath(const CameraSampleCtx &ctx, NumSampler &sampler) const;
  PathVertices sampleLightSubpath(const LightSampleCtx &ctx, NumSampler &sampler) const;
  void         randomWalk(PathVertices &verts, const Ray &ray, NumSampler &sampler,
    TransportType transport_sample_type) const;
  void         splatPaths(Film *film, const N2 &stratum, const PathVertices &cam_verts,
    const PathVertices &light_verts) const;

  /// @brief incoming radiance from a path formed by connecting camera and light subpaths
  Radiance Li(const ConnectedSubpaths &path) const;
  /// @warning BPT integrator does not use Li(ray, sampler) method
  Radiance Li(const Ray &ray, NumSampler &sampler) const override { return 0; }

  void integrate(Film *film, const N2 &stratum, NumSampler &sampler) const override {
    // generate camera subpath
    const R4 xi      = sampler.R4();
    const R2 uv_film = {
      (stratum.x + xi.x) / film->px.w, (film->px.h - stratum.y - xi.y) / film->px.h};
    const R2 U_lens = {xi.z, xi.w};

    const CameraSampleCtx cs_ctx      = {uv_film, U_lens};
    const auto            cam_subpath = sampleCameraSubpath(cs_ctx, sampler);

    // generate light subpath
    const LightSampleCtx ls_ctx        = camera->getLightSampleCtx(U_lens);
    const auto           light_subpath = sampleLightSubpath(ls_ctx, sampler);

    // add contribution from all possible subpaths
    splatPaths(film, stratum, cam_subpath, light_subpath);
  }
};

} // namespace eos
