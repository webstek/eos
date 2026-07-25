// *********************************************************************************************
/// @file integrators.hpp
/// @version 0.3
/// @date 2026-06-24
/// @author Kyle Webster
/// @brief Integrator definitions
// ******************************
#pragma once

#include "base/transport.hpp"
#include "base/utiltypes.hpp"
#include "core/aggregates.hpp"
#include "core/lights.hpp"
#include "core/scene.hpp"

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
  ReqPtr<Aggregate>          aggregate;       ///< scene aggregate
  std::vector<ReqPtr<Light>> lights;          ///< ideal and area lights
  std::vector<ReqPtr<Light>> infinite_lights; ///< environment and directional lights

public:
  virtual ~Integrator() = default;
  Integrator(ReqPtr<Scene> scene) : aggregate(scene->aggregates[0].get()) {
    /// TODO: set view of scene lights in integrator
  }

  /// @brief integrates differential irradiance along a ray
  virtual Radiance Li(const Ray &ray) const = 0;
};

/// @brief direct illumination integration only
class DIIntegrator : public Integrator {
public:
  DIIntegrator(ReqPtr<Scene> scene) : Integrator(scene) {}
  Radiance Li(const Ray &ray) const override;
};

} // namespace eos
