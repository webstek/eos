// *********************************************************************************************
/// @file film.cpp
/// @version 0.4
/// @date 2026-10-09
/// @author Kyle Webster
/// @brief Image film function implementations
// *******************************************

#include "core/film.hpp"

namespace eos {

void Film::write(const std::filesystem::path &out_path) { encodePng(px, out_path); }

void Film::checkpoint(u32 ckpnt) {
  // resolve accumulators into a temporary without disturbing the live buffers
  Buffer2<RGBf> out(px.w, px.h);
  for (u32 y = 0; y < px.h; y++) {
    for (u32 x = 0; x < px.w; x++) {
      out[y][x] = px[y][x];
      if (spp[y][x] > 0) out[y][x] /= static_cast<f32>(spp[y][x]);
    }
  }
  if (spi > 0) { // add in normalized image samples
    for (u32 y = 0; y < px.h; y++) {
      for (u32 x = 0; x < px.w; x++) {
        out[y][x] +=
          image_samples[y][x].rgb * static_cast<f32>(px.w * px.h) / static_cast<f32>(spi);
      }
    }
  }
  out.map([](RGBf c) { return UC2Filmic(c.rgb); });
  out.map([](RGBf c) { return LinRGB2GammaRGB(c); });

  const std::string suffix = separate_checkpoints ? std::to_string(ckpnt) : std::string();
  const std::filesystem::path cp_path =
    out_path.parent_path() / (out_path.stem().string() + "-ckpnt" + suffix + ".png");
  encodePng(out, cp_path);
}

} // namespace eos
