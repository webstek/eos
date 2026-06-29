// *********************************************************************************************
/// @file instance.hpp
/// @version 0.1
/// @date 2026 June 29
/// @author Kyle Webster
/// @brief Instance definitions
// ****************************
#pragma once

#include "base/numeric.hpp"
#include "base/spatial.hpp"
#include "base/utiltypes.hpp"
#include "core/lights.hpp"
#include "core/primitive.hpp"

namespace eos {

/// @brief Instance of a scene primitive
class Instance {
  Primitive         shape;
  Transform         transform;
  Medium            medium;
  Option<Material>  material;
  Option<AreaLight> emission;
};

} // namespace eos