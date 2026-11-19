// *********************************************************************************************
/// @file renderer.hpp
/// @version 0.11
/// @date 2026-11-18
/// @author Kyle Webster
/// @brief Renderer definition
// ***************************
#pragma once

#include "base/parallelism.hpp"
#include "base/transport.hpp"
#include "base/utils.hpp"
#include "core/film.hpp"
#include "core/integrators.hpp"
#include "core/numsamplers.hpp"
#include "core/scene.hpp"

#include <chrono>
#include <memory>

namespace eos {

/// @brief controls sampling and integration over path space
class Renderer {
  Film                  *film;       ///< film to splat samples to
  ReqPtr<PathIntegrator> integrator; ///< integrator for rendering

public:
  u64  seed            = 555;  ///< rng base seed
  bool report_progress = true; ///< print progress bar and ETA
  u32  spw             = 16;   ///< samples rendered per progress wave
  u32  spc             = 0;    ///< waves per checkpoint, 0 means no checkpoints

  Renderer(Film *film, ReqPtr<PathIntegrator> integrator)
      : film(film), integrator(integrator) {}

  /// @brief rendering dispatch to single machine or using mpi
  /// @param checkpoint_time optional accumulator for checkpoint image writing
  inline void render(std::chrono::steady_clock::duration *checkpoint_time = nullptr) const {
#ifndef EOS_MPI
    renderMonolithic(checkpoint_time);
#else
    renderMPI();
#endif
  }

private:
  void renderMonolithic(std::chrono::steady_clock::duration *checkpoint_time) const;
  void renderMPI() const; ///< render using mpi
  void renderTile(
    FilmTile *tile, const N2 &px, const N2 &dim) const; ///< renders a tile of the image
};

} // namespace eos
