// *********************************************************************************************
/// @file transport.hpp
/// @version 0.2
/// @date 2026 July 11
/// @author Kyle Webster
/// @brief Quantity transported by rays
// ************************************
#pragma once

#include "base/color.hpp"

namespace eos {

struct Radiance {
  RGBf val;

  Radiance(R1 s) : val(s) {}
};

} // namespace eos
