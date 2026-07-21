// *********************************************************************************************
/// @file renderer.cpp
/// @version 0.2
/// @date 2026 July 20
/// @author Kyle Webster
/// @brief Renderer implementation
// *******************************

#include "renderer.hpp"

namespace eos {

void SequentialRenderer::render(ReqPtr<Scene> scene, Film &film) {
  auto camera     = scene->getCamera();
  auto integrator = scene->createIntegrator();

  for (u32 y = 0; y < film.px.h; y++) {
    for (u32 x = 0; x < film.px.w; x++) {
      for (u32 i = 0; i < film.spp; i++) {
        /// TODO: rng, gen camera ray, integrate ray, splat onto film
      }
    }
  }
}

} // namespace eos
