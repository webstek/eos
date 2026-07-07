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

struct Vec3 : public Vector3<Vec3, f32> { using Vector3<Vec3, f32>::Vector3; }; ///< Vector
struct Pnt3 : public Vector3<Pnt3, f32> { using Vector3<Pnt3, f32>::Vector3; }; ///< Point
struct Nrm3 : public Vector3<Nrm3, f32> { using Vector3<Nrm3, f32>::Vector3; }; ///< Covector

/// @brief points that form a bounding box
struct Bounds { Pnt3 min, max; };

/// @brief ray with origin o and direction vector u
struct Ray {
  Pnt3 o;
  Vec3 u;
};

/// @brief Basis of R3
struct Basis {
  R3 e0, e1, e2; ///< basis vectors

  /// TODO: constructors

  /// @brief returns the basis coefficients of v
  R3 toBasis(const R3 &v) const { return {e0 % v, e1 % v, e2 % v}; }
  /// @brief returns vector from basis coefficients c
  R3 fromBasis(const R3 &c) const { return e0 * c.x + e1 * c.y + e2 * c.z; }
}

} // namespace eos
