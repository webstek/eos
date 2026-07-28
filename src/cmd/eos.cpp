// *********************************************************************************************
/// @file eos.cpp
/// @version 0.7
/// @date 2026-07-28
/// @author Kyle Webster
/// @brief entry point for eos renderer
// ************************************

#include "core/eos.hpp"

int main(int argc, char *argv[]) {

  /// TODO: parse command line options into EosOptions
  eos::EosConfig config;

  // image options
  constexpr eos::u32 spp      = 1 << 10;
  eos::u32           width    = 600;
  eos::u32           height   = 400;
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
