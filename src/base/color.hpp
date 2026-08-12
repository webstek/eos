// *********************************************************************************************
/// @file color.hpp
/// @version 0.6
/// @date 2026-08-12
/// @author Kyle Webster
/// @brief Color types and spaces
// ******************************
#pragma once

#include "base/numeric.hpp"

#include <math.h>

namespace eos {

// *********************************************************************************************
/// @section Color types

/// @brief RGB with 32-bit float channels
struct RGBf {
  R3 rgb; ///< rgb values

  RGBf() = default;      ///< init with garbage values
  RGBf(R1 s) : rgb(s) {} ///< construct from R1 - rgb all the same
  RGBf(R3 c) : rgb(c) {} ///< construct from R3

  /// @section operators
  void operator+=(const RGBf &c) { rgb += c.rgb; }
  void operator/=(f32 d) { rgb /= d; }
};

/// @brief 24-bit RGB
struct RGB24 {
  Vector3<u8> rgb;
  RGB24(const RGBf &c) {
    const R3 out = max(R3(0), min(R3(255), c.rgb * 255.f));
    rgb.x        = static_cast<u8>(out.x);
    rgb.y        = static_cast<u8>(out.y);
    rgb.z        = static_cast<u8>(out.z);
  }
};

// *********************************************************************************************
/// @section Utility funtions

/// @brief Gamma correction
inline RGBf LinRGB2GammaRGB(const RGBf &c) { return c.rgb ^ (1.f / 2.2f); }

/// @subsection tone mapping

/// @brief parametric filmic tone map
constexpr R1 filmicToneMap(R1 x, R1 A, R1 B, R1 C, R1 D, R1 E) {
  return (x * (A * x + B)) / (x * (C * x + D) + E);
}

/// @brief Uncharted 2 filmic whitepoint
constexpr R1 const UC2WhitePoint =
    filmicToneMap(11.2, 0.22, 0.30 * 0.10, 0.22, 0.30, 0.20 * 0.30);

/// @brief Uncharted 2 tonemap approximation
constexpr R1 UC2Filmic(R1 L) {
  return filmicToneMap(L, 0.22, 0.30 * 0.10, 0.22, 0.30, 0.20 * 0.30) / UC2WhitePoint;
}
inline R3 UC2Filmic(const R3 &c) { return {UC2Filmic(c.x), UC2Filmic(c.y), UC2Filmic(c.z)}; }

} // namespace eos
