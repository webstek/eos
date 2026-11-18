// *********************************************************************************************
/// @file renderer.cpp
/// @version 0.10
/// @date 2026-09-14
/// @author Kyle Webster
/// @brief Renderer implementation
// *******************************

#include "renderer.hpp"

namespace eos {

void Renderer::renderMonolithic(std::chrono::steady_clock::duration *checkpoint_time) const {
  using Clock = std::chrono::steady_clock;
  const auto start = report_progress ? Clock::now() : Clock::time_point{};
  for (u32 wave = 0; wave < film->max_spp; wave += spw) { // wave of samples
#if defined(EOS_OMP)
#pragma omp parallel for collapse(2) schedule(dynamic)
#endif
    for (u32 y = 0; y < film->px.h; y++) {
      for (u32 x = 0; x < film->px.w; x++) {
        NumSampler sampler(hash(x, y, seed));
        for (u32 k = wave; k < min(wave + spw, film->max_spp); k++) {
          sampler.setSampleIdx(k);
          integrator->integrate(film, {x, y}, sampler);
        }
      }
    }

    if (spc > 0 && (wave % spc == 0)) {
      const auto checkpoint_start = checkpoint_time ? Clock::now() : Clock::time_point{};
      film->checkpoint(wave / spc);
      if (checkpoint_time) { *checkpoint_time += Clock::now() - checkpoint_start; }
    }
    if (report_progress) {
      const f64 elapsed = std::chrono::duration<f64>(Clock::now() - start).count();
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
        integrator->integrate(film, {px.x + i, px.y + j}, sampler);
      }
    }
  }
}

} // namespace eos
