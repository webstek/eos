// *********************************************************************************************
/// @file eos.cpp
/// @version 0.4
/// @date 2026 July 19
/// @author Kyle Webster
/// @brief entry point for eos renderer
// ************************************

#include "core/eos.hpp"

int main(int argc, char *argv[]) {

  /// TODO: parse command line options into EosOptions
  eos::EosConfig config;

  // image options
  eos::u32 spp = 1;
  eos::u32 width = 600;
  eos::u32 height = 300;
  eos::u32 tiling = 8;
  std::string out_path = "./img/image.png";
  config.image = { spp, width, height, tiling, out_path };

  // scene options
  eos::SceneLoadMode scene_mode = eos::SceneLoadMode::FUNCTION;
  std::string in_path = "";
  config.scene = { scene_mode, in_path };

  // parallelism options
  eos::ParallelismMode parallelism_mode;
  config.parallel = { parallelism_mode };

  // eos app
  eos::Eos eos = eos::Eos(config);
  eos.run();

  return 1;
}
