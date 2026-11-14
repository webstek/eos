// *********************************************************************************************
/// @file transport.hpp
/// @version 0.15
/// @date 2026-09-15
/// @author Kyle Webster
/// @brief Quantity transported by rays
// ************************************
#pragma once

#include "base/color.hpp"
#include "base/numeric.hpp"

namespace eos {

/// @brief transport type
enum TransportType { RADIANCE, IMPORTANCE };

// *********************************************************************************************
/// @section Radiance definition

/// @brief ray transport quantity
struct Radiance {
  RGBf val;

  Radiance() = default;
  Radiance(R1 s) : val(s) {}              ///< init to single value
  Radiance(R3 v) : val(v) {}              ///< init using R3
  operator R3() const { return val.rgb; } ///< implicit conversion to R3

  /// @section operators
  inline Radiance        operator-() const { return -val.rgb; }
  inline Radiance        operator/(R1 d) const { return val.rgb / d; }
  inline Radiance        operator*(R1 s) const { return val.rgb * s; }
  friend Radiance        operator-(R1 s, const Radiance &L) { return R3(s) - L.val.rgb; }
  friend Radiance        operator+(R1 s, const Radiance &L) { return R3(s) + L.val.rgb; }
  inline Radiance        operator+(const Radiance &L) const { return val.rgb + L.val.rgb; }
  inline Radiance        operator-(const Radiance &L) const { return val.rgb - L.val.rgb; }
  inline Radiance        operator*(const Radiance &L) const { return val.rgb * L.val.rgb; }
  inline Radiance        operator/(const Radiance &L) const { return val.rgb / L.val.rgb; }
  inline friend Radiance operator*(R1 s, const Radiance &L) { return L.val.rgb * s; }
  constexpr void         operator+=(const Radiance &L) { val.rgb += L.val.rgb; }
  constexpr void         operator*=(const Radiance &L) { val.rgb *= L.val.rgb; }
  constexpr R1           operator[](const u8 i) const { return val.rgb[i]; }
  constexpr R1          &operator[](const u8 i) { return val.rgb[i]; }

  /// @section inline functions
  inline R1       sum() const { return val.rgb.x + val.rgb.y + val.rgb.z; }
  inline R1       avg() const { return sum() / 3; }
  inline R1       supNorm() const { return val.rgb.normSup(); }
  inline bool     nonzero() const { return val.rgb.nonzero(); }
  inline R1       component(u8 i) const { return val.rgb[i]; }
  inline Radiance sqrt() const { return val.rgb.sqrt(); }
  inline Radiance sqr() const { return val.rgb.sqr(); }
};
using Attenuation = Radiance; ///< values must between 0 and 1

/// @subsection Radiance related free functions
inline Radiance exp(const Radiance &L) { return exp(L.val.rgb); }

} // namespace eos
