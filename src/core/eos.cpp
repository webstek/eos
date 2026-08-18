// *********************************************************************************************
/// @file eos.cpp
/// @version 0.16
/// @date 2026-08-16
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
    scene = scene_loader.loadScene(volumeCaustic);
    break;
  case SceneLoadMode::FILE:
    scene = scene_loader.loadScene(config.scene.path);
    break;
  }

  // render!
  const auto     integrator = config.integrator.instantiate(scene.get());
  const Renderer renderer   = {&film, scene.get(), integrator.get()};
  renderer.render();

  // post-process and write
  const auto p = config.film.path;
  film.write(p);
  film.postProcess();
  film.write(p.parent_path() / (p.stem().string() + "-post.png"));
}

} // namespace eos
