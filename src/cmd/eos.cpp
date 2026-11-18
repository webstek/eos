// *********************************************************************************************
/// @file eos.cpp
/// @version 0.17
/// @date 2026-10-09
/// @author Kyle Webster
/// @brief entry point for eos renderer
// ************************************

#include "core/eos.hpp"
#include "CLI11.hpp"

#include <fenv.h>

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

  // integrator options
  eos::PathIntegratorType integrator_type = eos::PathIntegratorType::SURF_VOL_SCATTERING;
  eos::u32                max_segments    = 1;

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

  app.add_option("-f,--scene", in_path, "Scene file path")->check(CLI::ExistingFile);

  std::map<std::string, eos::PathIntegratorType> integrator_map{
    {"direct lighting", eos::PathIntegratorType::DIRECT_ILLUM},
    {"surface scattering", eos::PathIntegratorType::SURF_SCATTERING},
    {"volume scattering", eos::PathIntegratorType::VOL_SCATTERING},
    {"surface & volume scattering", eos::PathIntegratorType::SURF_VOL_SCATTERING},
    {"bidirectional surface scattering",
      eos::PathIntegratorType::BIDIRECTIONAL_SURF_SCATTERING},
    {"bidirectional path tracing", eos::PathIntegratorType::BPT}};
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
  if (!in_path.empty()) { scene_mode = eos::SceneLoadMode::FILE; }

  eos::EosConfig config;
  config.film            = {spp, width, height, tiling, out_path, separate_checkpoints};
  config.scene           = {scene_mode, in_path};
  config.integrator      = {integrator_type, max_segments};
  config.report_progress = report_progress;
  config.report_timing   = report_timing;
  config.spw             = spw;
  config.spc             = spc;
  eos::Eos eos           = eos::Eos(config);
  eos.run();

  return 0;
}
