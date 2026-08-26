// *********************************************************************************************
/// @file integrators.hpp
/// @version 0.16
/// @date 2026-08-16
/// @author Kyle Webster
/// @brief PathIntegrator definitions
// ******************************
#pragma once

#include "base/transport.hpp"
#include "base/utils.hpp"
#include "core/aggregates.hpp"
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
enum PathIntegratorType { DIRECT_ILLUM, SURF_SCATTERING, VOL_SCATTERING, SURF_VOL_SCATTERING };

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
  ReqPtr<Aggregate>          aggregate;       ///< scene aggregate
  LightSampler               light_sampler;   ///< light sampler
  std::vector<ReqPtr<Light>> infinite_lights; ///< environment and directional lights

public:
  virtual ~PathIntegrator() = default;
  PathIntegrator(ReqPtr<Scene> scene)
      : aggregate(scene->aggregates[0].get()), light_sampler(scene->lights) {
    for (const auto &light : scene->lights) {
      if (light->infinite) { infinite_lights.push_back(light.get()); }
    }
  }

  /// @brief integrates differential irradiance along a ray
  virtual Radiance Li(const Ray &ray, NumSampler &sampler) const = 0;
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
  VertexType         type;
  Attenuation        beta;
  R3                 pdf_next;
  R3                 pdf_prev;
  ScatteringFunction sf;
  bool               delta_scatter;
};

/// @brief information about the camera subpath
struct CamSubpath {};

/// @brief information about the light subpath
struct LightSubpath {};

/// @brief bidirectional path integrator
class SurfBPTIntegrator : public PathIntegrator {
  u32 max_cam_segs;
  u32 max_light_segs;

public:
  SurfBPTIntegrator(ReqPtr<Scene> scene, u32 N_cam, u32 N_light)
      : PathIntegrator(scene), max_cam_segs(N_cam), max_light_segs(N_light) {}

  Radiance     Li(const Ray &ray, NumSampler &sampler) const override;
  CamSubpath   sampleCameraSubpath(const Ray &ray, NumSampler &sampler) const;
  LightSubpath sampleLightSubpath(ReqPtr<Light> light, NumSampler &sampler) const;
};

} // namespace eos
