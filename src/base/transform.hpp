// *********************************************************************************************
/// @file transform.hpp
/// @version 0.1
/// @date 2026-10-03
/// @author Kyle Webster
/// @brief Transformation matrix
// *****************************
#pragma once

#include "base/numeric.hpp"
#include "base/spatial.hpp"

namespace eos {

/// @brief 3x4 transformation matrix representing 4x4 with final row [0 0 0 1]
/// @details
/// The layout is as follows:
///   T    = [ | | | | ;
///            x y z p ;
//             | | | | ;
///            0 0 0 1 ]
///   Tinv = [ - u - | ;
///            - v - q ;
///            - w - | ;
///            0 0 0 1 ]
struct Transform {
  R3 x, y, z, p; ///< columns of the transform
  R3 u, v, w, q; ///< rows and final column of the inverse transform

  inline R1 det() const {
    return x.x * (y.y * z.z - z.y * y.z) + y.x * (x.z * z.y - x.y * z.z) +
           z.x * (x.y * y.z - y.y * x.z);
  }

  /// @section forward and inverse transform applied to spatial types
  inline Pnt3 forwardPnt(const Pnt3 &pnt) const {
    return x * pnt.x + y * pnt.y + z * pnt.z + p;
  }
  inline Vec3   forwardVec(const Vec3 &vec) const { return x * vec.x + y * vec.y + z * vec.z; }
  inline Nrm3   forwardNrm(const Nrm3 &nrm) const { return u * nrm.x + v * nrm.y + w * nrm.z; }
  inline Ray    forward(const Ray &ray) const { return {forwardPnt(ray.o), forwardVec(ray.u)}; }
  /// @brief axis-aligned bounds enclosing all 8 transformed corners
  inline Bounds forward(const Bounds &bnd) const {
    Bounds out;
    for (u8 i = 0; i < 8; ++i) {
      out += forwardPnt({i & 1 ? bnd.ub.x : bnd.lb.x, i & 2 ? bnd.ub.y : bnd.lb.y,
        i & 4 ? bnd.ub.z : bnd.lb.z});
    }
    return out;
  }
  inline Basis forward(const Basis &basis) const {
    return Basis(forwardVec(basis.e0).normalized(), forwardVec(basis.e1).normalized(),
      forwardNrm(basis.e2).normalized());
  }
  inline Pnt3 inversePnt(const Pnt3 &pnt) const {
    return {u % pnt + q.x, v % pnt + q.y, w % pnt + q.z};
  }
  inline Vec3   inverseVec(const Vec3 &vec) const { return {u % vec, v % vec, w % vec}; }
  inline Nrm3   inverseNrm(const Nrm3 &nrm) const { return {x % nrm, y % nrm, z % nrm}; }
  inline Ray    inverse(const Ray &ray) const { return {inversePnt(ray.o), inverseVec(ray.u)}; }
  /// @brief axis-aligned bounds enclosing all 8 inverse-transformed corners
  inline Bounds inverse(const Bounds &bnd) const {
    Bounds out;
    for (u8 i = 0; i < 8; ++i) {
      out += inversePnt({i & 1 ? bnd.ub.x : bnd.lb.x, i & 2 ? bnd.ub.y : bnd.lb.y,
        i & 4 ? bnd.ub.z : bnd.lb.z});
    }
    return out;
  }
  inline Basis inverse(const Basis &basis) const {
    return Basis(inverseVec(basis.e0), inverseVec(basis.e1), inverseNrm(basis.e2));
  }

  /// @section interface for forward and inverse transform applied to arbitrary types
  /// @details types must implement transformForward/transformInverse
  template <typename T> inline T forward(const T &obj) const {
    return obj.transformForward(*this);
  }
  template <typename T> inline T inverse(const T &obj) const {
    return obj.transformInverse(*this);
  }

  /// @section transform Factories
  constexpr static Transform const I() {
    return {R3(1, 0, 0), R3(0, 1, 0), R3(0, 0, 1), R3(0, 0, 0), R3(1, 0, 0), R3(0, 1, 0),
      R3(0, 0, 1), R3(0, 0, 0)};
  }
};

// *********************************************************************************************
/// @section transform utility functions

/// @brief translation composition
inline Transform translate(const Transform &T, const R3 &o) {
  return {T.x, T.y, T.z, T.p + o, T.u, T.v, T.w, T.q - R3(T.u % o, T.v % o, T.w % o)};
}
inline Transform translate(const R3 &o) { return translate(Transform::I(), o); }

/// @brief scaling composition
inline Transform scale(const Transform &T, const R3 &s) {
  return {s * T.x, s * T.y, s * T.z, s * T.p, T.u / s, T.v / s, T.w / s, T.q};
}
inline Transform scale(const R3 &s) { return scale(Transform::I(), s); }

/// @brief rotation composition
inline Transform rotate(const Transform &T, const R3 k_0, const R1 phi) {
  const R3 k  = k_0.normalized();
  const R1 c  = cos(phi);
  const R1 s  = sin(phi);
  const R3 p  = (1 - c) * k;
  const R3 r0 = {c + p.x * k.x, p.x * k.y - s * k.z, p.x * k.z + s * k.y};
  const R3 r1 = {p.y * k.x + s * k.z, c + p.y * k.y, p.y * k.z - s * k.x};
  const R3 r2 = {p.z * k.x - s * k.y, p.z * k.y + s * k.x, c + p.z * k.z};
  return {R3(r0 % T.x, r1 % T.x, r2 % T.x), R3(r0 % T.y, r1 % T.y, r2 % T.y),
    R3(r0 % T.z, r1 % T.z, r2 % T.z), R3(r0 % T.p, r1 % T.p, r2 % T.p),
    R3(T.u % r0, T.u % r1, T.u % r2), R3(T.v % r0, T.v % r1, T.v % r2),
    R3(T.w % r0, T.w % r1, T.w % r2), T.q};
}
inline Transform rotate(const R3 k, const R1 phi) { return rotate(Transform::I(), k, phi); }

/// @brief look-at transform for camera looking down local -z
inline Transform look(const Pnt3 &from, const Pnt3 &to, const Vec3 &up = {0, 0, 1}) {
  const R3 z = (from - to).normalized(); // towards camera
  const R3 x = (up ^ z).normalized();
  const R3 y = z ^ x;
  const R3 p = from;
  const R3 q = -R3(x % p, y % p, z % p);
  return {x, y, z, p, x, y, z, q};
}

} // namespace eos
