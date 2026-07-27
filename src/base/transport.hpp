// *********************************************************************************************
/// @file transport.hpp
/// @version 0.4
/// @date 2026-07-26
/// @author Kyle Webster
/// @brief Quantity transported by rays
// ************************************
#pragma once

#include "base/color.hpp"

namespace eos {

struct Radiance {
  RGBf val;

  Radiance(R1 s) : val(s) {} ///< init to single value
  Radiance(R3 v) : val(v) {} ///< init using R3

  /// @section operators
  constexpr void operator+=(const Radiance &L) { val += L.val; }
};

} // namespace eos
