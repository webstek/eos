// *********************************************************************************************
/// @file eos.cpp
/// @version 0.21
/// @date 2026-11-13
/// @author Kyle Webster
/// @brief Eos class implementation
// ********************************

#include "core/eos.hpp"
#include "core/testscenes.hpp"
#include "data/energynormalization.hpp"

#include <filesystem>

namespace eos {

void Eos::run() {
  // init tables
  (void)energynormalization::conductorTable();
  (void)energynormalization::dielectricTable();

  // load scene
  std::unique_ptr<Scene> scene;
  switch (config.scene.mode) {
  case SceneLoadMode::FUNCTION:
    scene = scene_loader.loadScene(materialTest);
    break;
  case SceneLoadMode::FILE:
    scene = scene_loader.loadScene(config.scene.path);
    break;
  }

  // render!
  const auto integrator    = config.integrator.instantiate(scene.get());
  Renderer   renderer      = {&film, integrator.get()};
  renderer.report_progress = config.report_progress;
  renderer.spw             = config.spw;
  renderer.spc             = config.spc;
  renderer.render();

  // post-process and write
  const auto p = config.film.path;
  film.write(p);
  film.postProcess();
  film.write(p.parent_path() / (p.stem().string() + "-post.png"));
}

} // namespace eos
