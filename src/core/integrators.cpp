// *********************************************************************************************
/// @file integrators.cpp
/// @version 0.4
/// @date 2026-08-01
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

// *********************************************************************************************
/// @section Direct Illumination integrator

Radiance DIIntegrator::Li(const Ray &ray, IntegratorSamplers &samplers) const {
  Radiance L = 0;

  const auto intr = aggregate->intersect(ray);
  if (!intr) { // misses scene, apply infinite lights
    for (auto inf_light : infinite_lights) { L += inf_light->Le(ray); }
    return L;
  }

  // DI does not support elements without surfaces
  if (!intr->surf) { assert(false && "Primitives must have surfaces for DI"); }

  // Compute DI
  const Vec3 o   = -ray.u; // assumes ray directions are normalized in world-space
  const Vec3 w_o = intr->geom.toLocal(o);

  auto bxdf = intr->surf->bxdf;

  for (auto light : light_sampler.lights) { // loop through lights
    const auto Li_sample = light->sampleLi({intr->geom.p}, samplers.area_light.R2());
    if (!Li_sample) continue;

    const Vec3 w_l = intr->geom.toLocal(Li_sample->w_l);
    if (aggregate->intersectBool({intr->geom.p, Li_sample->w_l}, TOL, Li_sample->d - TOL)) {
      continue; // occluded
    }

    L += Li_sample->Li * bxdf::f(bxdf, w_o, w_l) * std::abs(w_l.z) / Li_sample->pdf;
  }

  return L;
}

// *********************************************************************************************
/// @section Importance surface scattering integrator
/// TODO: path tracing integrator

} // namespace eos
