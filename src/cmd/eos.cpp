// *********************************************************************************************
/// @file eos.cpp
/// @version 0.8
/// @date 2026-08-01
/// @author Kyle Webster
/// @brief entry point for eos renderer
// ************************************

#include "core/eos.hpp"
#include <fenv.h>

int main(int argc, char *argv[]) {

#if defined(EOS_DEBUG)
  feenableexcept(FE_INVALID | FE_DIVBYZERO);
#endif

  /// TODO: parse command line options into EosOptions
  eos::EosConfig config;

  // image options
  constexpr eos::u32 spp      = 1 << 5;
  eos::u32           width    = 1600;
  eos::u32           height   = 900;
  eos::u32           tiling   = 8;
  std::string        out_path = "./img/image.png";
  config.film                 = {spp, width, height, tiling, out_path};

  // scene options
  eos::SceneLoadMode scene_mode = eos::SceneLoadMode::FUNCTION;
  std::string        in_path    = "";
  config.scene                  = {scene_mode, in_path};

  // integrator options
  eos::IntegratorType integrator_type  = eos::IntegratorType::DIRECT_ILLUM;
  eos::u32            max_interactions = 1;
  config.integrator                    = {integrator_type, max_interactions};

  // eos app
  eos::Eos eos = eos::Eos(config);
  eos.run();

  return 0;
}
