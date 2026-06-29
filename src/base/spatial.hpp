// *********************************************************************************************
/// @file spatial.hpp
/// @version 0.1
/// @date 2026 June 25
/// @author Kyle Webster
/// @brief Spatially related structures
// ************************************
#pragma once

#include "base/numeric.hpp"

namespace eos {

using Vec3 = Vector3<f32>; ///< Vector
using Pnt3 = Vector3<f32>; ///< Point
using Nrm3 = Vector3<f32>; ///< Normal vector

/// @brief points that form a bounding box
struct Bounds {
  Pnt3 min, max;
};

/// @brief ray with origin o and direction vector u
struct Ray {
  Pnt3 o;
  Vec3 u;
};

} // namespace eos
