// *********************************************************************************************
/// @file eos.cpp
/// @version 0.19
/// @date 2026-11-20
/// @author Kyle Webster
/// @brief entry point for eos renderer
// ************************************

#include "core/eos.hpp"
#include "CLI11.hpp"

#include <cmath>
#include <fenv.h>
#include <iomanip>
#include <iostream>
#include <map>
#include <sstream>

int main(int argc, char *argv[]) {

  // #if defined(EOS_DEBUG)
  //   feenableexcept(FE_INVALID | FE_DIVBYZERO);
  // #endif

  // *******************************************************************************************
  /// @section defaults

  // image options
  eos::u32    spp      = 1 << 4;
  eos::u32    width    = 1600;
  eos::u32    height   = 900;
  eos::u32    tiling   = 8;
  std::string out_path = "./img/image.png";

  // scene options
  eos::SceneLoadMode scene_mode = eos::SceneLoadMode::FUNCTION;
  std::string        in_path    = "";
  std::string        scene_name = "sunset";
  eos::R1            time       = 0;

  // animation options
  eos::AnimationConfig animation;
  eos::u32             frame_count = 0;

  // integrator options
  eos::PathIntegratorType integrator_type = eos::PathIntegratorType::BPT;
  eos::u32                max_segments    = 64;

  // progress options
  bool     report_progress = true;
  bool     report_timing   = true;
  eos::u32 spw             = 16; // samples per wave

  // checkpoint options
  eos::u32 spc                  = 0; // samples per checkpoint
  bool     separate_checkpoints = false;

  // *******************************************************************************************
  /// @section parse command line args and run

  CLI::App app{"eos renderer"};
  argv = app.ensure_utf8(argv);

  app.add_option("-s,--spp", spp, "Samples per pixel")->capture_default_str();
  app.add_option("-x,--width", width, "Image width")->capture_default_str();
  app.add_option("-y,--height", height, "Image height")->capture_default_str();
  app.add_option("-T,--tile", tiling, "Image tile size")->capture_default_str();
  app.add_option("-o,--out_path", out_path, "Output image path")->capture_default_str();

  const std::map<std::string, std::unique_ptr<eos::Scene> (*)(eos::R1)> scene_functions{
    {"sunset", eos::sunset},
    {"studio", eos::studio},
    {"cloud-teapot", eos::objMaterialCloudTeapot},
    {"jade-teapot", eos::objMaterialJadeTeapot},
    {"crystal-teapot", eos::objMaterialCrystalTeapot},
    {"milled-teapot", eos::objMaterialMilledTeapot},
    {"teapot-group", eos::materialSeries},
    {"wdas-cloud", eos::wdasCloud},
    {"volume-caustic", eos::volumeCaustic},
    {"sphere-trio", eos::sphereTrio},
    {"material-test", eos::materialTest},
    {"dragon", eos::objMaterialDragon},
    {"xyzrgb-dragon", eos::objMaterialXyzrgbDragon},
    {"armadillo", eos::objMaterialArmadillo},
    {"material-series", eos::objMaterialSeries},
    {"darkmoon", eos::darkmoon},
    {"gold-teapot-box", eos::goldTeapotBox},
    {"veach-ajar", eos::veachAjar}};
  auto *scene_file = app.add_option("-f,--scene", in_path, "Scene file path")
                       ->check(CLI::ExistingFile);
  app.add_option("--scene-function", scene_name, "Built-in scene function")
    ->transform(CLI::IsMember(scene_functions, CLI::ignore_case))
    ->capture_default_str()
    ->excludes(scene_file);
  auto *single_time = app.add_option("-t", time, "Scene animation time")
                        ->type_name("time")
                        ->capture_default_str();

  auto *animate = app.add_flag("--animate", animation.enabled, "Render an image sequence");
  animate->excludes(single_time);
  app.add_option("--frame", animation.frame, "First frame to render (zero-based)")
    ->check(CLI::NonNegativeNumber)
    ->needs(animate)
    ->capture_default_str();
  app.add_option("--frame-count", frame_count, "Maximum number of animation frames to render")
    ->check(CLI::PositiveNumber)
    ->needs(animate);
  app.add_option("--time-start", animation.time_start, "Initial scene animation parameter")
    ->needs(animate)
    ->capture_default_str();
  app.add_option("--time-end", animation.time_end, "Exclusive final scene animation parameter")
    ->needs(animate)
    ->capture_default_str();
  app.add_option("--duration", animation.duration, "Animation playback duration in seconds")
    ->check(CLI::PositiveNumber)
    ->needs(animate)
    ->capture_default_str();
  app.add_option("--fps", animation.fps, "Animation playback frames per second")
    ->check(CLI::PositiveNumber)
    ->needs(animate)
    ->capture_default_str();

  std::map<std::string, eos::PathIntegratorType> integrator_map{
    {"direct", eos::PathIntegratorType::DIRECT}, {"spt", eos::PathIntegratorType::SPT},
    {"vpt", eos::PathIntegratorType::VPT}, {"svpt", eos::PathIntegratorType::SVPT},
    {"sbpt", eos::PathIntegratorType::SBPT}, {"bpt", eos::PathIntegratorType::BPT}};
  app.add_option("--integrator", integrator_type, "PathIntegrator type")
    ->transform(CLI::CheckedTransformer(integrator_map, CLI::ignore_case));

  app.add_option("-b,--max-segments", max_segments, "Maximum number of path segments")
    ->capture_default_str();

  app.add_flag(
    "!--noreport-progress", report_progress, "Disable stage messages, progress bar, and ETA");
  app.add_flag("!--no-timing", report_timing, "Disable the final stage timing table");

  app.add_option("-W,--spw", spw, "Samples per wave")->capture_default_str();

  app
    .add_option(
      "-C,--samples-per-checkpoint", spc, "Write a preview image every n samples (0 = off)")
    ->capture_default_str();
  app.add_flag("--separate-checkpoints", separate_checkpoints,
    "Write each checkpoint to its own numbered file");

  CLI11_PARSE(app, argc, argv);
  const auto scene_function = scene_functions.at(scene_name);
  if (!scene_function) {
    std::cerr << "Scene function '" << scene_name << "' is not implemented yet.\n";
    return 1;
  }
  if (integrator_type == eos::PathIntegratorType::SBPT) {
    std::cerr << "Warning: SBPT is deprecated and may produce incorrect results.\n";
  }
  if (!in_path.empty()) { scene_mode = eos::SceneLoadMode::FILE; }

  // set config from CLI args
  eos::EosConfig config;
  config.film            = {spp, width, height, tiling, out_path, separate_checkpoints};
  config.scene           = {scene_mode, in_path, time};
  config.scene_function  = scene_function;
  config.integrator      = {integrator_type, max_segments};
  config.report_progress = report_progress;
  config.report_timing   = report_timing;
  config.spw             = spw;
  config.spc             = spc;

  // run the program!
  if (animation.enabled) { // render an animation sequence
    // one-time computations for starting frame
    const auto img_path   = config.film.path;
    eos::R1    t_interval = animation.time_end - animation.time_start;
    eos::R1    t_start    = animation.time_start;
    config.scene.time     = t_start;
    eos::Eos eos          = eos::Eos(config);
    eos.precomputation(); // precompute tables/LUTs
    eos.loadScene();      // load initial scene, builds BVHs, etc.

    eos::u32 n_frames = static_cast<eos::u32>(std::ceil(animation.duration * animation.fps));
    for (eos::u32 i = animation.frame;
         i < n_frames && (frame_count == 0 || i - animation.frame < frame_count); ++i) {
      eos::R1 t = t_start + t_interval * (i / static_cast<eos::R1>(n_frames));

      // update per-frame config
      eos.setSceneTime(t);
      std::ostringstream frame_number;
      frame_number << std::setfill('0') << std::setw(6) << i;
      eos.setOutputPath(
        img_path.parent_path() /
        (img_path.stem().string() + "-" + frame_number.str() + img_path.extension().string()));

      // reload scene, render, write image
      eos.reloadScene();
      eos.render(static_cast<eos::u64>(i) + 555);
      eos.finalize();
    }
  } else { // render a single frame
    eos::Eos eos = eos::Eos(config);
    eos.run();
  }
  return 0;
}
