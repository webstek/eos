// *********************************************************************************************
/// @file color.h
/// @version 0.1
/// @date 2026 June 29
/// @author Kyle Webster
/// @brief Color types and spaces
// ******************************
#pragma once

#include "base/numeric.hpp"

namespace eos {

/// @brief 24-bit RGB
struct RGB24 {
  Vector3<u8> rgb;
};
// ** end RGB24 ********************************************************************************

/// @brief Linear RGB with 32-bit float channels
struct RGBf {
  R3 rgb;
};

} // namespace eos
