// *********************************************************************************************
/// @file eos.hpp
/// @version 0.3
/// @date 2026 July 19
/// @author Kyle Webster
/// @brief Eos class definition
// ****************************
#pragma once

#include "base/color.hpp"
#include "base/parallelism.hpp"
#include "base/numeric.hpp"
#include "core/film.hpp"
#include "core/renderer.hpp"
#include "core/scene.hpp"

#include <string>

namespace eos {

struct SceneConfig {
  SceneLoadMode mode; ///< scene loading mode
  std::string path;   ///< path to scene to load
};

struct ParallelismConfig {
  ParallelismMode mode; ///< renderer compute mode
};

/// @brief options for Eos renderer
struct EosConfig {
  FilmConfig image;           ///< image options
  SceneConfig scene;          ///< scene loading options
  ParallelismConfig parallel; ///< parallelism options
};

/// @brief class that manages resources while rendering
class Eos {
  EosConfig      config;          ///< eos config
  Film           film;            ///< final image buffer
  SceneLoader    scene_loader;    ///< loads scene from file or function
  RendererLoader renderer_loader; ///< manages image rendering

public:
  Eos(const EosConfig &cfg) : config(cfg), film(cfg.image) {}
  void run();
};

} // namespace eos
