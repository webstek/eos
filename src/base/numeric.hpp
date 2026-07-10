// *********************************************************************************************
/// @file numeric.hpp
/// @version 0.2
/// @date 2026 July 2
/// @author Kyle Webster
/// @brief Numeric structs
// ***********************
#pragma once

namespace eos {

// *********************************************************************************************
/// @section 1-dimensional numbers
using u8  = unsigned short;
using u16 = unsigned int;
using u32 = unsigned long;
using u64 = unsigned long long;

using i8  = short;
using i16 = int;
using i32 = long;
using i64 = long long;

using f32 = float;
using f64 = double;

using R1            = f32;
constexpr R1 R1_SUP = 0x1.fffffep127f;
constexpr R1 R1_EPS = 0x1.0p-23f;

/// TODO: complex number

// *********************************************************************************************
/// @section 2-dimensional numbers

/// @brief general 2-dimensional number
template <typename T> struct Vector2 {
  T x, y;

  /// TODO: constructors and arithmetic operators
};
using N2 = Vector2<u32>;
using Z2 = Vector2<i32>;
using R2 = Vector2<f32>;

// *********************************************************************************************
/// @section 3-dimensional numbers

/// @brief general 3-dimensional number
template <typename Derived, typename T> struct Vector3Base {
  T x, y, z; ///< elements

  Vector3Base() = default;                         ///< default constructor
  Vector3Base(T s) : x(s), y(s), z(s) {}           ///< scalar constructor
  Vector3Base(T x, T y, T z) : x(x), y(y), z(z) {} ///< construct from values

  /// @section vector-vector operations
  Derived operator+(const Vector3Base &v) const { return {x + v.x, y + v.y, z + v.z}; }
  Derived operator-(const Vector3Base &v) const { return {x - v.x, y - v.y, z - v.z}; }
  Derived operator*(const Vector3Base &v) const { return {x * v.x, y * v.y, z * v.z}; }
  Derived operator/(const Vector3Base &v) const { return {x / v.x, y / v.y, z / v.z}; }
  T       operator%(const Vector3Base &v) const { return x * v.x + y * v.y + z * v.z; }
  Derived operator^(const Vector3Base &v) const {
    return {y * v.z - z * v.y, z * v.x - x * v.z, x * v.y - y * v.x};
  }

  /// @section vector-scalar operations
  Derived operator*(T s) const { return {x * s, y * s, z * s}; }
  Derived operator/(T s) const {
    T u = T(1) / s;
    return {x * u, y * u, z * u};
  }
  friend Derived operator*(T s, const Vector3Base &v) { return v * s; }
  friend Derived operator/(T s, const Vector3Base &v) { return Vector3Base(s) / v; }
};
template <typename T> struct Vector3 : public Vector3Base<Vector3, T> {
  using Vector3Base<Vector3, T>::Vector3Base;
};
using N3 = Vector3<u32>;
using Z3 = Vector3<i32>;
using R3 = Vector3<f32>;

} // namespace eos
