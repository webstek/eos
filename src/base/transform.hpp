// *********************************************************************************************
/// @file transform.hpp
/// @version 0.3
/// @date 2026 July 6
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
  Pnt3   forward(const Pnt3 &pnt) const { return x * pnt.x + y * pnt.y + z * pnt.z + p; }
  Vec3   forward(const Vec3 &vec) const { return x * vec.x + y * vec.y + z * vec.z; }
  Nrm3   forward(const Nrm3 &nrm) const { return u * nrm.x + v * nrm.y + w * nrm.z; }
  Ray    forward(const Ray &ray) const { return {forward(ray.o), forward(ray.u)}; }
  Bounds forward(const Bounds &bnd) const { return {forward(bnd.min), forward(bnd.max)}; }
  Pnt3 inverse(const Pnt3 &pnt) const { return {u % pnt + q.x, v % pnt + q.y, w % pnt + q.z}; }
  Vec3 inverse(const Vec3 &vec) const { return {u % vec, v % vec, w % vec}; }
  Nrm3 inverse(const Nrm3 &nrm) const { return {x % nrm, y % nrm, z % nrm}; }
  Ray  inverse(const Ray &ray) const { return {inverse(ray.o), inverse(ray.u)}; }
  Bounds inverse(const Bounds &bnd) const { return {inverse(bnd.min), inverse(bnd.max)}; }

  /// @section interface for forward and inverse transform applied to arbitrary types
  /// @details types must implement transformForward/transformInverse
  template <typename T> auto forward(const T &obj) const { return obj.transformForward(*this); }
  template <typename T> auto inverse(const T &obj) const { return obj.transformInverse(*this); }
};

} // namespace eos
