// *********************************************************************************************
/// @file buffers.hpp
/// @version 0.3
/// @date 2026-11-26
/// @author Kyle Webster
/// @brief Buffer definitions
// **************************
#pragma once

#include "base/numeric.hpp"
#include "base/utils.hpp"

#include <vector>

namespace eos {

template <typename T> struct Buffer2 {
  u32            w;    ///< width
  u32            h;    ///< height
  std::vector<T> data; ///< buffer contents

  /// @brief constructs width by height buffer
  Buffer2(u32 width, u32 height) : w(width), h(height) { data.resize(w * h); }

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
  constexpr T       &at(u64 i) { return data[i]; }
  constexpr const T &at(u64 i) const { return data[i]; }
  constexpr const T &at(u32 i, u32 j) const { return data[static_cast<u64>(j) * w + i]; }
  constexpr T       &at(u32 i, u32 j) { return data[static_cast<u64>(j) * w + i]; }
};

template <typename T> struct Buffer3 {
  u16            w, h, d;
  std::vector<T> data;

  Buffer3(u16 _w, u16 _h, u16 _d) : w(_w), h(_h), d(_d) { data.resize(n()); }

  constexpr u64 n() const { return static_cast<u64>(w) * h * d; }
  constexpr u64 idx(u16 i, u16 j, u16 k) const {
    return (static_cast<u64>(k) * h + j) * w + i; // i fastest, then j, then k
  }

  constexpr T       &at(u16 i, u16 j, u16 k) { return data[idx(i, j, k)]; }
  constexpr const T &at(u16 i, u16 j, u16 k) const { return data[idx(i, j, k)]; }
};

} // namespace eos
