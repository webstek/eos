// *********************************************************************************************
/// @file spatial.hpp
/// @version 0.7
/// @date 2026-09-22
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

  inline Pnt3 operator()(R1 t) const { return o + t * u; } ///< point at distance t
};

/// @brief Basis of R3
struct Basis {
  R3 e0, e1, e2; ///< basis vectors

  /// @brief returns the basis coefficients of v
  constexpr R3 toBasis(const R3 &v) const { return {e0 % v, e1 % v, e2 % v}; }
  /// @brief returns vector from basis coefficients c
  constexpr R3 fromBasis(const R3 &c) const { return e0 * c.x + e1 * c.y + e2 * c.z; }

  /// @brief axes basis
  static const Basis axes;
};
inline const Basis Basis::axes{{1, 0, 0}, {0, 1, 0}, {0, 0, 1}};

/// @brief creates an orthnormal basis with e2 in the direction of v
inline Basis orthoBasis(const Vec3 &v) {
  const Vec3 e2 = v.normalized();
  Vec3       e0, e1;
  if (v.z >= v.y) {
    R1 const a = R1(1) / (1 + v.z);
    R1 const b = -v.x * v.y * a;
    e0         = {1 - v.x * v.x * a, b, -v.x};
    e1         = {b, 1 - v.y * v.y * a, -v.y};
  } else {
    R1 const a = R1(1) / (1 + v.y);
    R1 const b = -v.x * v.z * a;
    e0         = {b, -v.z, 1 - v.z * v.z * a};
    e1         = {1 - v.x * v.x * a, -v.x, b};
  }
  return Basis(e0, e1, e2);
}

} // namespace eos
