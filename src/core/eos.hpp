// *********************************************************************************************
/// @file eos.hpp
/// @version 0.2
/// @date 2026 July 10
/// @author Kyle Webster
/// @brief Eos class definition
// ****************************
#pragma once

#include "base/color.hpp"
#include "base/numeric.hpp"
#include "core/film.hpp"
#include "core/renderer.hpp"
#include "core/scene.hpp"

#include <string>

namespace eos {

/// @brief options for Eos renderer
struct EosConfig {
  struct {
    u32         spp    = 1;         ///< samples per pixel
    u32         width  = 400;       ///< image width in pixels
    u32         height = 300;       ///< image height in pixels
    std::string path   = "img.png"; ///< output image path
  } image;                          ///< image options
  struct {
    SceneLoadMode mode = SceneLoadMode::FUNCTION; ///< scene loading mode
    std::string   path = "";                      ///< path for scene file loading
  } scene;                                        ///< scene loading options
  struct {
    bool mpi    = false; ///< use distributed renderer
    bool openmp = true;  ///< use OpenMP multithreading
  } parallel;            ///< parallelism options
};

/// @brief class that manages resources while rendering
class Eos {
  Film        film;         ///< final image buffer
  SceneLoader scene_loader; ///< loads scene from file or function
  Renderer    renderer;     ///< manages image rendering
  EosConfig   config;       ///< eos config

public:
  Eos(const EosConfig &opt) : config(opt), film(opt.image.width, opt.image.height) {}
  void run();
};

} // namespace eos
