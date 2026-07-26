// *********************************************************************************************
/// @file color.hpp
/// @version 0.5
/// @date 2026-07-26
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

} // namespace eos
