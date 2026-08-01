// *********************************************************************************************
/// @file spatial.hpp
/// @version 0.4
/// @date 2026-08-01
/// @author Kyle Webster
/// @brief Spatially related structures
// ************************************
#pragma once

#include "base/numeric.hpp"
#include "base/utils.hpp"

namespace eos {

using Vec3 = Vector3<f32>; ///< Vector
using Pnt3 = Vector3<f32>; ///< Point
using Nrm3 = Vector3<f32>; ///< Covector (Normal vector)

/// @brief points that form a bounding box
struct Bounds {
  Pnt3 lb; ///< spatial lower bound
  Pnt3 ub; ///< spatial upper bound

  /// @brief expands the bounds to include bnd
  constexpr void operator+=(const Bounds &bnd) {
    lb = min(lb, bnd.lb); // component-wise min/max
    ub = max(ub, bnd.ub);
  }
};

/// @brief ray with origin o and direction vector u
struct Ray {
  Pnt3 o;
  Vec3 u;

  force_inline Pnt3 operator()(R1 t) const { return o + t * u; } ///< point at distance t
};

/// @brief Basis of R3
struct Basis {
  R3 e0, e1, e2; ///< basis vectors

  /// TODO: constructors

  /// @brief returns the basis coefficients of v
  constexpr R3 toBasis(const R3 &v) const { return {e0 % v, e1 % v, e2 % v}; }
  /// @brief returns vector from basis coefficients c
  constexpr R3 fromBasis(const R3 &c) const { return e0 * c.x + e1 * c.y + e2 * c.z; }
};

} // namespace eos
