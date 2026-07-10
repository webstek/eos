// *********************************************************************************************
/// @file image.hpp
/// @version 0.1
/// @date 2026 June 25
/// @author Kyle Webster
/// @brief Image structures
// ************************
#pragma once

#include "base/numeric.hpp"
#include <vector>

namespace eos {

template <typename T> class Image {
  std::vector<T> data; ///< image data
  u32            w;    ///< width
  u32            h;    ///< height
};

} // namespace eos
