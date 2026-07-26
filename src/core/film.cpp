// *********************************************************************************************
/// @file film.cpp
/// @version 0.2
/// @date 2026-07-26
/// @author Kyle Webster
/// @brief Image film function implementations
// *******************************************

#include "core/film.hpp"

namespace eos {

void Film::write(const std::filesystem::path &out_path) {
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
