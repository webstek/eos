// *********************************************************************************************
/// @file eos.cpp
/// @version 0.23
/// @date 2026-11-18
/// @author Kyle Webster
/// @brief Eos class implementation
// ********************************

#include "core/eos.hpp"
#include "base/utils.hpp"
#include "data/energynormalization.hpp"
#include "data/testscenes.hpp"

#include <chrono>
#include <cstdio>
#include <filesystem>

namespace eos {

void Eos::run() {
  using Clock       = std::chrono::steady_clock;
  const bool timing = config.report_timing;
  const auto start  = timing ? Clock::now() : Clock::time_point{};

  Clock::duration precompute{}, loading{}, rendering{}, post_process{}, writing{};

  // init tables
  reportStage(config.report_progress, "precomputing tables...");
  measure(timing, precompute, [] {
    (void)energynormalization::conductorTable();
    (void)energynormalization::dielectricTable();
  });

  // load scene
  reportStage(config.report_progress, "loading scene...");
  std::unique_ptr<Scene> scene;
  measure(timing, loading, [&] {
    switch (config.scene.mode) {
    case SceneLoadMode::FUNCTION:
      scene = scene_loader.loadScene(teapotMaterialTest);
      break;
    case SceneLoadMode::FILE:
      scene = scene_loader.loadScene(config.scene.path);
      break;
    }
  });

  // render!
  reportStage(config.report_progress, "rendering...");
  measure(timing, rendering, [&] {
    const auto integrator    = config.integrator.instantiate(scene.get());
    Renderer   renderer      = {&film, integrator.get()};
    renderer.report_progress = config.report_progress;
    renderer.spw             = config.spw;
    renderer.spc             = config.spc;
    renderer.render(timing ? &writing : nullptr);
  });
  rendering -= writing;

  // post-process and write
  reportStage(config.report_progress, "post-processing and writing images...");
  const auto p = config.film.path;
  measure(
    timing, writing, [&] { film.write(p.parent_path() / (p.stem().string() + "-no-pp.png")); });
  measure(timing, post_process, [&] { film.postProcess(); });
  measure(timing, writing, [&] { film.write(p); });

  if (timing) {
    const auto            total     = Clock::now() - start;
    constexpr const char *separator = "--------------------------------";
    std::printf("\n%-20s  %s\n", "stage", "time");
    std::puts(separator);
    printTimingRow("precomputation", precompute);
    printTimingRow("scene loading", loading);
    printTimingRow("rendering", rendering);
    printTimingRow("post-processing", post_process);
    printTimingRow("image writing", writing);
    std::puts(separator);
    printTimingRow("total", total);
  }
}

} // namespace eos
