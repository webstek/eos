// *********************************************************************************************
/// @file spatial.hpp
/// @version 0.9
/// @date 2026-11-28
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

/// @brief ray with origin o and direction vector u
struct Ray {
  Pnt3 o;
  Vec3 u;

  inline Pnt3 operator()(R1 t) const { return o + t * u; } ///< point at distance t
};

/// @brief points that form a bounding box
struct Bounds {
  Pnt3 lb{R1_SUP};  ///< spatial lower bound
  Pnt3 ub{-R1_SUP}; ///< spatial upper bound

  /// @brief expands the bounds to include bnd
  constexpr void operator+=(const Bounds &bnd) {
    lb = min(lb, bnd.lb); // component-wise min/max
    ub = max(ub, bnd.ub);
  }

  /// @brief expands the bounds to include p
  constexpr void operator+=(const Pnt3 &p) {
    lb = min(lb, p);
    ub = max(ub, p);
  }

  /// @brief bounding box center
  inline Pnt3 centroid() const { return (lb + ub) * R1(0.5); }

  /// @brief bounding box surface area
  constexpr R1 SA() const {
    const R3 d = ub - lb;
    return 2 * (d.x * d.y + d.y * d.z + d.z * d.x);
  }

  /// @brief length of corner to corner distance
  constexpr R1 diameter() const { return (ub - lb).norm(); }

  /// @brief closest possible intersection distance of whatever is inside the bounds
  inline Option<R1> intersect(const Ray &ray, const R3 &inv_u, R1 t_min, R1 t_max) const {
    const Vec3 t0     = (lb - ray.o) * inv_u;
    const Vec3 t1     = (ub - ray.o) * inv_u;
    const Vec3 tn     = min(t0, t1);
    const Vec3 tf     = max(t0, t1);
    const R1   t_near = max(t_min, tn.x, tn.y, tn.z);
    const R1   t_far  = min(t_max, tf.x, tf.y, tf.z);
    if (t_near > t_far) return {};
    return t_near;
  }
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
