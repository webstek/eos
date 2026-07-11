// *********************************************************************************************
/// @file film.hpp
/// @version 0.1
/// @date 2026 July 10
/// @author Kyle Webster
/// @brief Image film definition
// *****************************
#pragma once

#include "base/buffers.hpp"
#include "base/color.hpp"

#include "lodepng.h"

#include <string>

namespace eos {

/// @brief manages image buffer and post-processing
class Film {
  Buffer2<RGBf> px; ///< pixel data

public:
  /// @brief construct width by height image film
  Film(u32 width, u32 height) : px(width, height) { px.zero(); }

  /// @brief splat contribution v onto the image plane
  constexpr void splat(u32 x, u32 y, const RGBf &v) { px[y][x] += v; }
  /// @brief apply post-processing to the film
  constexpr void postProcess() {
    toneMap();
    gamma();
  }
  /// @brief write buffer to file
  void write(const std::string &path);

private:
  /// @brief tone-mapping function for each pixel
  inline static RGBf toneMap(const RGBf &c) { return min(R3(1), c.rgb); }

  /// @brief apply tone-mapping to buffer
  constexpr void toneMap() {
    px.map([&](RGBf c) { return toneMap(c); });
  }
  /// @brief apply gamma correction to buffer
  constexpr void gamma() {
    px.map([&](RGBf c) { return LinRGB2GammaRGB(c); });
  }
};

} // namespace eos
