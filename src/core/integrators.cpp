// *********************************************************************************************
/// @file integrators.cpp
/// @version 0.15
/// @date 2026-08-15
/// @author Kyle Webster
/// @brief Path integrator implementations
// ***************************************

#include "integrators.hpp"

namespace eos {

std::unique_ptr<PathIntegrator> PathIntegratorConfig::instantiate(ReqPtr<Scene> scene) const {
  switch (type) {
  case DIRECT_ILLUM:
    return std::make_unique<DIPathIntegrator>(scene);
  case SURF_SCATTERING:
    return std::make_unique<SurfaceScatteringPathIntegrator>(scene, max_segments);
  case VOL_SCATTERING:
    return std::make_unique<VolumeScatteringPathIntegrator>(scene, max_segments);
  case SURF_VOL_SCATTERING:
    return std::make_unique<SurfVolScatteringPathIntegrator>(scene, max_segments);
  }
}

// *********************************************************************************************
/// @section Direct illumination path integrator

Radiance DIPathIntegrator::Li(const Ray &ray, NumSampler &sampler) const {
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
    const auto Li_sample = light->sampleLi({intr->geom.p}, sampler.R2());
    if (!Li_sample) continue;

    const Vec3 w_l = intr->geom.toLocal(Li_sample->u_l);
    if (aggregate->intersectBool({intr->geom.p, Li_sample->u_l}, TOL, Li_sample->d - TOL)) {
      continue; // occluded
    }

    L += Li_sample->Li * bxdf::f(bxdf, w_l, w_o) * abs(w_l.z) / Li_sample->pdf;
  }

  return L;
}

// *********************************************************************************************
/// @section surface scattering path integrator

Radiance SurfaceScatteringPathIntegrator::Li(const Ray &ray, NumSampler &sampler) const {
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
          const R1 pdf_i_from_l =
            light_sampler.pmfLight(prev_ls_ctx, inf_light) * inf_light->pdfLi(prev_ls_ctx, r.u);
          const R1 w_f = powerHeuristic(1, pdf_i_from_f, 1, pdf_i_from_l);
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
    const Vec3 u_o = -r.u;
    const Vec3 w_o = intr->geom.toLocal(u_o); // tangent-space outgoing direction

    /// TODO: refactor direct lighting estimator to another function
    if (!delta_f) { // L_d estimator MIS contribution
      // light sampling
      const LightSampleCtx light_ctx    = {intr->geom.p};
      const auto           light_sample = light_sampler.sampleLight(light_ctx, sampler.R1());

      if (light_sample) { // L_d sampling
        const auto Li_sample = light_sample->light->sampleLi(light_ctx, sampler.R2());

        // make sure f is non-zero
        if (Li_sample) {
          const Vec3        w_l = intr->geom.toLocal(Li_sample->u_l);
          const Attenuation f   = bxdf::f(bxdf, w_l, w_o) * abs(w_l.z);
          if (f.nonzero() && !aggregate->intersectBool({intr->geom.p, Li_sample->u_l}, TOL,
                               Li_sample->d - TOL)) { // unoccluded, add contribution
            const R1 pdf_l_from_l = light_sample->pmf * Li_sample->pdf;

            if (light_sample->light->delta) { // delta-light, no MIS
              L += beta * Li_sample->Li * f / pdf_l_from_l;
            } else {
              const R1 pdf_l_from_f = bxdf::pdfDir(bxdf, w_l, w_o);
              const R1 weight_l     = powerHeuristic(1, pdf_l_from_l, 1, pdf_l_from_f);
              L += beta * weight_l * Li_sample->Li * f / pdf_l_from_l;
            }
          }
        }
      }
    }

    // bxdf u_i sampling
    const auto f_sample = bxdf::sampleDir(bxdf, w_o, sampler.R1(), sampler.R2());
    if (!f_sample) { break; } // no new direction, return L

    // update throughput and MIS variables
    const Vec3 w_i = f_sample->w;
    pdf_i_from_f   = f_sample->pdf;
    prev_ls_ctx    = {intr->geom.p};
    beta *= f_sample->weight;

    if (f_sample->transmission) { eta_scaling *= sqr(bxdf::invEta(bxdf)); }
    const R1 beta_max = beta.supNorm() * eta_scaling;
    if (beta_max < 1 && segments > 2) { // russian roulette termination
      R1 rr_pdf = min(beta_max, 1.f);
      if (sampler.R1() > rr_pdf) { break; }
      beta *= 1.0 / rr_pdf;
    }
    r = {intr->geom.p, intr->geom.toWorld(w_i)};
  }

  return L;
}

// *********************************************************************************************
/// @brief volume scattering path integrator

Radiance VolumeScatteringPathIntegrator::Li(const Ray &ray, NumSampler &sampler) const {
  // initialize path variables
  Radiance       L    = 0;
  Attenuation    beta = 1;
  Ray            r    = ray;
  u32            segs = 1;
  LightSampleCtx prev_l_ctx;

  while (true) {
    const auto intr = aggregate->intersect(r);

    if (!intr) { // ray misses scene
      for (const auto light : infinite_lights) { L += beta * light->Le(r); }
      break;
    }

    // get medium for current ray
    ReqPtr<Medium> medium = intr->geom.exiting ? intr->media.interior : intr->media.exterior;
    const R1       t_max  = intr->geom.t;

    // sample free-path distance
    const auto tr_sample =
      medium->sampleTransfer(r, t_max, sampler.R1(), sampler.R1(), sampler.R1());
    beta *= tr_sample.Tr / tr_sample.pdf.avg();

    if (tr_sample.type == TransferType::ABSORBED) {
      L += beta * tr_sample.sigma_a * tr_sample.L_e;
      break;
    } else if (tr_sample.type == TransferType::SCATTERED) {
      const Pnt3          p         = r(tr_sample.d);
      const Vec3          u_o       = -r.u;
      const PhaseFunction pf        = tr_sample.pf.val;
      const auto          pf_sample = pf::sampleDir(pf, u_o, sampler.R2());
      if (!pf_sample) { break; } // no valid scattering direction returned

      beta *= tr_sample.sigma_s;

      // sample direct lighting at scattering point
      const LightSampleCtx l_ctx(p);
      L += beta * sampleLd(l_ctx, u_o, pf, intr->medium(), sampler);

      // update MIS temps for next loop
      prev_l_ctx = l_ctx;

      beta *= pf_sample->weight;
      r = {p, pf_sample->w};

    } else if (tr_sample.type == TransferType::EXITED) {
      r = intr->continueRay(r);
    }

    if (intr->surf) { break; }         // volume scattering only
    if (segs++ == max_segs) { break; } // check for max segs before adding another

    // Russian roulette termination
    const R1 beta_max = beta.supNorm();
    if (!beta_max) { break; } // zero throughput
    if (beta_max < 1 && segs > 2) {
      if (sampler.R1() > beta_max) { break; }
      beta *= 1.0 / beta_max;
    }
  }

  return L;
}

Radiance VolumeScatteringPathIntegrator::sampleLd(const LightSampleCtx &ctx, const Vec3 &w_o,
  const PhaseFunction &pf, ReqPtr<Medium> medium, NumSampler &sampler) const {
  const auto light_sample = light_sampler.sampleLight(ctx, sampler.R1()); // choose a light
  const R2   U_Li         = sampler.R2();
  if (!light_sample) { return 0; }

  const auto Li_sample = light_sample->light->sampleLi(ctx, U_Li); // sample L_i
  if (!Li_sample) { return 0; }

  const Attenuation phi = pf::phi(pf, Li_sample->u_l, w_o); // check for zero phase function
  if (!phi.nonzero()) { return 0; }

  // get transmittance between point and light source
  Ray         ray = {ctx.p, Li_sample->u_l};
  R1          d   = Li_sample->d;
  Attenuation Tr  = 1;
  while (d > TOL) {
    const auto intr = aggregate->intersect(ray, TOL, d);
    if (intr && intr->surf) { return 0; } // surface occlusion
    if (!intr) { break; }                 // final segment reached

    // update transmittance and current probs
    Tr *= medium->transmittance(ray, intr->geom.t);
    ray = intr->continueRay(ray);
    d -= intr->geom.t + TOL;
    medium = intr->transmittedMedium();
  }
  // last segment contribution
  Tr *= medium->transmittance(ray, d);
  if (!Tr.nonzero()) { return 0; } // guard on zero transmittance

  const R1 l_pdf = light_sample->pmf * Li_sample->pdf;
  if (light_sample->light->delta) { // delta-light, no MIS
    return Tr * phi * Li_sample->Li / l_pdf;
  } else { // area-light, MIS
    const R1 phi_pdf  = pf::pdfDir(pf, Li_sample->u_l, w_o) * Tr.avg();
    const R1 weight_l = powerHeuristic(1, l_pdf, 1, phi_pdf);
    return weight_l * Tr * phi * Li_sample->Li / l_pdf;
  }
}

// *********************************************************************************************
/// @section surface and volume scattering path integrator

Radiance SurfVolScatteringPathIntegrator::Li(const Ray &ray, NumSampler &sampler) const {
  // path variables
  Ray            r         = ray;
  u32            segs      = 1;
  R1             eta_scale = 1;
  Radiance       L         = 0;
  Attenuation    T         = 1; // path attenuation
  R3             p_s       = 1; // per-channel path pdf from scattering sampling
  R3             p_l       = 1; // per-channel path pdf from light sampling
  LightSampleCtx prev_l_ctx;
  bool           delta_scatter = false;

  while (true) {
    const auto intr = aggregate->intersect(r);

    if (!intr) { // misses scene - assumes vacuum required to exit scene
      for (const auto light : infinite_lights) { // accumulate from infinite lights
        Radiance L_e = light->Le(r);
        if (segs == 1 || delta_scatter) { // only channel MIS
          L += T * L_e / p_s.avg();
        } else { // channel and light path sampling (LPS) MIS
          const R1 pdf_l =
            light_sampler.pmfLight(prev_l_ctx, light) * light->pdfLi(prev_l_ctx, r.u);
          L += T * L_e / (p_s + p_l * pdf_l).avg();
        }
      }
      break;
    }

    // sample medium ray is passing through
    const Vec3     u_o         = -r.u;
    bool           vol_scatter = false;
    ReqPtr<Medium> medium      = intr->medium();
    const auto     tr_sample =
      medium->sampleTransfer(r, intr->geom.t, sampler.R1(), sampler.R1(), sampler.R1());
    if (tr_sample.type == TransferType::ABSORBED) { // absorbed
      L += T * tr_sample.Tr * tr_sample.sigma_a * tr_sample.L_e / (p_s * tr_sample.pdf).avg();
      break;
    } else if (tr_sample.type == TransferType::SCATTERED) { // scattered
      // check max segments
      if (segs++ == max_segs) { break; }

      // update throughput for scattering event
      T *= tr_sample.Tr * tr_sample.sigma_s;
      p_s *= tr_sample.pdf;
      p_l = p_s;

      // direct lighting sampling
      const Pnt3           p = r(tr_sample.d);
      const LightSampleCtx l_ctx(p);
      const PhaseFunction  pf = tr_sample.pf.val;
      L += sampleLd(l_ctx, u_o, pf, medium, nullptr, sampler, T, p_s);
      prev_l_ctx = l_ctx;

      const auto pf_sample = pf::sampleDir(pf, u_o, sampler.R2());
      if (!pf_sample) { break; }
      vol_scatter   = true;
      delta_scatter = false;

      // update throughput for phase-function scattering
      T *= pf_sample->phi;
      p_s *= pf_sample->pdf;
      r = {p, pf_sample->w};

      // rr termination
      const R1 beta_max = (T / p_s.avg()).supNorm() * eta_scale;
      if (beta_max < 1 && segs > 2) {
        if (sampler.R1() > beta_max) { break; }
        p_s *= beta_max;
      }

    } else { // exited
      T *= tr_sample.Tr;
      p_s *= tr_sample.pdf;
    }

    // surface scattering
    if (vol_scatter) { continue; } // skip if volume scattering or no surface
    if (!intr->surf) {             // skip if no surface
      r = intr->continueRay(r);
      continue;
    }

    const Radiance L_e = intr->surf->Le;
    if (L_e.nonzero() && intr->surf->emission) { // emission from area-lights
      if (segs == 1 || delta_scatter) {          // no light sample at previous bounce
        L += T * L_e / p_s.avg();
      } else { // MIS with LPS technique
        const R1 pdf_l = light_sampler.pmfLight(prev_l_ctx, intr->surf->emission) *
                         intr->surf->emission->pdfLi(prev_l_ctx, r.u);
        L += T * L_e / (p_s + p_l * pdf_l).avg();
      }
    }

    if (segs++ == max_segs) { break; } // check for max path segments
    const auto bxdf = intr->surf->bxdf;
    delta_scatter   = bxdf::isDelta(bxdf);
    const Vec3 w_o  = intr->geom.toLocal(u_o);

    const LightSampleCtx l_ctx(intr->geom);
    if (!delta_scatter) { // direct lighting at non-delta surface scattering
      L += sampleLd(
        l_ctx, w_o, bxdf, intr->medium(), intr->transmittedMedium().ptr, sampler, T, p_s);
      prev_l_ctx = l_ctx;
    }

    // bxdf sampling
    const auto f_sample = bxdf::sampleDir(bxdf, w_o, sampler.R1(), sampler.R2());
    if (!f_sample) { break; }

    // update state variables
    T *= f_sample->f * abs(f_sample->w.z);
    p_s *= f_sample->pdf;
    p_l = p_s;
    r   = {intr->geom.p, intr->geom.toWorld(f_sample->w)};

    // rr termination
    if (f_sample->transmission) { eta_scale *= sqr(bxdf::invEta(bxdf)); }
    const R1 beta_max = (T / p_s.avg()).supNorm() * eta_scale;
    if (beta_max < 1 && segs > 2) {
      if (sampler.R1() > beta_max) { break; }
      p_s *= beta_max;
    }
  }
  return L;
}

Radiance SurfVolScatteringPathIntegrator::sampleLd(const LightSampleCtx &ctx, const Vec3 &w_o,
  const ScatteringFunction &sf, ReqPtr<Medium> medium, OptPtr<Medium> transmission_medium,
  NumSampler &sampler, const Attenuation &T, const R3 &p_p) const {
  // select a light
  const auto light_sample = light_sampler.sampleLight(ctx, sampler.R1());
  const R2   U_Li         = sampler.R2();
  if (!light_sample) { return 0; }

  // sample light L_i
  const auto Li_sample = light_sample->light->sampleLi(ctx, U_Li);
  if (!Li_sample) { return 0; }
  const Vec3 &w_l = ctx.toLocal(Li_sample->u_l);

  // check for zero scatter function
  Attenuation f_hat;
  R3          p_scatter;
  if (sf.type == SFType::BXDF) { // attenuation from surface scattering
    f_hat     = bxdf::f(sf.bxdf, w_l, w_o) * abs(w_l.z);
    p_scatter = bxdf::pdfDir(sf.bxdf, w_l, w_o);
  } else { // attenuation from volume scattering
    f_hat     = pf::phi(sf.pf, w_l, w_o);
    p_scatter = pf::pdfDir(sf.pf, w_l, w_o);
  }
  if (!f_hat.nonzero()) { return 0; }

  // get transmittance between point and light source
  Attenuation Tr  = 1;
  R3          p_s = 1;
  Ray         r   = {ctx.p, Li_sample->u_l};
  R1          d   = Li_sample->d;
  if (transmission_medium && w_o.z * w_l.z < 0) { // determine medium ray starts in
    medium = transmission_medium;
  }
  while (d > TOL) {
    const auto intr = aggregate->intersect(r, R1_EPS, d);
    if (intr && intr->surf) { return 0; } // occluded
    if (!intr) { break; }                 // final segment

    // update transmittance variables
    const Attenuation Tr_seg = medium->transmittance(r, intr->geom.t);
    Tr *= Tr_seg;
    p_s *= Tr_seg;
    r = intr->continueRay(r);
    d -= intr->geom.t + TOL;
    medium = intr->transmittedMedium();
  }
  // final segment update
  const Attenuation Tr_seg = medium->transmittance(r, d);
  Tr *= Tr_seg;
  // maybe refactor below to medium->pdfTransmittance(...) function
  p_s *= medium->sampleProperties(r.o)->sigma_t() * Tr_seg;
  if (!Tr.nonzero()) { return 0; }

  // L_d estimate
  Tr *= T;
  p_s *= p_p * p_scatter;
  const R3 p_l = p_p * light_sample->pmf * Li_sample->pdf;
  if (light_sample->light->delta) { // delta-light, cannot be sampled by scattering functions
    return Tr * f_hat * Li_sample->Li / p_l.avg();
  } else { // area-light, MIS
    return Tr * f_hat * Li_sample->Li / (p_s + p_l).avg();
  }
}

} // namespace eos
