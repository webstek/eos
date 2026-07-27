// *********************************************************************************************
/// @file integrators.hpp
/// @version 0.4
/// @date 2026-06-26
/// @author Kyle Webster
/// @brief Integrator definitions
// ******************************
#pragma once

#include "base/transport.hpp"
#include "base/utiltypes.hpp"
#include "core/aggregates.hpp"
#include "core/lights.hpp"
#include "core/scene.hpp"

#include <cassert>
#include <memory>
#include <vector>

namespace eos {

/// @section declarations
struct IntegratorConfig; ///< integrator options
class Integrator;        ///< base class and interface
class DIIntegrator;      ///< direct illumination integrator

/// @brief integrator type enum for runtime instantiation
enum IntegratorType { DIRECT_ILLUM, IMPORTANCE_SURF, IMPORTANCE_VOL };

/// @brief integrator config
struct IntegratorConfig {
  IntegratorType type;             ///< integrator type to use
  u32            max_interactions; ///< maximum number of interactions

  /// @brief creates an integrator from the current configuration
  std::unique_ptr<Integrator> instantiate(ReqPtr<Scene> scene) const;
};

/// @brief integrator base class
class Integrator {
protected:
  ReqPtr<Aggregate>          aggregate;       ///< scene aggregate
  std::vector<ReqPtr<Light>> lights;          ///< ideal and area lights
  std::vector<ReqPtr<Light>> infinite_lights; ///< environment and directional lights

public:
  virtual ~Integrator() = default;
  Integrator(ReqPtr<Scene> scene) : aggregate(scene->aggregates[0].get()) {
    if (scene->lights.empty()) { assert(false && "No lights in scene"); }
    for (const auto &light : scene->lights) {
      lights.push_back(light.get());
      if (light->isInfiniteLight()) { infinite_lights.push_back(light.get()); }
    }
  }

  /// @brief integrates differential irradiance along a ray
  virtual Radiance Li(const Ray &ray) const = 0;
};

/// @brief direct illumination integration only
class DIIntegrator : public Integrator {
public:
  using Integrator::Integrator;
  Radiance Li(const Ray &ray) const override;
};

} // namespace eos
