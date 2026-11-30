// *********************************************************************************************
/// @file eos.hpp
/// @version 0.10
/// @date 2026-11-20
/// @author Kyle Webster
/// @brief Eos class definition
// ****************************
#pragma once

#include "base/numeric.hpp"
#include "core/film.hpp"
#include "core/renderer.hpp"
#include "core/scene.hpp"
#include "data/testscenes.hpp"

namespace eos {

/// @brief animation playback and scene-time options
struct AnimationConfig {
  bool enabled    = false; ///< render a sequence instead of a single frame
  R1   time_start = 0;     ///< initial scene animation parameter
  R1   time_end   = 1;     ///< exclusive final scene animation parameter
  R1   duration   = 4;     ///< playback duration in seconds
  R1   fps        = 24;    ///< playback frames per second
  u32  frame      = 0;     ///< first frame to render (zero-based)
};

/// @brief options for Eos renderer
struct EosConfig {
  FilmConfig           film;                 ///< image/film options
  SceneConfig          scene;                ///< scene loading options
  PathIntegratorConfig integrator;           ///< integrator options
  bool                 report_progress;      ///< print stage messages, progress bar, and ETA
  u32                  spw;                  ///< samples rendered per progress wave
  u32                  spc;                  ///< write a preview image every n waves (0 = off)
  bool                 report_timing = true; ///< print the final stage timing table
  std::unique_ptr<Scene> (*scene_function)(R1) = sunset; ///< built-in scene to load
};

/// @brief class that manages resources while rendering
class Eos {
  EosConfig              config;       ///< eos config
  Film                   film;         ///< final image buffer
  SceneLoader            scene_loader; ///< loads scene from file or function
  std::unique_ptr<Scene> scene;        ///< owning pointer to scene data

public:
  Eos(const EosConfig &cfg) : config(cfg), film(cfg.film) {}
  void run(); ///< full pipeline for a single frame

  /// @section staged computation
  inline void precomputation() const { // energy normalization tables
    (void)energynormalization::conductorTable();
    (void)energynormalization::dielectricTable();
  }
  constexpr void loadScene() { // load a scene for rendering
    switch (config.scene.mode) {
    case SceneLoadMode::FUNCTION:
      scene = scene_loader.loadScene(config.scene_function, config.scene.time);
      break;
    case SceneLoadMode::FILE:
      scene = scene_loader.loadScene(config.scene.path, config.scene.time);
      break;
    }
  }
  constexpr void reloadScene() { // reload a scene with a new animation parameter
    if (scene->rebuild_on_reload) {
      loadScene();
    } else { // update scene without rebuilding BVHs
      /// TODO: allow scene loader to load partial scenes
    }
  }
  inline void render(u64 seed = 555) { // use current config for a new rendering
    film.clear();
    const auto integrator    = config.integrator.instantiate(scene.get());
    Renderer   renderer      = {&film, integrator.get()};
    renderer.seed            = seed;
    renderer.report_progress = config.report_progress;
    renderer.spw             = config.spw;
    renderer.spc             = config.spc;
    renderer.render();
  }
  constexpr void finalize() {
    film.postProcess();
    film.write(config.film.path);
  }

  /// @section config editors
  inline void setOutputPath(std::filesystem::path path) {
    config.film.path = path;
    film.out_path    = path;
  }
  inline void setSceneTime(R1 t) { config.scene.time = t; }
};

} // namespace eos
