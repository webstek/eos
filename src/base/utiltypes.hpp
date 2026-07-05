// *********************************************************************************************
/// @file utiltypes.hpp
/// @version 0.2
/// @date 2026 July 4
/// @author Kyle Webster
/// @brief Utility types
// *********************
#pragma once

namespace eos {

/// @brief option type for storing values that may not exist
template <typename T> struct Option {
  bool exists = false;
  T    val;

  Option(T v) : val(v) { exists = true; }

  operator bool() const { return exists; }
};

} // namespace eos
