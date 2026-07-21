// *********************************************************************************************
/// @file numeric.hpp
/// @version 0.2
/// @date 2026 July 2
/// @author Kyle Webster
/// @brief Numeric structs
// ***********************
#pragma once

#include <cstdint>
#include <math.h>

namespace eos {

// *********************************************************************************************
/// @section 1-dimensional numbers
using u8  = uint8_t;
using u16 = uint16_t;
using u32 = uint32_t;
using u64 = uint64_t;

using i8  = int8_t;
using i16 = int16_t;
using i32 = int32_t;
using i64 = int64_t;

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
template <typename T> struct Vector3 {
  T x, y, z; ///< elements

  Vector3() = default;                         ///< default constructor
  Vector3(T s) : x(s), y(s), z(s) {}           ///< scalar constructor
  Vector3(T x, T y, T z) : x(x), y(y), z(z) {} ///< construct from values

  /// @section vector-vector operations
  Vector3 operator+(const Vector3 &v) const { return {x + v.x, y + v.y, z + v.z}; }
  Vector3 operator-(const Vector3 &v) const { return {x - v.x, y - v.y, z - v.z}; }
  Vector3 operator*(const Vector3 &v) const { return {x * v.x, y * v.y, z * v.z}; }
  Vector3 operator/(const Vector3 &v) const { return {x / v.x, y / v.y, z / v.z}; }
  T       operator%(const Vector3 &v) const { return x * v.x + y * v.y + z * v.z; }
  Vector3 operator^(const Vector3 &v) const {
    return {y * v.z - z * v.y, z * v.x - x * v.z, x * v.y - y * v.x};
  }
  void operator+=(const Vector3 &v) {
    x += v.x;
    y += v.y;
    z += v.z;
  }

  /// @section vector-scalar operations
  Vector3 operator^(T s) const { return {std::pow(x, s), std::pow(y, s), std::pow(z, s)}; }
  Vector3 operator*(T s) const { return {x * s, y * s, z * s}; }
  Vector3 operator/(T s) const {
    T u = T(1) / s;
    return {x * u, y * u, z * u};
  }
  friend Vector3 operator*(T s, const Vector3 &v) { return v * s; }
  friend Vector3 operator/(T s, const Vector3 &v) { return Vector3(s) / v; }
};
/// @section Vector3 free functions
template <typename T> Vector3<T> max(const Vector3<T> &u, const Vector3<T> &v) {
  return {max(u.x, v.x), max(u.y, v.y), max(u.z, v.z)};
}
template <typename T> Vector3<T> min(const Vector3<T> &u, const Vector3<T> &v) {
  return {min(u.x, v.x), min(u.y, v.y), min(u.z, v.z)};
}

using N3 = Vector3<u32>;
using Z3 = Vector3<i32>;
using R3 = Vector3<f32>;

// *********************************************************************************************
/// @section 4-dimensional numbers

/// @brief general 2-dimensional number
template <typename T> struct Vector4 {
  T x, y, z, w;

  /// TODO: constructors and arithmetic operators
};
using N4 = Vector4<u32>;
using Z4 = Vector4<i32>;
using R4 = Vector4<f32>;

} // namespace eos
