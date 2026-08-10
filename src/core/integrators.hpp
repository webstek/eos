// *********************************************************************************************
/// @file integrators.hpp
/// @version 0.12
/// @date 2026-08-10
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
#include "core/scene.hpp"

#include <vector>

namespace eos {

class PathIntegrator; // forward declaration

// *********************************************************************************************
/// @section integrator structs and enums

/// @brief integrator type enum for runtime instantiation
enum PathIntegratorType { DIRECT_ILLUM, SURF_RADIANCE, VOL_RADIANCE, SURF_VOL_RADIANCE };

/// @brief integrator config
struct PathIntegratorConfig {
  PathIntegratorType type;         ///< integrator type to use
  u32                max_segments; ///< maximum number of segments per path

  /// @brief creates an integrator from the current configuration
  std::unique_ptr<PathIntegrator> instantiate(ReqPtr<Scene> scene) const;
};

/// @brief bundle of samplers needed for ray integration
struct PathIntegratorSamplers {
  PureRandomR1 rr;         ///< russian roulette
  PureRandomR1 light;      ///< light selection
  PureRandomR2 area_light; ///< point on area light
  PureRandomR1 lobe;       ///< bxdf lobe selection
  PureRandomR2 scatter;    ///< bxdf or phase function scattering direction
  PureRandomR3 transfer;   ///< radiative transfer

  static inline PathIntegratorSamplers seed(const N2 &px, u32 n_sample, u64 base) {
    return PathIntegratorSamplers{PureRandomR1(hash(px.x, px.y, n_sample, 1, base)),
        PureRandomR1(hash(px.x, px.y, n_sample, 2, base)),
        PureRandomR2(hash(px.x, px.y, n_sample, 3, base)),
        PureRandomR1(hash(px.x, px.y, n_sample, 4, base)),
        PureRandomR2(hash(px.x, px.y, n_sample, 5, base)),
        PureRandomR3(hash(px.x, px.y, n_sample, 6, base))};
  }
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
  virtual Radiance Li(const Ray &ray, PathIntegratorSamplers &samplers) const = 0;
};

/// @brief direct illumination integration only
class DIPathIntegrator : public PathIntegrator {
public:
  using PathIntegrator::PathIntegrator;
  Radiance Li(const Ray &ray, PathIntegratorSamplers &samplers) const override;
};

/// @brief surface scattering radiance integrator
class SurfaceRadiancePathIntegrator : public PathIntegrator {
  u32 max_segs; ///< maximum number of segments to integrate

public:
  SurfaceRadiancePathIntegrator(ReqPtr<Scene> scene, u32 N)
      : PathIntegrator(scene), max_segs(N) {}
  Radiance Li(const Ray &ray, PathIntegratorSamplers &samplers) const override;
};

/// @brief volume scattering radiance integrator
class VolumeRadiancePathIntegrator : public PathIntegrator {
  u32 max_segs; ///< maximum number of segments to integrate
  // TransmittanceSampler Tr_sampler; ///< transmittance sampler

public:
  VolumeRadiancePathIntegrator(ReqPtr<Scene> scene, u32 N)
      : PathIntegrator(scene), max_segs(N) {}
  Radiance Li(const Ray &ray, PathIntegratorSamplers &samplers) const override;
};

} // namespace eos
