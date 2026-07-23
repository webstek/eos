// *********************************************************************************************
/// @file integrators.hpp
/// @version 0.2
/// @date 2026 July 4
/// @author Kyle Webster
/// @brief Integrator definitions
// ******************************
#pragma once

#include "base/transport.hpp"
#include "core/aggregate.hpp"
#include "core/lights.hpp"
#include "core/scene.hpp"

#include <vector>

namespace eos {

/// @brief Integrator base class
class Integrator {
  ReqPtr<Aggregate>          aggregate;       ///< scene aggregate
  std::vector<ReqPtr<Light>> lights;          ///< ideal and area lights
  std::vector<ReqPtr<Light>> infinite_lights; ///< environment and directional lights

public:
  Integrator(ReqPtr<Scene> scene) : aggregate(scene->aggregates[0]) {
    /// TODO: set view of scene lights in integrator
  }

  /// @brief integrates differential irradiance along a ray
  virtual Radiance Li(const Ray &ray) const = 0;
};

} // namespace eos
