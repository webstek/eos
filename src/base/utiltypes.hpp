// *********************************************************************************************
/// @file utiltypes.hpp
/// @version 0.1
/// @date 2026 June 25
/// @author Kyle Webster
/// @brief Utility types
// ****************************
#pragma once

namespace eos {

/// @brief option type for storing values that may not exist
template <typename T> struct Option {
  bool exists;
  T    val;
}
// ** end Option *******************************************************************************

} // namespace eos
