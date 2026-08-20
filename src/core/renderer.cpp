// *********************************************************************************************
/// @file renderer.cpp
/// @version 0.9
/// @date 2026-08-20
/// @author Kyle Webster
/// @brief Renderer implementation
// *******************************

#include "renderer.hpp"

namespace eos {

void Renderer::renderMonolithic() const {
  const auto start = std::chrono::steady_clock::now();
  for (u32 wave = 0; wave < film->max_spp; wave += spw) { // wave of samples
#if defined(EOS_OMP)
#pragma omp parallel for collapse(2) schedule(dynamic)
#endif
    for (u32 y = 0; y < film->px.h; y++) {
      for (u32 x = 0; x < film->px.w; x++) {
        NumSampler sampler(hash(x, y, seed));
        for (u32 k = wave; k < min(wave + spw, film->max_spp); k++) {
          sampler.setSampleIdx(k);
          const Radiance L = lightFieldStratumSample({x, y}, sampler);
          film->splat(x, y, L.val);
        }
      }
    }

    if (wpc > 0 && wave % wpc == 0) { film->checkpoint(wave / wpc); }
    if (report_progress) {
      const f64 elapsed =
        std::chrono::duration<f64>(std::chrono::steady_clock::now() - start).count();
      printRenderProgress(wave, spw, film->max_spp, elapsed);
    }
  }
  if (report_progress) { std::printf("\n"); }

  film->normalize();
}

void Renderer::renderMPI() const {
  /// TODO: MPI rendering
  throw;
}

void Renderer::renderTile(FilmTile *tile, const N2 &px, const N2 &dim) const {
  for (u32 j = 0; j < dim.y; j++) {
    for (u32 i = 0; i < dim.x; i++) {
      NumSampler sampler(hash(px.x + i, px.y + j, seed));
      for (u32 k = 0; k < tile->max_spp; k++) {
        sampler.setSampleIdx(k);
        const Radiance L = lightFieldStratumSample({px.x + i, px.y + j}, sampler);
        tile->splat(i, j, L.val);
      }
    }
  }
}

Radiance const Renderer::lightFieldStratumSample(const N2 &stratum, NumSampler &sampler) const {

  // generate camera sample
  const R4 xi      = sampler.R4();
  const R2 uv_film = {
    (stratum.x + xi.x) / film->px.w, (film->px.h - stratum.y - xi.y) / film->px.h};
  const R2 U_lens = {xi.z, xi.w};

  const CameraSampleCtx cs_ctx     = {uv_film, U_lens};
  const auto            cam_sample = scene->camera->sampleRay(cs_ctx);
  return integrator->Li(cam_sample.ray, sampler) / cam_sample.weight;
}

} // namespace eos
