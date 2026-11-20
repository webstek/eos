// *********************************************************************************************
/// @file color.hpp
/// @version 0.7
/// @date 2026-11-19
/// @author Kyle Webster
/// @brief Color types and spaces
// ******************************
#pragma once

#include "base/numeric.hpp"

namespace eos {

// *********************************************************************************************
/// @section color space conversion

inline R3 rgbf2XYZ(R3 const &rgb) {
  return {0.4124564f * rgb.x + 0.3575761f * rgb.y + 0.1804375f * rgb.z,
    0.2126729f * rgb.x + 0.7151522f * rgb.y + 0.0721750f * rgb.z,
    0.0193339f * rgb.x + 0.1191920f * rgb.y + 0.9503041f * rgb.z};
}
inline R3 xyz2RGBf(R3 const &xyz) {
  return {3.2404542f * xyz.x - 1.5371385f * xyz.y - 0.4985314f * xyz.z,
    -0.9692660f * xyz.x + 1.8760108f * xyz.y + 0.0415560f * xyz.z,
    0.0556434f * xyz.x - 0.2040259f * xyz.y + 1.0572252f * xyz.z};
}

// *********************************************************************************************
/// @section Color types

struct XYZ {
  R3 xyz; ///< xyz values

  XYZ() = default;
  XYZ(const R3 &z) : xyz(z) {}
};

/// @brief RGB with 32-bit float channels
struct RGBf {
  R3 rgb; ///< rgb values

  RGBf() = default;                            ///< init with garbage values
  RGBf(R1 s) : rgb(s) {}                       ///< construct from R1 - rgb all the same
  RGBf(const R3 &c) : rgb(c) {}                ///< construct from R3
  RGBf(const XYZ &z) : rgb(xyz2RGBf(z.xyz)) {} ///< convert from XYZ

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

// *************************************************************
/// @subsection tone mapping

/// @brief parametric filmic tone map
/// @details evaluated as (A x + B) / (C x + D + E / x) for x > 0 so very bright inputs approach
/// A / C instead of overflowing to inf / inf = NaN
constexpr R1 filmicToneMap(R1 x, R1 A, R1 B, R1 C, R1 D, R1 E) {
  if (x <= 0) { return (x * (A * x + B)) / (x * (C * x + D) + E); }
  return (A * x + B) / (C * x + D + E / x);
}

/// @brief Uncharted 2 filmic whitepoint
constexpr R1 const UC2WhitePoint =
  filmicToneMap(11.2, 0.22, 0.30 * 0.10, 0.22, 0.30, 0.20 * 0.30);

/// @brief Uncharted 2 tonemap approximation
constexpr R1 UC2Filmic(R1 L) {
  // Signed spectral RGB estimates are only clipped after accumulation, for display.
  L = L > 0 ? L : 0.f;
  return filmicToneMap(L, 0.22, 0.30 * 0.10, 0.22, 0.30, 0.20 * 0.30) / UC2WhitePoint;
}
inline R3 UC2Filmic(const R3 &c) { return {UC2Filmic(c.x), UC2Filmic(c.y), UC2Filmic(c.z)}; }

} // namespace eos
