// *********************************************************************************************
/// @file integrators.hpp
/// @version 0.30
/// @date 2026-11-19
/// @author Kyle Webster
/// @brief PathIntegrator definitions
// ******************************
#pragma once

#include "base/spectra.hpp"
#include "base/transport.hpp"
#include "base/utils.hpp"
#include "core/aggregates.hpp"
#include "core/film.hpp"
#include "core/lights.hpp"
#include "core/lightsamplers.hpp"
#include "core/numsamplers.hpp"
#include "core/primitive.hpp"
#include "core/scattering.hpp"
#include "core/scene.hpp"

#include <vector>

namespace eos {

class PathIntegrator; // forward declaration

// *********************************************************************************************
/// @section integrator structs and enums

/// @brief integrator type enum for runtime instantiation
enum PathIntegratorType { DIRECT, SPT, VPT, SVPT, SBPT, BPT };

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
enum VertexType {
  CAMERA     = 0,
  LIGHT      = 1,
  SURFACE    = 2,
  MEDIUM     = 4,
  SCATTERING = SURFACE | MEDIUM
};

/// @brief type of subpath
enum SubpathType { LIGHT_SUBPATH, CAMERA_SUBPATH };

/// @brief path information at a vertex
struct PathVertex {
  VertexType type;  ///< vertex type
  Pnt3       p;     ///< position of the vertex
  Basis      basis; ///< tangent space at vertex
  union {
    Radiance Le_0; ///< emission from light vertex
    R1       We_0; ///< area component of importance from camera vertex
  };
  union {
    Attenuation f;    ///< bxdf attenuation for this vertex
    Attenuation Le_1; ///< directional attenuation of radiance from light vertex
    R1          We_1; ///< directional importance from camera vertex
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

  /// @brief camera vertex constructor
  PathVertex(const Pnt3 &_p, const Basis &_basis, const R1 &_We_0, const R1 &_We_1,
    R1 _dPdA_cam, R1 _dPdProjSig_i, OptPtr<Camera> _camera)
      : type(VertexType::CAMERA), p(_p), basis(_basis), We_0(_We_0), We_1(_We_1),
        dPdA_cam(_dPdA_cam), dPdProjSig_i(_dPdProjSig_i), camera(_camera),
        delta_scatter(false) {}

  /// @brief light vertex constructor
  /// @note Le_1 is always set to 1, making all lights lambertian emitters
  PathVertex(const Pnt3 &_p, const Basis &_basis, const Radiance &_Le, R1 _dPdProjSig_o,
    R1 _dPdA_light, OptPtr<Light> _light)
      : type(VertexType::LIGHT), p(_p), basis(_basis), Le_0(_Le), Le_1(1),
        dPdProjSig_o(_dPdProjSig_o), dPdA_light(_dPdA_light), light(_light),
        delta_scatter(false) {}

  /// @brief surface vertex constructor
  PathVertex(const Pnt3 &_p, const Basis &_basis, const Attenuation &_f, R1 _dPdProjSig_o,
    R1 _dPdProjSig_i, const BxDF &_bxdf, bool _delta_scatter)
      : type(VertexType::SURFACE), p(_p), basis(_basis), f(_f), dPdProjSig_o(_dPdProjSig_o),
        dPdProjSig_i(_dPdProjSig_i), sf(_bxdf), delta_scatter(_delta_scatter) {}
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
      : type(_type), path(_path), alpha(_path.N + 1) {
    // alpha_0
    alpha[0] = 1;

    // alpha_1
    if (type == SubpathType::LIGHT_SUBPATH) {
      alpha[1] = path.y(0).Le_0 / path.y(0).dPdA_light;
    } else { // SubpathType::CAMERA_SUBPATH
      alpha[1] = path.z(0).We_0 / path.z(0).dPdA_cam;
    }

    // alpha_2
    if (type == SubpathType::LIGHT_SUBPATH) {
      alpha[2] = alpha[1] * path.y(0).Le_1 / path.y(0).dPdProjSig_o;
    } else { // SubpathType::CAMERA_SUBPATH
      alpha[2] = alpha[1] * path.z(0).We_1 / path.z(0).dPdProjSig_i;
    }
    Attenuation alpha_i = alpha[2];

    for (u32 i = 3; i <= path.N; i++) {
      if (type == SubpathType::LIGHT_SUBPATH) {
        auto y_i = path.y(i - 2);
        alpha_i *= y_i.f / y_i.dPdProjSig_o;
      } else { // SubpathType::CAMERA_SUBPATH
        auto z_i = path.z(i - 2);
        alpha_i *= z_i.f / z_i.dPdProjSig_i;
      }
      alpha[i] = (alpha_i);
    }
  }

  inline const Attenuation &operator[](u32 i) const { return alpha[i]; }
};

/// @brief table of subpath geometry factors
struct SubpathGeometryFactors {
  const ConnectedSubpaths path;
  std::vector<R1>         G;

  SubpathGeometryFactors(const ConnectedSubpaths &_path) : path(_path), G(_path.N - 1) {
    for (u32 i = 0; i < path.N - 1; i++) { // edge from x_i to x_i+1=y
      const auto x   = path.y(i);
      const auto y   = path.y(i + 1);
      Vec3       u   = y.p - x.p;
      const R1   d2  = u.normSquared();
      R1         G_i = 1 / d2;
      u /= sqrt(d2);
      if (x.type == VertexType::SURFACE) { G_i *= abs(u % x.basis.e2); }
      if (y.type == VertexType::SURFACE) { G_i *= abs(u % y.basis.e2); }
      G[i] = G_i;
    }
  }

  inline R1 operator[](u32 s) const { return G[s]; } // Geometry factor between s, s+1
};

/// @brief MIS weight table
struct SubpathMISWeights {
  const ConnectedSubpaths       path;
  const SubpathGeometryFactors &G;
  R1                            w;

  SubpathMISWeights(const ConnectedSubpaths &_path, const SubpathGeometryFactors &_G)
      : path(_path), G(_G) {
    u32 s       = path.n_L;
    R1  p_s     = 1; // prob(s); arbitrarily set p_s to 1 since we use ratios p_i/p_s
    R1  inv_w_s = p_s;
    R1  p_i     = p_s;
    for (i32 i = (i32)s - 1; i >= 2; i--) { // weights for techniques with less light vertices
      R1 delta_mask = 1;
      if (i == 0) {
        delta_mask = path.y(1).delta_scatter ? 0 : 1;
        R1 pdf_Ai  = path.y(1).delta_scatter ? 1 : path.y(1).dPdProjSig_i * G[0];
        p_i *= pdf_Ai / path.y(0).dPdA_light;
      } else if (i == path.N - 1) {
        delta_mask = path.z(1).delta_scatter ? 0 : 1;
        R1 pdf_Ao  = path.z(1).delta_scatter ? 1 : path.z(1).dPdProjSig_o * G[path.N - 2];
        p_i *= path.z(0).dPdA_cam / pdf_Ao;
      } else {
        delta_mask = path.y(i - 1).delta_scatter ? 0 : 1;
        delta_mask *= path.y(i).delta_scatter ? 0 : 1;
        R1 pdf_Ao = path.y(i - 1).delta_scatter ? 1 : path.y(i - 1).dPdProjSig_o * G[i - 1];
        R1 pdf_Ai = path.y(i + 1).delta_scatter ? 1 : path.y(i + 1).dPdProjSig_i * G[i];
        p_i *= pdf_Ai / pdf_Ao;
      }
      inv_w_s += delta_mask * p_i;
    }
    p_i = p_s;
    for (u32 i = s + 1; i < path.N - 2; i++) { // weights for techniques with more light verts
      R1 delta_mask = 1;
      if (i == path.N - 1) {
        delta_mask = path.z(1).delta_scatter ? 0 : 1;
        R1 pdf_Ao  = path.z(1).delta_scatter ? 1 : path.z(1).dPdProjSig_o * G[path.N - 2];
        p_i *= pdf_Ao / path.z(0).dPdA_cam;
      } else if (i == 0) {
        delta_mask = path.y(1).delta_scatter ? 0 : 1;
        R1 pdf_Ai  = path.y(1).delta_scatter ? 1 : path.y(1).dPdProjSig_i * G[0];
        p_i *= path.y(0).dPdA_light / pdf_Ai;
      } else {
        delta_mask = path.y(i - 1).delta_scatter ? 0 : 1;
        delta_mask *= path.y(i).delta_scatter ? 0 : 1;
        R1 pdf_Ao = path.y(i - 1).delta_scatter ? 1 : path.y(i - 1).dPdProjSig_o * G[i - 1];
        R1 pdf_Ai = path.y(i + 1).delta_scatter ? 1 : path.y(i + 1).dPdProjSig_i * G[i];
        p_i *= pdf_Ao / pdf_Ai;
      }
      inv_w_s += delta_mask * p_i;
    }
    w = 1 / inv_w_s;
  }

  /// @brief full path density for light subpath with s vertices
  inline R1 prob(u32 s) const {
    R1 p_L = 1;
    if (s > 0) { p_L *= path.y(0).dPdA_light; }
    for (u32 i = 2; i <= s; i++) { p_L *= path.y(i - 2).dPdProjSig_o * G[i - 2]; }

    const u32 t   = path.N - s;
    R1        p_C = 1;
    if (t > 0) { p_C *= path.z(0).dPdA_cam; }
    for (u32 i = 2; i <= t; i++) { p_C *= path.z(i - 2).dPdProjSig_i * G[path.N - i]; }

    return p_L * p_C;
  }
};

/// @brief connects vertex z1 to y1 without testing visibility, z1 and y1 must not be endpoints
inline Attenuation connectVertices(
  const PathVertex &z0, PathVertex &z1, PathVertex &y1, const PathVertex &y0) {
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
  z1.f *= f_z;

  // check if f_y is zero
  const Attenuation f_y =
    y1.sf.type == SFType::BXDF ? bxdf::f(y1.sf.bxdf, wy0, wy) : pf::phi(y1.sf.pf, wy0, wy);
  if (!f_y.nonzero()) { return 0; }
  y1.f *= f_y;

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

  return z1.f * G * y1.f;
}

/// @brief bidirectional path integrator
class SurfBPTIntegrator : public PathIntegrator {
  u32 max_cam_segs;
  u32 max_light_segs;

  bool sampleCameraSubpath(
    PathVertices &cam_subpath, const CameraRaySample &cam_sample, NumSampler &sampler) const;
  bool sampleLightSubpath(PathVertices &light_subpath, ReqPtr<Light> light,
    const LightLeSample &Le_sample, NumSampler &sampler) const;
  bool randomWalk(PathVertices &verts, const Ray &ray, NumSampler &sampler,
    TransportType transport_sample_type) const;

  Radiance sampleLd(LightSampleCtx &prev_light_ctx, const InstanceInteraction intr,
    const Vec3 &u, R1 U_light, const R2 &U_Li) const;
  Radiance contributeNoDoubleDiffuseScatterNorCDSLPaths(
    const CameraRaySample &c_sample, NumSampler &sampler) const;
  Radiance contributeDoubleDiffuseScatterPaths(
    PathVertices &cam_verts, PathVertices &light_verts) const;
  void contributeCDSLPaths(
    Film *film, const LightLeSample &Le_sample, NumSampler &sampler) const;

public:
  SurfBPTIntegrator(ReqPtr<Scene> scene, u32 N_cam, u32 N_light)
      : PathIntegrator(scene), max_cam_segs(N_cam), max_light_segs(N_light) {}

  /// @warning BPT integrator does not use Li(ray, sampler) method
  Radiance Li(const Ray &ray, NumSampler &sampler) const override { return 0; }

  void integrate(Film *film, const N2 &stratum, NumSampler &sampler) const override {
    // generate camera sample
    const R4 xi      = sampler.R4();
    const R2 uv_film = {
      (stratum.x + xi.x) / film->px.w, (film->px.h - stratum.y - xi.y) / film->px.h};
    const R2 U_lens = {xi.z, xi.w};

    const CameraSampleCtx cs_ctx     = {uv_film, U_lens};
    const auto            cam_sample = camera->sampleRay(cs_ctx);

    // generate light sample
    const LightSampleCtx ls_ctx       = camera->getLightSampleCtx(cam_sample.p_lens);
    const auto           light_sample = light_sampler.sampleLight(ls_ctx, sampler.R1());
    const R4             U_Le         = sampler.R4();
    if (!light_sample) { // spp++, exit
      film->stratumSampled(stratum.x, stratum.y);
      return;
    }

    // sample ray from light source
    auto Le_sample = light_sample->light->sampleLe(U_Le);
    Le_sample.dPdA *= light_sample->pmf;

    contributeCDSLPaths(film, Le_sample, sampler);

    Radiance L = 0;
    L += contributeNoDoubleDiffuseScatterNorCDSLPaths(cam_sample, sampler);

    PathVertices cam_subpath;
    if (sampleCameraSubpath(cam_subpath, cam_sample, sampler)) {
      PathVertices light_subpath;
      if (sampleLightSubpath(light_subpath, light_sample->light, Le_sample, sampler)) {
        L += contributeDoubleDiffuseScatterPaths(cam_subpath, light_subpath);
      }
    }

    film->splat(stratum.x, stratum.y, L.val);
  }
};

// *********************************************************************************************
/// @subsection SurfVolBPT Integrator

/// @subsubsection Subpath Vertices

/// @brief camera vertex fields
struct CameraVertexInfo {
  R1             W_e0;
  R1             W_e1;
  R1             dPdA;
  R1             dPdSig_i;
  R1             alphaC_1;
  ReqPtr<Camera> camera;

  CameraVertexInfo(const CameraRaySample &s, ReqPtr<Camera> _camera)
      : W_e0(s.W_e0), W_e1(s.W_e1), dPdA(s.dPdA), dPdSig_i(s.dPdProjSig), alphaC_1(W_e0 / dPdA),
        camera(_camera) {}
};

/// @brief light vertex fields
struct LightVertexInfo {
  Radiance      L_e0;
  R1            L_e1;
  R1            dPdA;
  R1            dPdSig_o;
  Radiance      alphaL_1;
  ReqPtr<Light> light;

  LightVertexInfo(const LightLeSample &ls, ReqPtr<Light> _light)
      : L_e0(ls.L_e), L_e1(1), dPdA(ls.dPdA), dPdSig_o(ls.dPdProjSig), alphaL_1(L_e0 / dPdA),
        light(_light) {}
};

/// @brief interior vertex fields
struct ScatteringVertexInfo {
  Attenuation           throughput;
  R1                    dPdSig_o;
  R1                    dPdSig_i;
  ScatteringInteraction intr;

  ScatteringVertexInfo(const ScatteringInteraction &_intr, const Attenuation &alpha)
      : throughput(alpha), dPdSig_o(1), dPdSig_i(1), intr(_intr) {}
  ScatteringVertexInfo(
    const ScatteringInteraction &_intr, const Attenuation &alpha, R1 _dPdSig_o, R1 _dPdSig_i)
      : throughput(alpha), dPdSig_o(_dPdSig_o), dPdSig_i(_dPdSig_i), intr(_intr) {}

  inline ScatteringFunction sf() const {
    return intr.type == SFType::BXDF ? ScatteringFunction(intr.surf.bxdf)
                                     : ScatteringFunction(intr.medi.pf.val);
  }
};

/// @brief vertex of a subpath
struct SubpathVertex {
  VertexType type;  ///< subpath vertex type
  Pnt3       p;     ///< world-space vertex point
  Basis      basis; ///< basis at p
  union {
    CameraVertexInfo     c_info;
    LightVertexInfo      l_info;
    ScatteringVertexInfo v_info;
  }; ///< info for each vertex type

  SubpathVertex(const CameraRaySample &cs, ReqPtr<Camera> camera)
      : type(VertexType::CAMERA), p(cs.ray.o), basis(cs.basis), c_info(cs, camera) {}
  SubpathVertex(const LightLeSample &ls, ReqPtr<Light> light)
      : type(VertexType::LIGHT), p(ls.ray.o), basis(ls.basis), l_info(ls, light) {}
  SubpathVertex(VertexType _type, const Pnt3 &_p, const Basis &_basis,
    const ScatteringInteraction &intr, const Attenuation &alpha)
      : type(_type), p(_p), basis(_basis), v_info(intr, alpha) {}
  SubpathVertex(VertexType _type, const Pnt3 &_p, const Basis &_basis,
    const ScatteringInteraction &intr, const Attenuation &alpha, R1 dPdSig_o, R1 dPdSig_i)
      : type(_type), p(_p), basis(_basis), v_info(intr, alpha, dPdSig_o, dPdSig_i) {}

  /// @brief delta-scattering vertex boolean
  inline bool delta() const {
    switch (type) {
    case VertexType::LIGHT:
      return false;
    case VertexType::CAMERA:
      return false;
    case VertexType::SCATTERING:
      return v_info.intr.delta;
    case VertexType::SURFACE:
      return v_info.intr.delta;
    case VertexType::MEDIUM:
      return v_info.intr.delta;
    }
  }

  /// @brief true if vertex is on a surface
  inline bool onSurface() const {
    switch (type) {
    case VertexType::LIGHT:
      return !l_info.light->delta;
    case VertexType::CAMERA:
      return true;
    case VertexType::SCATTERING:
      return v_info.intr.type == SFType::BXDF;
    case VertexType::SURFACE:
      return true;
    case VertexType::MEDIUM:
      return false;
    }
  }
};
using Subpath = std::vector<SubpathVertex>; ///< Subpath is just a vector of vertices

/// @brief geometric factor between vertices
inline R1 G(const SubpathVertex &x0, const SubpathVertex &x1) {
  const Vec3 l   = x1.p - x0.p;
  const R1   d2  = l.normSquared();
  const R1   d   = sqrt(d2);
  const Vec3 u   = l / d;
  const Vec3 w_0 = x0.basis.toBasis(u);
  const Vec3 w_1 = x1.basis.toBasis(-u);
  R1         G   = 1.f / d2;
  if (x0.onSurface()) { G *= abs(w_0.z); }
  if (x1.onSurface()) { G *= abs(w_1.z); }
  return G;
}

/// @brief Bidirectional integrator using prefix path connections + surf. & vol. scattering
class BPTIntegrator : public PathIntegrator {
  static constexpr R1 MAX_CONTRIB = 1e2; ///< maximum individual contribution

  u32 max_segs;            ///< maximum path segments
  u32 lsubp_per_csubp = 3; ///< light subpaths per camera subpath

  /// @section private member functions

  void sampleCameraSubpath(Subpath &cam_subpath, const CameraRaySample &cam_sample, u8 channel,
    R1 lambda, NumSampler &sampler) const;
  void sampleLightSubpath(Subpath &light_subpath, ReqPtr<Light> light,
    const LightLeSample &Le_sample, u8 channel, R1 lambda, NumSampler &sampler) const;
  void randomWalk(Subpath &verts, const Ray &ray, u8 channel, R1 lambda, NumSampler &sampler,
    TransportType transport_sample_type) const;

  R1 misWeight(
    u32 s, const Subpath &y, const LightSampleCtx &l_ctx, u32 t, const Subpath &z) const;
  /// @note t=0 case is invalid as paths cannot hit the camera directly
  Radiance connectSubpathPrefix(Film *film, const N2 &px, u32 s, const Subpath &y,
    const LightSampleCtx &l_ctx, u32 t, const Subpath &z, const Attenuation &lambda_weight,
    NumSampler &sampler) const;

  /// @brief transmittance for a distance d_max along a ray
  Attenuation transmittance(const Ray &ray, R1 d_max, NumSampler &sampler) const;

public:
  BPTIntegrator(ReqPtr<Scene> scene, u32 N) : PathIntegrator(scene), max_segs(N) {}

  /// @warning BPTIntegrator does not use Li(ray, sampler) method
  inline Radiance Li(const Ray &ray, NumSampler &sampler) const override { return 0; }

  inline void integrate(Film *film, const N2 &px, NumSampler &sampler) const override {
    // choose primary channel for volume sampling
    const u8 channel = min(static_cast<u8>(3 * sampler.R1()), 2);

    // choose wavelength for dispersion
#if defined(EOS_SPECTRAL)
    const R1          lmda   = cmf.sample(sampler.R1());
    const Attenuation w_lmda = cie1931NormalizedCMF(lmda) / cmf.pdf(lmda);
#else
    const R1          lmda   = 0;
    const Attenuation w_lmda = 1;
#endif

    // generate camera sample
    const R4 xi      = sampler.R4();
    const R2 uv_film = {(px.x + xi.x) / film->px.w, (film->px.h - px.y - xi.y) / film->px.h};
    const R2 U_lens  = {xi.z, xi.w};
    const CameraSampleCtx cs_ctx     = {uv_film, U_lens};
    const auto            cam_sample = camera->sampleRay(cs_ctx);
    const LightSampleCtx  ls_ctx     = camera->getLightSampleCtx(cam_sample.p_lens);

    Radiance L = 0;

    // generate camera subpath
    Subpath c_subp;
    sampleCameraSubpath(c_subp, cam_sample, channel, lmda, sampler);

    // no light subpath contributions (s=0)
    const Subpath no_subp;
    for (u32 t = 1; t <= c_subp.size(); t++) {
      if (t - 1 <= max_segs) {
        L += connectSubpathPrefix(film, px, 0, no_subp, ls_ctx, t, c_subp, w_lmda, sampler);
      }
    }

    Radiance L_connection = 0;
    for (u32 l = 0; l < lsubp_per_csubp; l++) { // for light subpaths per camera subpath
      // generate light sample
      const auto light_sample = light_sampler.sampleLight(ls_ctx, sampler.R1());
      const R4   U_Le         = sampler.R4();
      if (!light_sample) { // spp++, exit
        film->stratumSampled(px.x, px.y);
        return;
      }
      auto Le_sample = light_sample->light->sampleLe(U_Le);
      Le_sample.dPdA *= light_sample->pmf;

      // generate light subpath
      Subpath l_subp;
      sampleLightSubpath(l_subp, light_sample->light, Le_sample, channel, lmda, sampler);

      // connect all combinations of subpath prefixes
      for (u32 s = 1; s <= l_subp.size(); s++) {
        for (u32 t = 1; t <= c_subp.size(); t++) {
          if (s + t - 1 <= max_segs) {
            L_connection +=
              connectSubpathPrefix(film, px, s, l_subp, ls_ctx, t, c_subp, w_lmda, sampler);
          }
        }
      }
    }
    L += L_connection / static_cast<R1>(lsubp_per_csubp);
    L *= w_lmda;
    const R1 m = L.supNorm();
    film->splat(px.x, px.y, m > MAX_CONTRIB ? (L * MAX_CONTRIB / m).val : L.val);
    film->imageSampled();
  }
};

} // namespace eos
