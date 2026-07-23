// *********************************************************************************************
/// @file buffers.hpp
/// @version 0.1
/// @date 2026 July 10
/// @author Kyle Webster
/// @brief Buffer definitions
// **************************
#pragma once

#include "base/numeric.hpp"
#include "base/utiltypes.hpp"

#include <memory>

namespace eos {

template <typename T> struct Buffer2 {
  u32                  w;    ///< width
  u32                  h;    ///< height
  std::unique_ptr<T[]> data; ///< buffer contents

  /// @brief constructs width by height buffer
  Buffer2(u32 width, u32 height) : w(width), h(height) { data = std::make_unique<T[]>(w * h); }

  /// @brief sets all elements to T(0)
  constexpr void zero() {
    for (u64 i = 0; i < w * h; i++) { data[i] = T(0); }
  }
  /// @brief returns the number of elements
  constexpr u64 n() const { return w * h; }

  /// @brief applies function f: T->T to each element in-place
  template <typename Map> constexpr void map(Map f) {
    for (u64 i = 0; i < w * h; i++) { data[i] = f(data[i]); }
  }

  /// @section operators
  constexpr T       *operator[](u32 row) { return &data[row * w]; }
  constexpr const T *operator[](u32 row) const { return &data[row * w]; }
  constexpr T       &at(u64 i) { return *(data + i); }
  constexpr const T &at(u64 i) const { return *(data + i); }
};

} // namespace eos
