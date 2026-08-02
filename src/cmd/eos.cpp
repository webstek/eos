// *********************************************************************************************
/// @file eos.cpp
/// @version 0.9
/// @date 2026-08-02
/// @author Kyle Webster
/// @brief entry point for eos renderer
// ************************************

#include "core/eos.hpp"
#include "CLI11.hpp"

#include <fenv.h>

int main(int argc, char *argv[]) {

#if defined(EOS_DEBUG)
  feenableexcept(FE_INVALID | FE_DIVBYZERO);
#endif

  /// TODO: parse command line options into EosOptions
  eos::EosConfig config;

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
  eos::IntegratorType integrator_type  = eos::IntegratorType::DIRECT_ILLUM;
  eos::u32            max_interactions = 1;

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

  std::map<std::string, eos::IntegratorType> integrator_map{
      {"direct", eos::IntegratorType::DIRECT_ILLUM},
      /// TODO: add other integrators
  };
  app.add_option("--integrator", integrator_type, "Integrator type")
      ->transform(CLI::CheckedTransformer(integrator_map, CLI::ignore_case));

  app.add_option("-b,--max-interactions", max_interactions, "Maximum number of interactions")
      ->capture_default_str();

  CLI11_PARSE(app, argc, argv);
  if (!in_path.empty()) { scene_mode = eos::SceneLoadMode::FILE; }

  config.film       = {spp, width, height, tiling, out_path};
  config.scene      = {scene_mode, in_path};
  config.integrator = {integrator_type, max_interactions};

  eos::Eos eos = eos::Eos(config);
  eos.run();

  return 0;
}
