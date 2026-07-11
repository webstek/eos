// *********************************************************************************************
/// @file film.cpp
/// @version 0.1
/// @date 2026 July 10
/// @author Kyle Webster
/// @brief Image film function implementations
// *******************************************

#include "core/film.hpp"

namespace eos {

void Film::write(const std::string &path) {
  u8 *out = new u8[3 * px.n()];
  for (u64 i = 0; i < px.n(); i++) {
    const RGB24 c24 = px.at(i);
    out[3 * i]      = c24.rgb.x;
    out[3 * i + 1]  = c24.rgb.y;
    out[3 * i + 2]  = c24.rgb.z;
  }
  unsigned error = lodepng::encode(path.c_str(), out, px.w, px.h, LCT_RGB, 8);
  delete[] out;
}

} // namespace eos
