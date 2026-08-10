// *********************************************************************************************
/// @file integrators.cpp
/// @version 0.12
/// @date 2026-08-10
/// @author Kyle Webster
/// @brief PathIntegrator implementations
// **********************************

#include "integrators.hpp"

namespace eos {

std::unique_ptr<PathIntegrator> PathIntegratorConfig::instantiate(ReqPtr<Scene> scene) const {
  switch (type) {
  case DIRECT_ILLUM:
    return std::make_unique<DIPathIntegrator>(scene);
  case SURF_RADIANCE:
    return std::make_unique<SurfaceRadiancePathIntegrator>(scene, max_segments);
  case VOL_RADIANCE:
    return std::make_unique<VolumeRadiancePathIntegrator>(scene, max_segments);
  case SURF_VOL_RADIANCE:
    throw; // not implemented
  }
}

// *********************************************************************************************
/// @section Direct Illumination integrator

Radiance DIPathIntegrator::Li(const Ray &ray, PathIntegratorSamplers &samplers) const {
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

    const R1      ior_i = intr->media.exterior->ior;
    const R1      ior_t = intr->media.interior->ior;
    const BxDFCtx f_ctx = {.w = w_o, .ior_i = ior_i, .ior_t = ior_t};
    L += Li_sample->Li * bxdf::f(bxdf, f_ctx, w_l) * abs(w_l.z) / Li_sample->pdf;
  }

  return L;
}

// *********************************************************************************************
/// @section surface scattering radiance integrator

Radiance SurfaceRadiancePathIntegrator::Li(
    const Ray &ray, PathIntegratorSamplers &samplers) const {
  Radiance    L           = 0;
  Attenuation beta        = 1;
  R1          eta_scaling = 1;
  u32         segments    = 1;
  Ray         r           = ray;
  bool        delta_f     = false;

  // MIS variables
  R1             pdf_i_from_f;
  LightSampleCtx prev_ls_ctx;

  while (true) {
    const auto intr = aggregate->intersect(r);

    if (!intr) { // misses scene, apply infinite lights
      for (auto inf_light : infinite_lights) {
        const Radiance L_e = inf_light->Le(r);
        if (segments == 1 || delta_f) { // no f estimate to do MIS for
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

    // get medium ray is traveling through for transmittance from last hit
    ReqPtr<Medium> medium_i = intr->geom.exiting ? intr->media.interior : intr->media.exterior;
    const Attenuation Tr    = medium_i->transmittance(r, intr->geom.t);
    if (!Tr.nonzero()) { break; } // zero transmittance
    beta *= Tr;

    if (!intr->surf) { // skip primitives with no surface
      r = {intr->geom.p, r.u};
      continue;
    }

    const Radiance L_e = intr->surf->Le;
    if (L_e.nonzero() && intr->surf->emission) { // hits surface, add emission

      if (segments == 1 || delta_f) { // no MIS from previous bounce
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

    // bxdf sampling context
    const Vec3     u_o      = -r.u;
    const Vec3     w_o      = intr->geom.toLocal(u_o); // tangent-space outgoing direction
    ReqPtr<Medium> medium_t = intr->geom.exiting ? intr->media.exterior : intr->media.interior;
    const R1       ior_i    = medium_i->ior;
    const R1       ior_t    = medium_t->ior;
    const BxDFCtx  f_ctx    = {.w = w_o, .ior_i = ior_i, .ior_t = ior_t};

    /// TODO: refactor direct lighting estimator to another function
    if (!delta_f) { // L_d estimator MIS contribution
      // light sampling
      const LightSampleCtx light_ctx = {intr->geom.p};
      const auto light_sample = light_sampler.sampleLight(light_ctx, samplers.light.R1());

      if (light_sample) { // L_d sampling
        const auto Li_sample =
            light_sample->light->sampleLi(light_ctx, samplers.area_light.R2());

        // make sure f is non-zero
        if (Li_sample) {
          const Vec3        w_l = intr->geom.toLocal(Li_sample->w_l);
          const Attenuation f   = bxdf::f(bxdf, f_ctx, w_l) * abs(w_l.z);
          if (f.nonzero() && !aggregate->intersectBool({intr->geom.p, Li_sample->w_l}, TOL,
                                 Li_sample->d - TOL)) { // unoccluded, add contribution
            const R1 pdf_l_from_l = light_sample->pmf * Li_sample->pdf;

            if (light_sample->light->delta) { // delta-light, no MIS
              L += beta * Li_sample->Li * f / pdf_l_from_l;
            } else {
              const R1 pdf_l_from_f = bxdf::pdfDir(bxdf, f_ctx, w_l);
              const R1 w_l          = powerHeuristic(1, pdf_l_from_l, 1, pdf_l_from_f);
              L += beta * w_l * Li_sample->Li * f / pdf_l_from_l;
            }
          }
        }
      }
    }

    // bxdf u_i sampling
    const auto f_sample =
        bxdf::sampleDir(bxdf, f_ctx, samplers.lobe.R1(), samplers.scatter.R2());
    if (!f_sample) { break; } // no new direction, return L

    // update throughput and MIS variables
    const Vec3 w_i = f_sample->w;
    pdf_i_from_f   = f_sample->pdf;
    prev_ls_ctx    = {intr->geom.p};
    beta *= f_sample->weight;

    if (f_sample->transmission) { eta_scaling *= sqr(ior_t / ior_i); }
    const R1 beta_max = beta.supNorm() * eta_scaling;
    if (beta_max < 1 && segments > 2) { // russian roulette termination
      R1 rr_pdf = min(beta_max, 1.f);
      if (samplers.rr.R1() > rr_pdf) { break; }
      beta *= 1.0 / rr_pdf;
    }
    r = {intr->geom.p, intr->geom.toWorld(w_i)};
  }

  return L;
}

// *********************************************************************************************
/// @brief volume scattering radiance integrator

Radiance VolumeRadiancePathIntegrator::Li(
    const Ray &ray, PathIntegratorSamplers &samplers) const {
  Radiance    L        = 0;
  Attenuation beta     = 1;
  u32         segments = 1;
  Ray         r        = ray;

  while (true) {
    const auto intr = aggregate->intersect(r);

    if (!intr) { // misses scene, apply infinite lights
      for (auto inf_light : infinite_lights) { L += beta * inf_light->Le(r); }
      break;
    }

    // get medium sampling context for current ray
    const R1       t_max  = intr->geom.t;
    ReqPtr<Medium> medium = intr->geom.exiting ? intr->media.interior : intr->media.exterior;

    // sample radiative transfer of the medium
    const R3   U_tr      = samplers.transfer.R3();
    const auto tr_sample = medium->sampleTransfer(r, t_max, U_tr[0], U_tr[1], U_tr[2]);
    beta *= tr_sample.Tr / tr_sample.csd; // throughput update

    if (tr_sample.type == ABSORBED) { // apply emission, end path
      L += beta * tr_sample.sigma_a * tr_sample.L_e;
      break;

    } else if (tr_sample.type == SCATTERED) { // sample pf, continue path
      const PhaseFunction pf        = tr_sample.pf.val;
      const PFSampleCtx   pf_ctx    = {.w = r.u};
      const auto          pf_sample = pf::sampleDir(pf, pf_ctx, samplers.scatter.R2());
      if (!pf_sample) { break; } // no valid scattering direction returned

      // update throughput and ray
      beta *= tr_sample.sigma_s * pf_sample->weight;
      r = {r(tr_sample.d), pf_sample->w};

    } else if (tr_sample.type == EXITED) { // continue path
      r = {r(t_max), r.u};
    }

    /// TODO: surface scattering
    if (intr->surf) { break; }             // volume scattering only
    if (segments++ == max_segs) { break; } // check for max segs before adding another

    // Russian roulette termination
    const R1 beta_max = beta.supNorm();
    if (!beta_max) { break; } // zero throughput
    if (beta_max < 1 && segments > 2) {
      R1 rr_pdf = min(beta_max, 1.f);
      if (samplers.rr.R1() > rr_pdf) { break; }
      beta *= 1.0 / rr_pdf;
    }
  }
  return L;
}

} // namespace eos
