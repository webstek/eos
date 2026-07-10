// *********************************************************************************************
/// @file eos.hpp
/// @version 0.1
/// @date 2026 July 9
/// @author Kyle Webster
/// @brief Eos class definition
// ****************************
#pragma once
#include "base/color.hpp"
#include "base/image.hpp"
#include "base/numeric.hpp"
#include "core/renderer.hpp"

namespace eos {

/// @brief options for Eos renderer
struct EosConfig {
  struct {
    u32 spp    = 1;   ///< samples per pixel
    u32 width  = 400; ///< image width in pixels
    u32 height = 300; ///< image height in pixels
  } image;            ///< image options
};

/// @brief class that manages resources while rendering
class Eos {
  Image<RGBf> image;
  Renderer    renderer;

public:
  Eos(const EosConfig &opt) {}
};

} // namespace eos
