// *********************************************************************************************
/// @file renderer.hpp
/// @version 0.7
/// @date 2026-08-10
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

#include <memory>

namespace eos {

/// @brief controls sampling across
class Renderer {
  Film                  *film;       ///< film to splat samples to
  ReqPtr<Scene>          scene;      ///< view of scene to render
  ReqPtr<PathIntegrator> integrator; ///< integrator for rendering

public:
  u64 seed = 555; ///< rng base seed

  Renderer(Film *film, ReqPtr<Scene> scene, ReqPtr<PathIntegrator> integrator)
      : film(film), scene(scene), integrator(integrator) {}

  /// @brief rendering dispatch to single machine or using mpi
  inline void render() const {
#ifndef EOS_MPI
    renderMonolithic();
#else
    renderMPI();
#endif
  }

private:
  void renderMonolithic() const; ///< render on a single machine
  void renderMPI() const;        ///< render using mpi
  void renderTile(
      FilmTile *tile, const N2 &px, const N2 &dim) const; ///< renders a tile of the image

  /// @brief returns the value of a light field sample within the strata index
  Radiance const lightFieldStratumSample(const N2 &idx, u32 n_sample, R4Sampler &rng) const;
};

} // namespace eos
