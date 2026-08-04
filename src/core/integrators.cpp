// *********************************************************************************************
/// @file integrators.cpp
/// @version 0.6
/// @date 2026-08-04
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
  Radiance    L        = 0;
  Attenuation beta     = 1;
  u32         segments = 0;
  Ray         r        = ray;
  bool        delta_f  = false;

  // MIS variables
  R1             pdf_i_from_f;
  LightSampleCtx prev_ls_ctx;

  while (true) {
    const auto intr = aggregate->intersect(r);

    if (!intr) { // misses scene, apply infinite lights
      for (auto inf_light : infinite_lights) {
        const Radiance L_e = inf_light->Le(r);
        if (segments == 0 || delta_f) { // no f estimate to do MIS for
          L += beta * L_e;
        } else { // f estimator MIS contribution from prev bounce
          const R1 pdf_i_from_l = light_sampler.pmfLight(prev_ls_ctx, inf_light) *
                                  inf_light->pdfLi(prev_ls_ctx, r.u);
          const R1 w_f          = powerHeuristic(1, pdf_i_from_f, 1, pdf_i_from_l);
          L += beta * w_f * L_e;
        }
      }
      break;
    }

    if (!intr->surf) { // skip primitives with no surface
      r = {intr->geom.p, r.u};
      continue;
    }

    const Radiance L_e = intr->surf->Le;
    if (L_e.nonzero() && intr->surf->emission) { // hits surface, add emission

      if (delta_f) { // no MIS from previous bounce
        L += beta * L_e;
      } else { // f estimator MIS contribution from prev bounce
        const R1 pdf_i_from_l = light_sampler.pmfLight(prev_ls_ctx, intr->surf->emission) *
                                intr->surf->emission->pdfLi(prev_ls_ctx, r.u);
        const R1 w_f          = powerHeuristic(1, pdf_i_from_f, 1, pdf_i_from_l);
        L += beta * w_f * L_e;
      }
    }

    // check if at maximum segments
    if (segments++ == max_segs) { break; }
    const auto bxdf = intr->surf->bxdf;
    delta_f         = bxdf::isDelta(bxdf);

    const Vec3 u_o = -r.u;
    const Vec3 w_o = intr->geom.toLocal(u_o); // tangent-space outgoing direction

    /// TODO: refactor direct lighting estimator to another function
    if (!delta_f) { // L_d estimator MIS contribution
      // light sampling
      const LightSampleCtx light_ctx = {intr->geom.p};
      const auto light_sample = light_sampler.sampleLight(light_ctx, samplers.light.R1());

      if (light_sample) { // L_d sampling
        const auto Li_sample =
            light_sample->light->sampleLi(light_ctx, samplers.area_light.R2());

        // make sure f is non-zero
        const Vec3        w_l = intr->geom.toLocal(Li_sample->w_l);
        const Attenuation f   = bxdf::f(bxdf, w_l, w_o) * abs(w_l.z);
        if (Li_sample && f.nonzero() &&
            !aggregate->intersectBool({intr->geom.p, Li_sample->w_l}, TOL,
                Li_sample->d - TOL)) { // unoccluded, add contribution
          const R1 pdf_l_from_l = light_sample->pmf * Li_sample->pdf;

          if (light_sample->light->delta) { // delta-light, no MIS
            L += beta * Li_sample->Li * f / pdf_l_from_l;
          } else {
            const R1 pdf_l_from_f = bxdf::pdfDir(bxdf, {w_o}, w_l);
            const R1 w_l          = powerHeuristic(1, pdf_l_from_l, 1, pdf_l_from_f);
            L += beta * w_l * Li_sample->Li * f / pdf_l_from_l;
          }
        }
      }
    }

    // bxdf u_i sampling
    const auto bxdf_sample = bxdf::sampleDir(bxdf, {w_o}, samplers.bxdf.R2());
    if (!bxdf_sample) { break; } // no new direction, return L

    // update throughput and MIS variables
    const Vec3 w_i = bxdf_sample->w;
    pdf_i_from_f   = bxdf_sample->pdf;
    prev_ls_ctx    = {intr->geom.p};
    if (delta_f) {
      beta *= bxdf_sample->f; // implicit cancellation of cosθ and delta functions
    } else {
      beta *= bxdf_sample->f * abs(w_i.z) / pdf_i_from_f;
    }

    const R1 beta_max = beta.supNorm();
    if (beta_max < 1 && segments > 2) { // russian roulette termination
      R1 rr_pdf = min(beta.supNorm(), 1.f);
      if (samplers.rr.R1() > rr_pdf) { break; }
      beta *= 1.0 / rr_pdf;
    }
    r = {intr->geom.p, intr->geom.toWorld(w_i)};
  }

  return L;
}

} // namespace eos
