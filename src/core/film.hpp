// *********************************************************************************************
/// @file film.hpp
/// @version 0.3
/// @date 2026-07-26
/// @author Kyle Webster
/// @brief Image film definition
// *****************************
#pragma once

#include "base/buffers.hpp"
#include "base/color.hpp"

#include "lodepng.h"

#include <filesystem>
#include <string>

namespace eos {

/// @brief Film configuration
struct FilmConfig {
  u32                   spp;    ///< samples per pixel
  u32                   w;      ///< image width in pixels
  u32                   h;      ///< image height in pixels
  u32                   tiling; ///< tiling side-length
  std::filesystem::path path;   ///< output image path
};

/// @brief film base class
class FilmBase {
public:
  Buffer2<RGBf> px;
  Buffer2<u32>  spp;
  u32           max_spp;

  /// @brief construct width by height image film
  FilmBase(const FilmConfig &fc) : px(fc.w, fc.h), spp(fc.w, fc.h), max_spp(fc.spp) {
    px.zero();
    spp.zero();
  }

  /// @brief splats v into the film
  constexpr void splat(u32 x, u32 y, const RGBf &v) {
    px[y][x] += v;
    spp[y][x] += 1;
  }
};

/// @brief film sub-region
/// @note film tiles are expected to have bounds within a film's dimensions
class FilmTile : public FilmBase {
public:
  N2 base; ///< top-left of tile in pixel-space

  FilmTile(const FilmConfig &fc, const N2 offset) : FilmBase(fc), base(offset) {}
};

/// @brief manages image buffer and post-processing
class Film : public FilmBase {
public:
  using FilmBase::FilmBase;

  /// @brief splat tile into image plane
  constexpr void splatTile(const FilmTile &tile) {
    for (u32 j = 0; j < tile.px.h; j++) {
      for (u32 i = 0; i < tile.px.w; i++) {
        const N2 pid = tile.base + N2{i, j};
        px[pid.y][pid.x] += tile.px[j][i];
        spp[pid.y][pid.x] += tile.spp[j][i];
      }
    }
  }

  constexpr void normalize() {
    for (u32 y = 0; y < px.h; y++) {
      for (u32 x = 0; x < px.w; x++) {
        if (spp[y][x] > 0) px[y][x] /= static_cast<f32>(spp[y][x]);
      }
    }
  }

  /// @brief apply post-processing to the film
  constexpr void postProcess() {
    toneMap();
    gamma();
  }

  /// @brief write buffer to file
  void write(const std::filesystem::path &out_path);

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
