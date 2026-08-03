// *********************************************************************************************
/// @file integrators.cpp
/// @version 0.5
/// @date 2026-08-03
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
    return std::make_unique<SurfaceImportanceIntegrator>(scene, max_interactions);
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

    L += Li_sample->Li * bxdf::f(bxdf, w_o, w_l) * abs(w_l.z) / Li_sample->pdf;
  }

  return L;
}

// *********************************************************************************************
/// @section Importance surface scattering integrator

Radiance SurfaceImportanceIntegrator::Li(const Ray &ray, IntegratorSamplers &samplers) const {
  Radiance    L            = 0;
  Attenuation beta         = 1;
  u32         interactions = 0;
  Ray         r            = ray;
  bool        delta        = false;

  while (interactions < max_intr) {
    const auto intr = aggregate->intersect(r);

    if (!intr) { // misses scene, apply infinite lights
      for (auto inf_light : infinite_lights) { L += beta * inf_light->Le(r); }
      break;
    }

    if (!intr->surf) { // skip primitives with no surface
      r = {intr->geom.p, r.u};
      continue;
    }

    // hits surface: add emission, check max interactions, set delta
    L += beta * intr->surf->Le;
    if (++interactions > max_intr) { break; }
    const auto bxdf = intr->surf->bxdf;
    delta           = bxdf::isDelta(bxdf);

    const Vec3 u_o = -r.u;
    const Vec3 w_o = intr->geom.toLocal(u_o); // tangent-space outgoing direction

    if (!delta) { // light sampling if not delta
      const LightSampleCtx light_ctx = {intr->geom.p};
      const auto light_sample = light_sampler.sampleLight(light_ctx, samplers.light.R1());

      if (light_sample) { // Li sampling
        const auto Li_sample =
            light_sample->light->sampleLi(light_ctx, samplers.area_light.R2());

        if (Li_sample && !aggregate->intersectBool({intr->geom.p, Li_sample->w_l}, TOL,
                             Li_sample->d - TOL)) { // not occluded, add contribution
          const Vec3 w_l = intr->geom.toLocal(Li_sample->w_l);
          const R1   pdf = light_sample->pmf * Li_sample->pdf;
          /// TODO: update with MIS weights
          L += beta * Li_sample->Li * bxdf::f(bxdf, w_l, w_o) * abs(w_l.z) / pdf;
        }
      }
    }

    // bxdf u_i sampling
    BxDFSampleCtx bxdf_ctx    = {w_o};
    const auto    bxdf_sample = bxdf::sampleDir(bxdf, bxdf_ctx, samplers.bxdf.R2());
    if (!bxdf_sample) { return L; } // no new direction, return L

    /// TODO: update with MIS weights
    // update throughput, do RR termination, maybe update ray for next segment
    const Vec3 w_i = bxdf_sample->w;
    beta *= bxdf_sample->f * abs(w_i.z) / bxdf_sample->pdf;
    R1 rr_pdf = min(beta.supNorm(), 1.f);
    if (samplers.rr.R1() > rr_pdf) { break; }
    beta *= 1.0 / rr_pdf;

    const Vec3 u_i = intr->geom.toWorld(w_i);

    r = {intr->geom.p, u_i};
  }

  return L;
}

} // namespace eos
