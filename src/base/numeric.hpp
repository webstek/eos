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
};
using N2 = Vector2<u32>;
using Z2 = Vector2<i32>;
using R2 = Vector2<f32>;

// *********************************************************************************************
/// @section 3-dimensional numbers

/// @brief general 3-dimensional number
template <typename T> struct Vector3 {
  T x, y, z;
};
using N3 = Vector3<u32>;
using Z3 = Vector3<i32>;
using R3 = Vector3<f32>;

} // namespace eos
