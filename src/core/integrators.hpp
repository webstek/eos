// *********************************************************************************************
/// @file integrators.hpp
/// @version 0.2
/// @date 2026 July 4
/// @author Kyle Webster
/// @brief Integrator definitions
// ******************************
#pragma once

#include "base/transport.hpp"
#include "core/aggregates.hpp"
#include "core/lights.hpp"

#include <vector>

namespace eos {

/// @brief Integrator base class
class Integrator {
  const Aggregate   &aggregate;       ///< scene aggregate
  std::vector<Light> lights;          ///< ideal and area lights
  std::vector<Light> infinite_lights; ///< environment and directional lights

public:
  /// @brief integrates differential irradiance along a ray
  virtual Radiance Li(const Ray &ray) const = 0;
};

} // namespace eos
