// *********************************************************************************************
/// @file film.hpp
/// @version 0.7
/// @date 2026-11-18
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
  u32                   spp;                  ///< samples per pixel
  u32                   w;                    ///< image width in pixels
  u32                   h;                    ///< image height in pixels
  u32                   tiling;               ///< tiling side-length
  std::filesystem::path path;                 ///< output image path
  bool                  separate_checkpoints; ///< keep each checkpoint as its own file
};

/// @brief film base class
class FilmBase {
public:
  Buffer2<RGBf> px;      ///< per strata contribution buffer
  Buffer2<u32>  spp;     ///< samples per pixel strata buffer
  u32           max_spp; ///< maximum samples per pixel strata

  Buffer2<RGBf> image_samples; ///< contributions from full image samples
  u64           spi;           ///< samples per image

  /// @brief construct width by height image film
  FilmBase(const FilmConfig &fc)
      : px(fc.w, fc.h), spp(fc.w, fc.h), max_spp(fc.spp), image_samples(fc.w, fc.h), spi(0) {
    px.zero();
    spp.zero();
    image_samples.zero();
  }

  /// @brief clears the buffers
  constexpr void clear() {
    px.zero();
    spp.zero();
    image_samples.zero();
    spi = 0;
  }

  /// @brief splats v into the film
  /// @warning px[y][x] does not have synchronization
  constexpr void splat(u32 x, u32 y, const RGBf &v) {
    px[y][x] += v;
    spp[y][x] += 1;
  }

  /// @brief increments spp[y][x]
  constexpr void stratumSampled(u32 x, u32 y) { spp[y][x] += 1; }

  /// @brief splats v into the image_samples buffer using atomics
  /// @warning spi must be updated separately
  inline void splatImageSample(u32 x, u32 y, const RGBf &v) {
#if defined(EOS_OMP)
#pragma omp atomic update
    image_samples[y][x].rgb.x += v.rgb.x;
#pragma omp atomic update
    image_samples[y][x].rgb.y += v.rgb.y;
#pragma omp atomic update
    image_samples[y][x].rgb.z += v.rgb.z;
#else
    image_samples[y][x] += v.rgb;
#endif
  }

  /// @brief increments spi
  inline void imageSampled() {
#if defined(EOS_OMP)
#pragma omp atomic update
    spi += 1;
#else
    spi += 1;
#endif
  }

  /// @brief returns the pixel associated with a specific uv coordinate
  inline N2 pxOf(const R2 &uv) const {
    return {static_cast<u32>(uv.x * px.w), static_cast<u32>(uv.y * px.h)};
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
  bool separate_checkpoints; ///< keep each checkpoint as its own file

public:
  std::filesystem::path out_path; ///< base output image path

  Film(const FilmConfig &fc)
      : FilmBase(fc), out_path(fc.path), separate_checkpoints(fc.separate_checkpoints) {}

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
    for (u32 y = 0; y < px.h; y++) { // normalize per strata contributions
      for (u32 x = 0; x < px.w; x++) {
        if (spp[y][x] > 0) px[y][x] /= static_cast<f32>(spp[y][x]);
      }
    }
    if (spi > 0) { // add in normalized image samples
      for (u32 y = 0; y < px.h; y++) {
        for (u32 x = 0; x < px.w; x++) {
          px[y][x] +=
            image_samples[y][x].rgb * static_cast<f32>(px.w * px.h) / static_cast<f32>(spi);
        }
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

  /// @brief resolve accumulators, tone-map, gamma-correct, and write a preview image
  void checkpoint(u32 checkpoint_number);

private:
  /// @brief tone-mapping function for each pixel
  inline static RGBf toneMap(const RGBf &c) { return UC2Filmic(c.rgb); }

  /// @brief apply tone-mapping to buffer
  constexpr void toneMap() {
    px.map([&](RGBf c) { return toneMap(c); });
  }
  /// @brief apply gamma correction to buffer
  constexpr void gamma() {
    px.map([&](RGBf c) { return LinRGB2GammaRGB(c); });
  }
};

// *********************************************************************************************
/// @section film utilities

/// @brief encode an RGBf buffer to an 8-bit PNG, creating parent dirs as needed
inline void encodePng(Buffer2<RGBf> &px, const std::filesystem::path &out_path) {
  const std::filesystem::path out_dir = out_path.parent_path();
  if (!out_dir.empty() && !std::filesystem::exists(out_dir)) {
    std::filesystem::create_directories(out_dir);
  }

  u8 *out = new u8[3 * px.n()];
  for (u64 i = 0; i < px.n(); i++) {
    const RGB24 c24 = px.at(i);
    out[3 * i]      = c24.rgb.x;
    out[3 * i + 1]  = c24.rgb.y;
    out[3 * i + 2]  = c24.rgb.z;
  }
  lodepng::encode(out_path.c_str(), out, px.w, px.h, LCT_RGB, 8);
  delete[] out;
}

} // namespace eos
