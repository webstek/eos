// *********************************************************************************************
/// @file integrators.cpp
/// @version 0.2
/// @date 2026-06-26
/// @author Kyle Webster
/// @brief Integrator implementations
// **********************************

#include "integrators.hpp"

namespace eos {

std::unique_ptr<Integrator> IntegratorConfig::instantiate(ReqPtr<Scene> scene) const {
  switch (type) {
  case DIRECT_ILLUM:
    return std::make_unique<DIIntegrator>(scene);
  case IMPORTANCE_SURF:
    throw;
  case IMPORTANCE_VOL:
    throw;
  }
}

Radiance DIIntegrator::Li(const Ray &ray) const {
  Radiance L = 0;

  const auto intr = aggregate->intersect(ray);
  if (!intr) { // misses scene, apply infinite lights
    for (auto inf_light : infinite_lights) { L += inf_light->Le(ray); }
    return L;
  }

  // DI does not support elements without surfaces
  if (!intr->surf) { assert(false && "Primitives must have surfaces for DI"); }

  const LightSampleCtx ls_ctx = {intr->gintr.p};
  for (auto light : lights) {
    /// TODO: light DI sampling, material->bxdf, bxdf implementations
  }

  return L;
}

} // namespace eos
