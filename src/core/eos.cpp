// *********************************************************************************************
/// @file eos.cpp
/// @version 0.17
/// @date 2026-08-20
/// @author Kyle Webster
/// @brief Eos class implementation
// ********************************

#include "core/eos.hpp"
#include "core/testscenes.hpp"

#include <filesystem>

namespace eos {

void Eos::run() {
  // load scene
  std::unique_ptr<Scene> scene;
  switch (config.scene.mode) {
  case SceneLoadMode::FUNCTION:
    scene = scene_loader.loadScene(cornellBox);
    break;
  case SceneLoadMode::FILE:
    scene = scene_loader.loadScene(config.scene.path);
    break;
  }

  // render!
  const auto integrator    = config.integrator.instantiate(scene.get());
  Renderer   renderer      = {&film, scene.get(), integrator.get()};
  renderer.report_progress = config.report_progress;
  renderer.spw             = config.spw;
  renderer.wpc             = config.wpc;
  renderer.render();

  // post-process and write
  const auto p = config.film.path;
  film.write(p);
  film.postProcess();
  film.write(p.parent_path() / (p.stem().string() + "-post.png"));
}

} // namespace eos
