// *********************************************************************************************
/// @file renderer.hpp
/// @version 0.3
/// @date 2026 July 22
/// @author Kyle Webster
/// @brief Renderer definition
// ***************************
#pragma once

#include "base/parallelism.hpp"
#include "base/transport.hpp"
#include "base/utiltypes.hpp"
#include "core/film.hpp"
#include "core/integrators.hpp"
#include "core/numsamplers.hpp"
#include "core/scene.hpp"

namespace eos {

/// @brief controls sampling across
class Renderer {
  Film                       *film;       ///< film to splat samples to
  ReqPtr<Scene>               scene;      ///< view of scene to render
  std::unique_ptr<Integrator> integrator; ///< integrator for rendering

public:
  Renderer(Film *film, ReqPtr<Scene> scene)
      : film(film), scene(scene), integrator(std::make_unique<Integrator>(scene)) {}

  /// @brief rendering dispatch to single machine or using mpi
  inline void render() const {
#ifndef EOS_MPI
    renderMonolithic();
#else
    renderMPI();
#endif
  }

private:
  void renderMonolithic() const;                      ///< render on a single machine
  void renderMPI() const;                             ///< render using mpi
  void renderTile(const N2 &px, const N2 &dim) const; ///< renders a tile of the image

  /// @brief returns the value of a light field sample within the strata index
  Radiance const lightFieldStratumSample(const N2 &idx, R4Sampler &rng) const;
};

} // namespace eos
