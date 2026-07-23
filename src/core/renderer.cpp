// *********************************************************************************************
/// @file renderer.cpp
/// @version 0.2
/// @date 2026 July 20
/// @author Kyle Webster
/// @brief Renderer implementation
// *******************************

#include "renderer.hpp"

namespace eos {

void Renderer::renderMonolithic() const {
#if defined(EOS_OMP)
#pragma omp parallel for collapse(2) schedule(dynamic)
#endif
  for (u32 y = 0; y < film->px.h; y++) {
    for (u32 x = 0; x < film->px.w; x++) {
      R4Sampler rng(y * film->px.w + x);
      for (u32 i = 0; i < film->spp; i++) {
        const Radiance L = lightFieldStratumSample({x, y}, rng);
        film->splat(x, y, L.val);
      }
    }
  }
}

void Renderer::renderMPI() const {
  /// TODO: MPI rendering
  static_assert(false, "MPI rendering not implemented");
}

void Renderer::renderTile(const N2 &px, const N2 &dim) const {
  /// TODO: tile rendering
  static_assert(false, "Tile rendring not implemented");
}

Radiance const Renderer::lightFieldStratumSample(const N2 &idx, R4Sampler &rng) const {
  // generate camera sample
  const R4 xi      = rng.R4();
  const R2 uv_film = {(idx.x + xi.x) / film->px.w, (film->px.h - idx.y - xi.y) / film->px.h};
  const R2 U_lens  = {xi.w, xi.z};

  const CameraSampleCtx cs_ctx = {uv_film, U_lens};

  // integrate camera ray
  const Ray w_ray = scene->camera.generateRay(cs_ctx);
  return integrator->Li(w_ray);
}

} // namespace eos
