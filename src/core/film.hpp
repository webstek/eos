// *********************************************************************************************
/// @file film.hpp
/// @version 0.2
/// @date 2026 July 19
/// @author Kyle Webster
/// @brief Image film definition
// *****************************
#pragma once

#include "base/buffers.hpp"
#include "base/color.hpp"

#include "lodepng.h"

#include <string>

namespace eos {

/// @brief Film configuration
struct FilmConfig {
  u32         spp;    ///< samples per pixel
  u32         w;      ///< image width in pixels
  u32         h;      ///< image height in pixels
  u32         tiling; ///< tiling side-length
  std::string path;   ///< output image path
};

/// @brief film sub-region
/// @note film tiles are expected to have bounds within a film's dimensions
class FilmTile {
public:
  Buffer2<RGBf> px;   ///< pixel data
  u32           spp;  ///< maximum samples per pixel
  N2            base; ///< top-left of tile in pixel-space
};

/// @brief manages image buffer and post-processing
class Film {
public:
  Buffer2<RGBf> px;  ///< pixel data
  u32           spp; ///< maximum samples per pixel
  u32           n;   ///< tile side-length

  /// @brief construct width by height image film
  Film(const FilmConfig &fc) : px(fc.w, fc.h), spp(fc.spp), n(fc.tiling) { px.zero(); }

  /// @brief splat contribution v onto the image plane
  constexpr void splat(u32 x, u32 y, const RGBf &v) { px[y][x] += v; }
  /// @brief splat tile into image plane
  void           splatTile(const FilmTile &tile);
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
