// *********************************************************************************************
/// @file numeric.hpp
/// @version 0.21
/// @date 2026-11-18
/// @author Kyle Webster
/// @brief Numeric structs
// ***********************
#pragma once

#include <cmath>
#include <cstdint>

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

using R1 = f32;
/// TODO: complex number

/// @subsection constants
constexpr R1 R1_SUP = 0x1.fffffep127f;         ///< (0xfffff 111)0 mantissa, 0xfe (127) exponent
constexpr R1 R1_EPS = 0x1.0p-23f;              ///< (0x00000 001) mantissa, 0x00 exponent
constexpr R1 R1_ONE_MINUS_EPS = 0x1.fffffep-1; ///< closest number less than 1
constexpr R1 TOL              = 3.452669830e-4f; ///< sqrt(R1_EPS)
constexpr R1 INV_MAX          = 0x1.0p63f;       ///< sqr(INV_MAX) doesn't overflow
constexpr R1 PI               = M_PI;
constexpr R1 TWO_PI           = 2.0 * PI;
constexpr R1 PI_2             = 0.5 * PI;
constexpr R1 INV_PI           = 1.0 / PI;
constexpr R1 INV_2PI          = 0.5 / PI;
constexpr R1 INV_4PI          = 0.25 / PI;

/// @subsection function wrappers
template <typename... Args> [[nodiscard]] constexpr R1 min(Args... args) noexcept {
  R1 lb = R1_SUP;
  ((lb = std::min(lb, static_cast<R1>(args))), ...);
  return lb;
}
template <typename... Args> [[nodiscard]] constexpr R1 max(Args... args) noexcept {
  R1 ub = -R1_SUP;
  ((ub = std::max(ub, static_cast<R1>(args))), ...);
  return ub;
}
[[nodiscard]] constexpr R1 sqr(R1 x) noexcept { return x * x; }
[[nodiscard]] constexpr R1 sqrt(R1 x) noexcept { return std::sqrtf(x); }
[[nodiscard]] constexpr R1 cos(R1 u) noexcept { return std::cosf(u); }
[[nodiscard]] constexpr R1 acos(R1 u) noexcept { return std::acosf(u); }
[[nodiscard]] constexpr R1 sin(R1 u) noexcept { return std::sinf(u); }
[[nodiscard]] constexpr R1 asin(R1 u) noexcept { return std::asinf(u); }
[[nodiscard]] constexpr R1 abs(R1 x) noexcept { return std::abs(x); }
[[nodiscard]] constexpr R1 sign(R1 x) noexcept { return x >= 0 ? 1 : -1; }
[[nodiscard]] constexpr R1 floor(R1 x) noexcept { return floorf(x); }
[[nodiscard]] constexpr R1 clamp(R1 lb, R1 x, R1 ub) noexcept { return min(ub, max(x, lb)); }
[[nodiscard]] constexpr R1 safeInv(R1 x) noexcept { return clamp(-INV_MAX, 1 / x, INV_MAX); }
[[nodiscard]] constexpr R1 decimal(R1 x) noexcept {
  return x - static_cast<R1>(static_cast<u64>(x));
}

// *********************************************************************************************
/// @section 2-dimensional numbers

/// @brief general 2-dimensional number
template <typename T> struct Vector2 {
  T x, y;

  constexpr Vector2() = default;              ///< default constructor
  constexpr Vector2(T s) : x(s), y(s) {}      ///< scalar constructor
  constexpr Vector2(T x, T y) : x(x), y(y) {} ///< construct from values

  /// @section vector-vector operations
  constexpr Vector2 operator+(const Vector2 &v) const { return {x + v.x, y + v.y}; }
  constexpr Vector2 operator-(const Vector2 &v) const { return {x - v.x, y - v.y}; }
  constexpr Vector2 operator*(const Vector2 &v) const { return {x * v.x, y * v.y}; }
  constexpr Vector2 operator/(const Vector2 &v) const { return {x / v.x, y / v.y}; }
  constexpr T       operator%(const Vector2 &v) const { return x * v.x + y * v.y; }
  constexpr T       operator^(const Vector2 &v) const { return {x * v.y - y * v.x}; }
  constexpr void    operator+=(const Vector2 &v) {
    x += v.x;
    y += v.y;
  }
  constexpr void operator-=(const Vector2 &v) {
    x -= v.x;
    y -= v.y;
  }

  /// @section vector-scalar operations
  inline Vector2    operator^(T s) const { return {std::pow(x, s), std::pow(y, s)}; }
  constexpr Vector2 operator*(T s) const { return {x * s, y * s}; }
  constexpr Vector2 operator/(T s) const {
    T d = T(1) / s;
    return {x * d, y * d};
  }
  constexpr friend Vector2 operator+(T s, const Vector2 &v) { return Vector2(s) + v; }
  constexpr friend Vector2 operator*(T s, const Vector2 &v) { return v * s; }
  constexpr friend Vector2 operator/(T s, const Vector2 &v) { return Vector2(s) / v; }

  /// @section accessor operator
  constexpr T operator[](u8 i) const { return i == 1 ? y : x; }
  T          &operator[](u8 i) { return i == 1 ? y : x; }

  inline Vector2 sqrt() const { return {eos::sqrt(x), eos::sqrt(y)}; }
  inline Vector2 sqr() const { return {eos::sqr(x), eos::sqr(y)}; }
};
using N2 = Vector2<u32>;
using Z2 = Vector2<i32>;
using R2 = Vector2<f32>;

// *********************************************************************************************
/// @section 3-dimensional numbers

/// @brief general 3-dimensional number
template <typename T> struct Vector3 {
  T x, y, z; ///< elements

  constexpr Vector3() = default;                         ///< default constructor
  constexpr Vector3(T s) : x(s), y(s), z(s) {}           ///< scalar constructor
  constexpr Vector3(T x, T y, T z) : x(x), y(y), z(z) {} ///< construct from values
  constexpr Vector3(const Vector2<T> &v, T z) : x(v.x), y(v.y), z(z) {}

  /// @section vector-vector operations
  constexpr Vector3 operator+(const Vector3 &v) const { return {x + v.x, y + v.y, z + v.z}; }
  constexpr Vector3 operator-(const Vector3 &v) const { return {x - v.x, y - v.y, z - v.z}; }
  constexpr Vector3 operator*(const Vector3 &v) const { return {x * v.x, y * v.y, z * v.z}; }
  constexpr Vector3 operator/(const Vector3 &v) const { return {x / v.x, y / v.y, z / v.z}; }
  constexpr T       operator%(const Vector3 &v) const { return x * v.x + y * v.y + z * v.z; }
  constexpr Vector3 operator^(const Vector3 &v) const {
    return {y * v.z - z * v.y, z * v.x - x * v.z, x * v.y - y * v.x};
  }
  constexpr void operator+=(const Vector3 &v) {
    x += v.x;
    y += v.y;
    z += v.z;
  }

  /// @section vector-scalar operations
  inline Vector3 operator^(T s) const {
    return {std::pow(x, s), std::pow(y, s), std::pow(z, s)};
  }
  constexpr Vector3 operator*(T s) const { return {x * s, y * s, z * s}; }
  constexpr Vector3 operator/(T s) const {
    T d = T(1) / s;
    return {x * d, y * d, z * d};
  }
  constexpr Vector3        operator-() const { return {-x, -y, -z}; }
  constexpr friend Vector3 operator*(T s, const Vector3 &v) { return v * s; }
  constexpr friend Vector3 operator/(T s, const Vector3 &v) { return Vector3(s) / v; }
  constexpr friend Vector3 operator-(T s, const Vector3 &v) { return Vector3(s) - v; }

  constexpr void operator*=(const Vector3 &v) {
    x *= v.x;
    y *= v.y;
    z *= v.z;
  }
  constexpr void operator*=(T s) {
    x *= s;
    y *= s;
    z *= s;
  }
  constexpr void operator/=(T d) {
    x /= d;
    y /= d;
    z /= d;
  }

  /// @section accessor operator
  constexpr T operator[](u8 i) const {
    if (i == 2) return z;
    if (i == 1) return y;
    return x;
  }
  T &operator[](u8 i) {
    if (i == 2) return z;
    if (i == 1) return y;
    return x;
  }

  /// @section member functions
  constexpr bool nonzero() const { return x != 0 || y != 0 || z != 0; }
  constexpr T    normSquared() const { return (*this) % (*this); }
  constexpr T    sum() const { return x + y + z; }
  constexpr T    avg() const { return (x + y + z) / 3; }
  inline T       normSup() const { return max(abs(x), abs(y), abs(z)); }
  inline T       norm() const { return std::sqrt(normSquared()); }
  inline Vector3 normalized() const {
    T s = norm();
    return (*this) / s;
  }
  inline u8      maxComp() const { return (x >= y && x >= z) ? 0 : (y >= z) ? 1 : 2; }
  inline Vector3 sqrt() const { return {std::sqrt(x), std::sqrt(y), std::sqrt(z)}; }
  inline Vector3 sqr() const { return {eos::sqr(x), eos::sqr(y), eos::sqr(z)}; }
  inline Vector3 decimal() const {
    T p;
    return {
      std::abs(std::modff(x, &p)), std::abs(std::modff(y, &p)), std::abs(std::modff(z, &p))};
  }
};
/// @section Vector3 free functions
template <typename T> constexpr Vector3<T> max(const Vector3<T> &u, const Vector3<T> &v) {
  return {std::max(u.x, v.x), std::max(u.y, v.y), std::max(u.z, v.z)};
}
template <typename T> constexpr Vector3<T> min(const Vector3<T> &u, const Vector3<T> &v) {
  return {std::min(u.x, v.x), std::min(u.y, v.y), std::min(u.z, v.z)};
}
template <typename T> constexpr Vector3<T> exp(const Vector3<T> &u) {
  return {std::exp(u.x), std::exp(u.y), std::exp(u.z)};
}
template <typename S, typename T> constexpr Vector3<S> retype(const Vector3<T> &u) {
  return {static_cast<S>(u.x), static_cast<S>(u.y), static_cast<S>(u.z)};
}

using N3 = Vector3<u32>;
using Z3 = Vector3<i32>;
using R3 = Vector3<f32>;

// *********************************************************************************************
/// @section 4-dimensional numbers

/// @brief general 2-dimensional number
template <typename T> struct Vector4 {
  T x, y, z, w;

  constexpr Vector4() = default;
  constexpr Vector4(T s) : x(s), y(s), z(s), w(s) {} ///< scalar constructor
  constexpr Vector4(T _x, T _y, T _z, T _w)
      : x(_x), y(_y), z(_z), w(_w) {} ///< construct from values

  /// @section operators
  inline Vector4 operator+(const Vector4 &v) const {
    return {x + v.x, y + v.y, z + v.z, w + v.w};
  }
  constexpr friend Vector4 operator+(T s, const Vector4 &v) { return Vector4(s) + v; }

  /// @section accessor operator
  constexpr T operator[](u8 i) const {
    if (i == 3) return w;
    if (i == 2) return z;
    if (i == 1) return y;
    return x;
  }
  T &operator[](u8 i) {
    if (i == 3) return w;
    if (i == 2) return z;
    if (i == 1) return y;
    return x;
  }
};
using N4 = Vector4<u32>;
using Z4 = Vector4<i32>;
using R4 = Vector4<f32>;

} // namespace eos
