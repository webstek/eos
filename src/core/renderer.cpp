// *********************************************************************************************
/// @file renderer.cpp
/// @version 0.7
/// @date 2026-08-10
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
      R4Sampler cam_rng(hash(x, y, seed));
      for (u32 i = 0; i < film->max_spp; i++) {
        const Radiance L = lightFieldStratumSample({x, y}, i, cam_rng);
        film->splat(x, y, L.val);
      }
    }
  }
  film->normalize();
}

void Renderer::renderMPI() const {
  /// TODO: MPI rendering
  throw;
}

void Renderer::renderTile(FilmTile *tile, const N2 &px, const N2 &dim) const {
  for (u32 j = 0; j < dim.y; j++) {
    for (u32 i = 0; i < dim.x; i++) {
      R4Sampler cam_rng(hash(px.x + i, px.y + j, seed));
      for (u32 k = 0; k < tile->max_spp; k++) {
        const Radiance L = lightFieldStratumSample({px.x + i, px.y + j}, k, cam_rng);
        tile->splat(i, j, L.val);
      }
    }
  }
}

Radiance const Renderer::lightFieldStratumSample(
    const N2 &idx, u32 n_sample, R4Sampler &rng) const {
  auto samplers = PathIntegratorSamplers::seed(idx, n_sample, seed);

  // generate camera sample
  const R4 xi      = rng.R4();
  const R2 uv_film = {(idx.x + xi.x) / film->px.w, (film->px.h - idx.y - xi.y) / film->px.h};
  const R2 U_lens  = {xi.w, xi.z};

  const CameraSampleCtx cs_ctx     = {uv_film, U_lens};
  const auto            cam_sample = scene->camera->sampleRay(cs_ctx);
  return integrator->Li(cam_sample.ray, samplers) / cam_sample.weight;
}

} // namespace eos
