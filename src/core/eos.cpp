// *********************************************************************************************
/// @file eos.cpp
/// @version 0.22
/// @date 2026-11-16
/// @author Kyle Webster
/// @brief Eos class implementation
// ********************************

#include "core/eos.hpp"
#include "data/energynormalization.hpp"
#include "data/testscenes.hpp"

#include <cstdio>
#include <filesystem>

namespace eos {

void Eos::run() {
  const auto report_stage = [this](const char *message) {
    if (config.report_progress) {
      std::puts(message);
      std::fflush(stdout);
    }
  };

  // init tables
  report_stage("Precomputing tables...");
  (void)energynormalization::conductorTable();
  (void)energynormalization::dielectricTable();

  // load scene
  report_stage("Loading scene...");
  std::unique_ptr<Scene> scene;
  switch (config.scene.mode) {
  case SceneLoadMode::FUNCTION:
    scene = scene_loader.loadScene(teapotMaterialTest);
    break;
  case SceneLoadMode::FILE:
    scene = scene_loader.loadScene(config.scene.path);
    break;
  }

  // render!
  report_stage("Rendering...");
  const auto integrator    = config.integrator.instantiate(scene.get());
  Renderer   renderer      = {&film, integrator.get()};
  renderer.report_progress = config.report_progress;
  renderer.spw             = config.spw;
  renderer.spc             = config.spc;
  renderer.render();

  // post-process and write
  report_stage("Post-processing and writing images...");
  const auto p = config.film.path;
  film.write(p);
  film.postProcess();
  film.write(p.parent_path() / (p.stem().string() + "-post.png"));
}

} // namespace eos
