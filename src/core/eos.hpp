// *********************************************************************************************
/// @file eos.hpp
/// @version 0.7
/// @date 2026-08-20
/// @author Kyle Webster
/// @brief Eos class definition
// ****************************
#pragma once

#include "base/color.hpp"
#include "base/numeric.hpp"
#include "base/parallelism.hpp"
#include "core/film.hpp"
#include "core/renderer.hpp"
#include "core/scene.hpp"

#include <string>

namespace eos {

/// @brief options for Eos renderer
struct EosConfig {
  FilmConfig           film;            ///< image/film options
  SceneConfig          scene;           ///< scene loading options
  PathIntegratorConfig integrator;      ///< integrator options
  bool                 report_progress; ///< print stage messages, progress bar, and ETA
  u32                  spw;             ///< samples rendered per progress wave
  u32                  spc;             ///< write a preview image every n waves (0 = off)
  bool                 report_timing = true; ///< print the final stage timing table
};

/// @brief class that manages resources while rendering
class Eos {
  EosConfig   config;       ///< eos config
  Film        film;         ///< final image buffer
  SceneLoader scene_loader; ///< loads scene from file or function

public:
  Eos(const EosConfig &cfg) : config(cfg), film(cfg.film) {}
  void run();
};

} // namespace eos
