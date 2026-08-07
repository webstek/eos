// *********************************************************************************************
/// @file integrators.hpp
/// @version 0.11
/// @date 2026-08-07
/// @author Kyle Webster
/// @brief Integrator definitions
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

class Integrator; // forward declaration

// *********************************************************************************************
/// @section integrator structs and enums

/// @brief integrator type enum for runtime instantiation
enum IntegratorType { DIRECT_ILLUM, SURF_RADIANCE, VOL_RADIANCE, SURF_VOL_RADIANCE };

/// @brief integrator config
struct IntegratorConfig {
  IntegratorType type;         ///< integrator type to use
  u32            max_segments; ///< maximum number of segments per path

  /// @brief creates an integrator from the current configuration
  std::unique_ptr<Integrator> instantiate(ReqPtr<Scene> scene) const;
};

/// @brief bundle of samplers needed for ray integration
struct IntegratorSamplers {
  R1Sampler rr;         ///< russian roulette
  R1Sampler light;      ///< light selection
  R2Sampler area_light; ///< point on area light
  R1Sampler lobe;       ///< bxdf lobe selection
  R2Sampler scatter;    ///< bxdf or phase function scattering direction
  R1Sampler transfer;   ///< radiative transfer

  static inline IntegratorSamplers seed(const N2 &px, u32 n_sample, u64 base) {
    return IntegratorSamplers{R1Sampler(hash(px.x, px.y, n_sample, 1, base)),
        R1Sampler(hash(px.x, px.y, n_sample, 2, base)),
        R2Sampler(hash(px.x, px.y, n_sample, 3, base)),
        R1Sampler(hash(px.x, px.y, n_sample, 4, base)),
        R2Sampler(hash(px.x, px.y, n_sample, 5, base)),
        R1Sampler(hash(px.x, px.y, n_sample, 6, base))};
  }
};

// *********************************************************************************************
/// @section integrator definitions

/// @brief integrator base class
class Integrator {
protected:
  ReqPtr<Aggregate>          aggregate;       ///< scene aggregate
  LightSampler               light_sampler;   ///< light sampler
  std::vector<ReqPtr<Light>> infinite_lights; ///< environment and directional lights

public:
  virtual ~Integrator() = default;
  Integrator(ReqPtr<Scene> scene)
      : aggregate(scene->aggregates[0].get()), light_sampler(scene->lights) {
    for (const auto &light : scene->lights) {
      if (light->infinite) { infinite_lights.push_back(light.get()); }
    }
  }

  /// @brief integrates differential irradiance along a ray
  virtual Radiance Li(const Ray &ray, IntegratorSamplers &samplers) const = 0;
};

/// @brief direct illumination integration only
class DIIntegrator : public Integrator {
public:
  using Integrator::Integrator;
  Radiance Li(const Ray &ray, IntegratorSamplers &samplers) const override;
};

/// @brief surface scattering radiance integrator
class SurfaceRadianceIntegrator : public Integrator {
  u32 max_segs; ///< maximum number of segments to integrate

public:
  SurfaceRadianceIntegrator(ReqPtr<Scene> scene, u32 N) : Integrator(scene), max_segs(N) {}
  Radiance Li(const Ray &ray, IntegratorSamplers &samplers) const override;
};

/// @brief volume scattering radiance integrator
class VolumeRadianceIntegrator : public Integrator {
  u32 max_segs; ///< maximum number of segments to integrate
  // TransmittanceSampler Tr_sampler; ///< transmittance sampler

public:
  VolumeRadianceIntegrator(ReqPtr<Scene> scene, u32 N) : Integrator(scene), max_segs(N) {}
  Radiance Li(const Ray &ray, IntegratorSamplers &samplers) const override;
};

} // namespace eos
