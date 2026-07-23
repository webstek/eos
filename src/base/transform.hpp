// *********************************************************************************************
/// @file transform.hpp
/// @version 0.4
/// @date 2026-07-23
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

  /// @section forward and inverse transform applied to spatial types
  Pnt3   forwardPnt(const Pnt3 &pnt) const { return x * pnt.x + y * pnt.y + z * pnt.z + p; }
  Vec3   forwardVec(const Vec3 &vec) const { return x * vec.x + y * vec.y + z * vec.z; }
  Nrm3   forwardNrm(const Nrm3 &nrm) const { return u * nrm.x + v * nrm.y + w * nrm.z; }
  Ray    forward(const Ray &ray) const { return {forwardPnt(ray.o), forwardVec(ray.u)}; }
  Bounds forward(const Bounds &bnd) const { return {forwardPnt(bnd.min), forwardPnt(bnd.max)}; }
  Pnt3   inversePnt(const Pnt3 &pnt) const {
    return {u % pnt + q.x, v % pnt + q.y, w % pnt + q.z};
  }
  Vec3   inverseVec(const Vec3 &vec) const { return {u % vec, v % vec, w % vec}; }
  Nrm3   inverseNrm(const Nrm3 &nrm) const { return {x % nrm, y % nrm, z % nrm}; }
  Ray    inverse(const Ray &ray) const { return {inversePnt(ray.o), inverseVec(ray.u)}; }
  Bounds inverse(const Bounds &bnd) const { return {inversePnt(bnd.min), inversePnt(bnd.max)}; }

  /// @section interface for forward and inverse transform applied to arbitrary types
  /// @details types must implement transformForward/transformInverse
  template <typename T> T forward(const T &obj) const { return obj.transformForward(*this); }
  template <typename T> T inverse(const T &obj) const { return obj.transformInverse(*this); }

  /// @section transform Factories
  constexpr static Transform const I() {
    return {R3(1, 0, 0), R3(0, 1, 0), R3(0, 0, 1), R3(0, 0, 0), R3(1, 0, 0), R3(0, 1, 0),
        R3(0, 0, 1), R3(0, 0, 0)};
  }
};

} // namespace eos
