// *********************************************************************************************
/// @file integrators.hpp
/// @version 0.1
/// @date 2026 June 26
/// @author Kyle Webster
/// @brief Integrator definitions
// ******************************
#pragma once

#include "base/transport.hpp"
#include "core/aggregates.hpp"
#include "core/lights.hpp"

#include <vector>

namespace eos {

class Integrator {
private:
  const Aggregate   &aggregate;
  std::vector<Light> lights;
  std::vector<Light> infinite_lights;

public:
  virtual Radiance Li(const Ray &ray) const = 0;
};

} // namespace eos
