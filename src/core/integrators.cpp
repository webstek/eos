// *********************************************************************************************
/// @file integrators.cpp
/// @version 0.33
/// @date 2026-11-28
/// @author Kyle Webster
/// @brief Path integrator implementations
// ***************************************

#include "integrators.hpp"

namespace eos {

std::unique_ptr<PathIntegrator> PathIntegratorConfig::instantiate(ReqPtr<Scene> scene) const {
  switch (type) {
  case DIRECT:
    return std::make_unique<DIPathIntegrator>(scene);
  case SPT:
    return std::make_unique<SurfaceScatteringPathIntegrator>(scene, max_segments);
  case VPT:
    return std::make_unique<VolumeScatteringPathIntegrator>(scene, max_segments);
  case SVPT:
    return std::make_unique<SurfVolScatteringPathIntegrator>(scene, max_segments);
  case SBPT:
    return std::make_unique<SurfBPTIntegrator>(scene, max_segments, max_segments);
  case BPT:
    return std::make_unique<BPTIntegrator>(scene, max_segments);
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
    ReqPtr<Medium> medium_i = intr->medium().medium;
    if (!medium_i->scatters) {
      const Attenuation Tr = medium_i->transmittance(r, intr->geom.t);
      if (!Tr.nonzero()) { break; } // zero transmittance
      beta *= Tr;
    }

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

            if (light_sample->light->isDelta()) { // no scattering-sampled competitor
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
    ReqPtr<Medium> medium = intr->medium().medium;
    const R1       t_max  = intr->geom.t;

    // sample free-path distance
    const auto tr_sample = medium->sampleTransfer(r, t_max,
      samplePMF<3>({1.f / 3, 1.f / 3, 1.f / 3}, sampler.R1()), sampler.R1(), sampler.R1());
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
      L += beta * sampleLd(l_ctx, u_o, pf, intr->medium().medium, sampler);

      // update MIS temps for next loop
      prev_l_ctx = l_ctx;

      beta *= pf_sample->weight;
      r = {p, pf_sample->u};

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
    medium = intr->transmittedMedium().medium;
  }
  // last segment contribution
  Tr *= medium->transmittance(ray, d);
  if (!Tr.nonzero()) { return 0; } // guard on zero transmittance

  const R1 l_pdf = light_sample->pmf * Li_sample->pdf;
  if (light_sample->light->isDelta()) { // no scattering-sampled competitor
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
  u8 channel = samplePMF<3>({1.f / 3, 1.f / 3, 1.f / 3}, sampler.R1());
  return Li(ray, channel, sampler);
}

Radiance SurfVolScatteringPathIntegrator::Li(const Ray &ray, u8 i, NumSampler &sampler) const {
  // path variables
  Ray            r         = ray;
  u32            segs      = 1;
  R1             eta_scale = 1;
  Radiance       L         = 0;
  Attenuation    beta      = 1; // path attenuation over selected-channel sampling density
  R3             r_s       = 1; // scattering-path density ratios
  R3             r_l       = 1; // light-path density ratios
  LightSampleCtx prev_l_ctx;
  bool           delta_scatter = false;

  while (true) {
    const auto intr = aggregate->intersect(r);

    if (!intr) { // misses scene - assumes vacuum required to exit scene
      for (const auto light : infinite_lights) { // accumulate from infinite lights
        if (segs == 1 || delta_scatter) {        // only channel MIS
          const Radiance L_e = beta * light->Le(r) / r_s.avg();
          debugMagnitudeCheck(L_e, FIREFLY_THRESH, FF_FMT, "inf_noMIS", segs, L_e.supNorm(),
            beta.supNorm(), r_s.avg(), r_l.avg());
          L += L_e;
        } else { // channel and light path sampling (LPS) MIS
          const R1 pdf_l =
            light_sampler.pmfLight(prev_l_ctx, light) * light->pdfLi(prev_l_ctx, r.u);
          const Radiance L_e = beta * light->Le(r) / (r_s + r_l * pdf_l).avg();
          debugMagnitudeCheck(L_e, FIREFLY_THRESH, FF_FMT, "inf_MIS", segs, L_e.supNorm(),
            beta.supNorm(), r_s.avg(), r_l.avg());
          L += L_e;
        }
      }
      break;
    }

    const Vec3 u_o         = -r.u;
    const auto medium      = intr->medium();
    bool       terminated  = false;
    bool       vol_scatter = false;
    R1         t           = 0;
    NumSampler maj_sampler(hash(std::bit_cast<u32>(sampler.R1())));
    maj_sampler.setSampleIdx(0);

    while (true) {
      const MajorantSampleCtx maj_ctx   = {r, t, intr->geom.t};
      const auto              maj       = medium.sampleMajorant(maj_ctx, i, maj_sampler.R1());
      const R1                pdf_maj_i = maj.pdf[i];
      if (!maj.intr) {
        beta *= maj.T_maj / pdf_maj_i;
        r_s *= maj.pdf / pdf_maj_i;
        r_l *= maj.pdf / pdf_maj_i;
        if (maj.exited) { break; }
        t = maj.t;
        continue;
      }

      const Attenuation sigma_n = maj.sigma_maj - maj.intr->sigma_t();
      const R1          p_abs   = maj.intr->sigma_a[i] / maj.sigma_maj[i];
      const R1          p_scat  = maj.intr->sigma_s[i] / maj.sigma_maj[i];
      const R1          U_lobe  = maj_sampler.R1();
      if (U_lobe < p_abs) {
        const R3 pdf_abs   = (maj.T_maj * maj.intr->sigma_a).val.rgb;
        const R1 pdf_abs_i = pdf_abs[i];
        beta *= maj.T_maj * maj.intr->sigma_a / pdf_abs_i;
        r_s *= pdf_abs / pdf_abs_i;
        const Radiance L_e = beta * maj.intr->L_e / r_s.avg();
        debugMagnitudeCheck(L_e, FIREFLY_THRESH, FF_FMT, "absorbed", segs, L_e.supNorm(),
          beta.supNorm(), r_s.avg(), r_l.avg());
        L += L_e;
        terminated = true;
        break;
      } else if (U_lobe < p_abs + p_scat) {
        if (segs++ == max_segs) {
          terminated = true;
          break;
        }

        const R3 pdf_scat   = (maj.T_maj * maj.intr->sigma_s).val.rgb;
        const R1 pdf_scat_i = pdf_scat[i];
        beta *= maj.T_maj * maj.intr->sigma_s / pdf_scat_i;
        r_s *= pdf_scat / pdf_scat_i;
        r_l = r_s;

        const Pnt3           p = r(maj.t);
        const LightSampleCtx l_ctx(p);
        const PhaseFunction  pf = maj.intr->pf.val;
        const Radiance L_d = sampleLd(l_ctx, u_o, pf, medium, nullptr, sampler, beta, r_s, i);
        debugMagnitudeCheck(L_d, FIREFLY_THRESH, FF_FMT, "vol_Ld", segs, L_d.supNorm(),
          beta.supNorm(), r_s.avg(), r_l.avg());
        L += L_d;
        prev_l_ctx = l_ctx;

        const auto pf_sample = pf::sampleDir(pf, u_o, sampler.R2());
        if (!pf_sample) {
          terminated = true;
          break;
        }
        beta *= pf_sample->weight;
        r_l /= pf_sample->pdf;
        r             = {p, pf_sample->u};
        delta_scatter = false;

        const R1 beta_max = (beta / r_s.avg()).supNorm() * eta_scale;
        if (beta_max < 1 && segs > 2) {
          if (sampler.R1() > beta_max) {
            terminated = true;
            break;
          }
          beta *= 1 / beta_max;
        }
        vol_scatter = true;
        break;
      } else {
        const R3 pdf_null   = (maj.T_maj * sigma_n).val.rgb;
        const R1 pdf_null_i = pdf_null[i];
        beta *= maj.T_maj * sigma_n / pdf_null_i;
        r_s *= pdf_null / pdf_null_i;
        // The light technique samples majorant events without null-event acceptance.
        r_l *= maj.pdf / pdf_null_i;
        t = maj.t;
      }
    }

    if (terminated) { break; }
    if (vol_scatter) { continue; }
    if (!intr->surf) { // skip if no surface
      r = intr->continueRay(r);
      continue;
    }

    const Radiance Le = intr->surf->Le;
    if (Le.nonzero() && intr->surf->emission) { // emission from area-lights
      if (segs == 1 || delta_scatter) {         // no light sample at previous bounce
        const Radiance L_e = beta * Le / r_s.avg();
        debugMagnitudeCheck(L_e, FIREFLY_THRESH, FF_FMT, "surf_emit_noMIS", segs, L_e.supNorm(),
          beta.supNorm(), r_s.avg(), r_l.avg());
        L += L_e;
      } else { // MIS with LPS technique
        const R1       pdf_l = light_sampler.pmfLight(prev_l_ctx, intr->surf->emission) *
                               intr->surf->emission->pdfLi(prev_l_ctx, r.u);
        const Radiance L_e   = beta * Le / (r_s + r_l * pdf_l).avg();
        debugMagnitudeCheck(L_e, FIREFLY_THRESH, FF_FMT, "surf_emit_MIS", segs, L_e.supNorm(),
          beta.supNorm(), r_s.avg(), r_l.avg());
        L += L_e;
      }
    }

    if (segs++ == max_segs) { break; } // check for max path segments
    const auto bxdf = intr->surf->bxdf;
    delta_scatter   = bxdf::isDelta(bxdf);
    const Vec3 w_o  = intr->geom.toLocal(u_o);

    const LightSampleCtx l_ctx(intr->geom);
    if (!delta_scatter) { // direct lighting at non-delta surface scattering
      const auto     transmission_medium = intr->transmittedMedium();
      const Radiance L_d =
        sampleLd(l_ctx, w_o, bxdf, medium, &transmission_medium, sampler, beta, r_s, i);
      debugMagnitudeCheck(L_d, FIREFLY_THRESH, FF_FMT, "surf_Ld", segs, L_d.supNorm(),
        beta.supNorm(), r_s.avg(), r_l.avg());
      L += L_d;
      prev_l_ctx = l_ctx;
    }

    // bxdf sampling
    const auto f_sample = bxdf::sampleDir(bxdf, w_o, sampler.R1(), sampler.R2());
    if (!f_sample) { break; }

    // update state variables
    r_l = r_s;
    beta *= f_sample->weight;
    // r_s *= f_sample->pdf / f_sample->pdf;
    r_l /= f_sample->pdf;
    r = {intr->geom.p, intr->geom.toWorld(f_sample->w)};

    // rr termination
    if (f_sample->transmission) { eta_scale *= sqr(bxdf::invEta(bxdf)); }
    const R1 beta_max = (beta / r_s.avg()).supNorm() * eta_scale;
    if (beta_max < 1 && segs > 2) {
      if (sampler.R1() > beta_max) { break; }
      beta *= 1 / beta_max;
    }
  }
  return L;
}

Radiance SurfVolScatteringPathIntegrator::sampleLd(const LightSampleCtx &ctx, const Vec3 &w_o,
  const ScatteringFunction &sf, MediumInstance medium,
  OptPtr<MediumInstance> transmission_medium, NumSampler &sampler, const Attenuation &beta_p,
  const R3 &r_p, u8 i) const {
  // select a light
  const auto light_sample = light_sampler.sampleLight(ctx, sampler.R1());
  const R2   U_Li         = sampler.R2();
  if (!light_sample) { return 0; }

  // sample light L_i
  const auto Li_sample = light_sample->light->sampleLi(ctx, U_Li);
  if (!Li_sample) { return 0; }
  const Vec3 w_l = ctx.toLocal(Li_sample->u_l);

  // check for zero scatter function
  Attenuation f_hat;
  R1          p_scatter;
  if (sf.type == SFType::BXDF) { // attenuation from surface scattering
    f_hat     = bxdf::f(sf.bxdf, w_l, w_o) * abs(w_l.z);
    p_scatter = bxdf::pdfDir(sf.bxdf, w_l, w_o);
  } else { // attenuation from volume scattering
    f_hat     = pf::phi(sf.pf, w_l, w_o);
    p_scatter = pf::pdfDir(sf.pf, w_l, w_o);
  }
  if (!f_hat.nonzero()) { return 0; }

  // get transmittance between point and light source
  Attenuation beta = 1;
  R3          r_s  = 1;
  R3          r_l  = 1;
  Ray         r    = {ctx.p, Li_sample->u_l};
  R1 d = (light_sample->light->infinite ? aggregate->bounds().diameter() : Li_sample->d) - TOL;
  if (transmission_medium && w_o.z * w_l.z < 0) { // determine medium ray starts in
    medium = *transmission_medium;
  }
  NumSampler maj_sampler(hash(std::bit_cast<u32>(sampler.R1())));
  maj_sampler.setSampleIdx(0);
  while (d > TOL) {
    const auto intr = aggregate->intersect(r, TOL, d);
    if (intr && intr->surf) { return 0; } // occluded
    const R1 t_max = intr ? intr->geom.t : d;
    R1       t     = 0;
    while (true) {
      const MajorantSampleCtx maj_ctx   = {r, t, t_max};
      const auto              maj       = medium.sampleMajorant(maj_ctx, i, maj_sampler.R1());
      const R1                pdf_maj_i = maj.pdf[i];
      if (maj.intr) {
        const Attenuation sigma_n  = maj.sigma_maj - maj.intr->sigma_t();
        const R3          pdf_null = (maj.T_maj * sigma_n).val.rgb;
        beta *= maj.T_maj * sigma_n / pdf_maj_i;
        r_s *= pdf_null / pdf_maj_i;
        r_l *= maj.pdf / pdf_maj_i;
      } else {
        beta *= maj.T_maj / pdf_maj_i;
        r_s *= maj.pdf / pdf_maj_i;
        r_l *= maj.pdf / pdf_maj_i;
      }
      if (!beta.nonzero()) { return 0; }
      if (maj.exited) { break; }
      t = maj.t;
    }
    if (!intr) { break; }
    r = intr->continueRay(r);
    d -= intr->geom.t + TOL;
    medium = intr->transmittedMedium();
  }

  beta *= beta_p;
  r_s *= r_p * p_scatter;
  r_l *= r_p * light_sample->pmf * Li_sample->pdf;
  // L_d estimate
  const Radiance L_d = light_sample->light->isDelta() // delta lights cannot be scatter-sampled
                         ? Radiance(beta * f_hat * Li_sample->Li / r_l.avg())
                         : Radiance(beta * f_hat * Li_sample->Li / (r_s + r_l).avg());
  debugMagnitudeCheck(L_d, FIREFLY_THRESH,
    "[firefly] %-16s |L_d|=%.4g |beta_p|=%.4g |beta|=%.4g |f_hat|=%.4g |L_i|=%.4g r_s=%.4g "
    "r_l=%.4g d=%.4g delta=%d\n",
    "sampleLd", L_d.supNorm(), beta_p.supNorm(), beta.supNorm(), f_hat.supNorm(),
    Li_sample->Li.supNorm(), r_s.avg(), r_l.avg(), Li_sample->d,
    light_sample->light->isDelta());
  return L_d;
}

// *********************************************************************************************
/// @section bidirectional surface integrator

bool SurfBPTIntegrator::sampleCameraSubpath(
  PathVertices &cam_subpath, const CameraRaySample &cam_sample, NumSampler &sampler) const {
  // add camera vertex, z_0
  cam_subpath.emplace_back(cam_sample.ray.o, cam_sample.basis, cam_sample.W_e0, cam_sample.W_e1,
    cam_sample.dPdA, cam_sample.dPdProjSig, camera.ptr);

  // random walk the rest of the subpath, z_1...z_{n_c-1}
  return randomWalk(cam_subpath, cam_sample.ray, sampler, TransportType::RADIANCE);
}

bool SurfBPTIntegrator::sampleLightSubpath(PathVertices &light_subpath, ReqPtr<Light> light,
  const LightLeSample &Le_sample, NumSampler &sampler) const {
  // add light vertex, y_0
  light_subpath.emplace_back(Le_sample.ray.o, Le_sample.basis, Le_sample.L_e0,
    Le_sample.dPdProjSig, Le_sample.dPdA, light.ptr);

  // random walk the rest of the subpath, y_1...y_{n_L-1}
  return randomWalk(light_subpath, Le_sample.ray, sampler, TransportType::IMPORTANCE);
}

bool SurfBPTIntegrator::randomWalk(PathVertices &verts, const Ray &ray, NumSampler &sampler,
  TransportType transport_type) const {
  // iteration variables
  Ray r = ray;

  // sample subpath length
  u32 n;
  if (transport_type == TransportType::RADIANCE) {
    n = max_cam_segs;
  } else { // TransportType::IMPORTANCE
    n = max_light_segs;
  }

  for (u32 k = 0; k < n; k++) { // compute next vertex
    const auto intr = aggregate->intersect(r);
    if (!intr) { // misses scene, terminate subpath
      return false;
    }

    // hits surface or volume bounds
    if (!intr->surf) {
      r = {intr->geom.p, r.u};
      continue;
    }

    // hits surface, get scatter function, sample new direction, add vertex
    const auto bxdf  = intr->surf->bxdf;
    bool       delta = bxdf::isDelta(bxdf);

    if (k == n - 1) { // if at max length, add an endpoint
      verts.emplace_back(intr->geom.p, intr->geom.basis(), 1, 1, 1, bxdf, delta);
      return true;
    }

    const Vec3 w_prev = intr->geom.toLocal(-r.u);
    const auto f_sample =
      bxdf::sampleDir(bxdf, w_prev, sampler.R1(), sampler.R2(), transport_type);
    if (!f_sample) { // no new direction, end of subpath
      verts.emplace_back(intr->geom.p, intr->geom.basis(), 1, 1, 1, bxdf, delta);
      return true;
    }

    // RR termination
    const R1 p_continue = min(f_sample->f.supNorm(), 1.f);
    if (sampler.R1() > p_continue) {
      verts.emplace_back(
        intr->geom.p, intr->geom.basis(), 1 / (1 - p_continue), 1, 1, bxdf, delta);
      return true;
    }
    const Attenuation f = f_sample->f / p_continue;

    const Vec3 w_next = f_sample->w;

    const R1 dPdProjSig_next = f_sample->pdf / abs(w_next.z);
    /// TODO: correct transmission factor for importance tracing
    const R1 dPdProjSig_prev = (delta ? 1 : bxdf::pdfDir(bxdf, w_prev, w_next)) / abs(w_prev.z);

    R1 dPdProjSig_i, dPdProjSig_o;
    if (transport_type == TransportType::RADIANCE) {
      dPdProjSig_o = dPdProjSig_prev;
      dPdProjSig_i = dPdProjSig_next;
    } else { // TransportType::IMPORTANCE
      dPdProjSig_o = dPdProjSig_next;
      dPdProjSig_i = dPdProjSig_prev;
    }

    verts.emplace_back(
      intr->geom.p, intr->geom.basis(), f, dPdProjSig_o, dPdProjSig_i, bxdf, delta);

    // update ray for next segment
    r = {intr->geom.p, intr->geom.toWorld(f_sample->w)};
  }
  return true;
}

Radiance SurfBPTIntegrator::sampleLd(LightSampleCtx &prev_l_ctx, const InstanceInteraction intr,
  const Vec3 &u, R1 U_light, const R2 &U_Li) const {
  // get light sample ctx
  const LightSampleCtx light_ctx = {intr.geom.p};
  prev_l_ctx                     = light_ctx;
  const auto light_sample        = light_sampler.sampleLight(light_ctx, U_light);
  if (!light_sample) { return 0; } // no light chosen, no DL

  const auto Li_sample = light_sample->light->sampleLi(light_ctx, U_Li);
  if (!Li_sample) { return 0; } // no point on light chosen

  const Vec3        w_l   = intr.geom.toLocal(Li_sample->u_l);
  const Vec3        w_o   = intr.geom.toLocal(u);
  const Attenuation f     = bxdf::f(intr.surf->bxdf, w_l, w_o) * abs(w_l.z);
  const Ray         s_ray = {intr.geom.p, Li_sample->u_l};
  if (!f.nonzero() || aggregate->intersectBool(s_ray, TOL, Li_sample->d - TOL)) {
    return 0; // no light reflected towards camera
  }
  const R1 f_pdf_l = bxdf::pdfDir(intr.surf->bxdf, w_l, w_o);
  const R1 l_pdf_l = light_sample->pmf * Li_sample->pdf;
  return Li_sample->Li * f / (light_sample->light->isDelta() ? l_pdf_l : f_pdf_l + l_pdf_l);
}

Radiance SurfBPTIntegrator::contributeNoDoubleDiffuseScatterNorCDSLPaths(
  const CameraRaySample &c_sample, NumSampler &sampler) const {
  Ray            r                = c_sample.ray;
  Radiance       L                = 0;
  Attenuation    beta             = 1;
  bool           prev_delta       = true;
  bool           first_delta      = true;
  u32            diffuse_scatters = 0;
  R1             f_pdf_i          = 1;
  LightSampleCtx prev_l_ctx;

  for (u32 i = 0; i < max_cam_segs + max_light_segs; i++) { // CL, CDL, CS+DL, CS+DS+L
    auto intr = aggregate->intersect(r, TOL);
    if (!intr) { break; }
    if (!intr->surf) { break; }
    const BxDF bxdf = intr->surf->bxdf;

    const bool non_CDSL = i < 2 || first_delta || diffuse_scatters > 1;
    if (intr->surf->Le.nonzero() && non_CDSL) { // light vertex in non-CDSL path
      R1 w_f = 1;
      if (!prev_delta) {
        const R1 l_pdf_i = light_sampler.pmfLight(prev_l_ctx, intr->surf->emission) *
                           intr->surf->emission->pdfLi(prev_l_ctx, r.u);
        w_f              = f_pdf_i / (f_pdf_i + l_pdf_i);
      }
      L += w_f * beta * intr->surf->Le;
    }

    bool diffuse = !bxdf::isDelta(bxdf);
    if (i == 0) { first_delta = !diffuse; }
    diffuse_scatters += diffuse ? 1 : 0;
    if (diffuse && !prev_delta) { break; } // end path if two scatters in a row are diffuse

    if (diffuse && prev_delta) { // diffuse bounce after delta scatter/camera
      L += beta * sampleLd(prev_l_ctx, intr.val, -r.u, sampler.R1(), sampler.R2());
    }

    // update path for next segment
    const Vec3 w_o      = intr->geom.toLocal(-r.u);
    const auto f_sample = bxdf::sampleDir(bxdf, w_o, sampler.R1(), sampler.R2());
    if (!f_sample) { break; }
    beta *= f_sample->weight;
    f_pdf_i    = f_sample->pdf;
    r          = {intr->geom.p, intr->geom.toWorld(f_sample->w)};
    prev_delta = !diffuse;
  }

  return L;
}

Radiance SurfBPTIntegrator::contributeDoubleDiffuseScatterPaths(
  PathVertices &cam_verts, PathVertices &light_verts) const {
  // check if paths can be connected
  ConnectedSubpaths path = {cam_verts, light_verts};
  const u32         n_C  = path.n_C;
  const u32         n_L  = path.n_L;
  if (n_C < 2 || n_L < 2) { return 0; }

  const Attenuation c_nC1nL1 = connectVertices(
    cam_verts[n_C - 2], cam_verts[n_C - 1], light_verts[n_L - 1], light_verts[n_L - 2]);
  if (!c_nC1nL1.nonzero()) { return 0; }

  const Vec3 edge           = light_verts[n_L - 1].p - cam_verts[n_C - 1].p;
  const Ray  connection_ray = {cam_verts[n_C - 1].p, edge.normalized()};
  if (aggregate->intersectBool(connection_ray, TOL, edge.norm() - TOL)) { return 0; }

  const SubpathAttenuations    alpha_L(SubpathType::LIGHT_SUBPATH, path);
  const SubpathAttenuations    alpha_C(SubpathType::CAMERA_SUBPATH, path);
  const SubpathGeometryFactors G(path);
  const SubpathMISWeights      MIS(path, G);

  return MIS.w * alpha_L[n_L] * c_nC1nL1 * alpha_C[n_C];
}

void SurfBPTIntegrator::contributeCDSLPaths(
  Film *film, const LightLeSample &Le_sample, NumSampler &sampler) const {
  // generate light -> specular chain -> diffuse -> camera
  Ray         r    = Le_sample.ray;
  Attenuation beta = Le_sample.L_e0 * Le_sample.L_e1 / (Le_sample.dPdA * Le_sample.dPdProjSig);
  N2          px   = {0, 0};

  for (u32 i = 0; i < max_light_segs; i++) { // get specular chain
    auto intr = aggregate->intersect(r, TOL);
    if (!intr) { break; }
    if (!intr->surf) { break; }
    const BxDF bxdf = intr->surf->bxdf;

    if (bxdf::isDelta(bxdf)) { // extend specular chain
      const auto f_sample = bxdf::sampleDir(
        bxdf, intr->geom.toLocal(-r.u), sampler.R1(), 0, TransportType::IMPORTANCE);
      if (!f_sample) { break; }
      beta *= f_sample->weight;
      r = {intr->geom.p, intr->geom.toWorld(f_sample->w)};
    } else {                 // diffuse vertex
      if (i == 0) { break; } // don't double count CDL paths
      // sample camera importance
      const R2                U_lens    = sampler.R2();
      const CameraWeSampleCtx We_ctx    = {intr->geom.p, U_lens};
      const auto              We_sample = camera->sampleWe(We_ctx);
      if (!We_sample) { break; } // ray misses sensor
      if (aggregate->intersectBool({intr->geom.p, We_sample->u}, TOL, We_sample->d - TOL)) {
        break;
      }
      px                 = film->pxOf(We_sample->uv_film);
      const Vec3     w_i = intr->geom.toLocal(-r.u);
      const Vec3     w_o = intr->geom.toLocal(We_sample->u);
      const Radiance L   = beta * bxdf::f(bxdf, w_i, w_o) * abs(w_o.z) * We_sample->We /
                           (We_sample->d * We_sample->d);
      film->splatImageSample(px.x, px.y, L.val);
      break;
    }
  }
  film->imageSampled();
}

// *********************************************************************************************
/// @section bidirectional integrator

R1 BPTIntegrator::misWeight(u32 s, const Subpath &y, const LightSampleCtx &l_ctx, u32 t,
  const Subpath &z, const Vec3 &u_esc, OptPtr<Light> inf_light) const {
  if (t == 0 || (s <= 1 && t == 1)) { return 0; } // no t=0 or s=0,1 t=1 paths are generated
  if (s == 0 && !inf_light && !z[t - 1].v_info.intr.light()) { // no light on camera subpath
    return 0;
  }
  if (s == 0 && t == 2) { return 1; } // only way s+t==2 paths are generated

  R1 p_s   = 1;
  R1 inv_w = p_s * p_s;
  R1 p_i   = p_s;
  for (u32 i = s; i > 0; i--) { // i to i-1 (contrib. from s-1 to 0 light vertices)
    const auto &y_i = i == s ? z[t - 1] : y[i];

    R1 dPdSig_i;
    R1 dPdOmega_i;
    if (i == s && t == 1) { // calculate dPdSig_i for connection edge to camera
      const Vec3 w_i = y_i.basis.toBasis(y[i - 1].p - y_i.p).normalized();
      dPdSig_i       = y_i.c_info.camera->dPdProjSig(abs(w_i.z));
      dPdOmega_i     = dPdSig_i * abs(w_i.z);
    } else if (i >= s - 1) { // calculate dPdSig_i for connection edge
      const Pnt3 &p_o = i == s ? z[t - 2].p : z[t - 1].p;
      const Vec3  w_o = y_i.basis.toBasis(p_o - y_i.p).normalized();
      // use escape direction for connection to infinite lights
      const Vec3  u_i = (inf_light && i == 1) ? u_esc : y[i - 1].p - y_i.p;
      const Vec3  w_i = y_i.basis.toBasis(u_i).normalized();

      dPdOmega_i = y_i.v_info.sf().pdfDir(w_i, w_o, TransportType::RADIANCE);
      dPdSig_i   = dPdOmega_i;
      if (y_i.onSurface()) { dPdSig_i /= abs(w_i.z); }
    } else {
      dPdSig_i    = y_i.v_info.dPdSig_i;
      const R1 fs = // foreshortening
        y_i.onSurface() ? abs(y_i.basis.toBasis(y[i - 1].p - y_i.p).normalized().z) : 1;
      dPdOmega_i = dPdSig_i * fs;
    }
    const R1 dPdA_i = y_i.delta() ? 1 : dPdSig_i * G(y_i, y[i - 1]);

    bool delta;
    R1   pdf_ratio;
    if (inf_light && i == 1) { // infinite endpoint, use solid angle measure
      delta = inf_light->delta_dir;

      const R1 pmf        = light_sampler.pmfLight(l_ctx, inf_light);
      const R1 dPdOmega_o = delta ? pmf : pmf * inf_light->dPdSig(-u_esc);
      pdf_ratio           = dPdOmega_i / dPdOmega_o;
    } else if (inf_light && i == 2) { // infinite endpoint, use projected disk area
      delta = y[i - 1].delta();

      const R1 fs     = y[i - 1].onSurface() ? abs(y[i - 1].basis.e2 % u_esc) : 1;
      const R1 dPdA_o = inf_light->dPdA() * fs;
      pdf_ratio       = dPdA_i / dPdA_o;
    } else { // finite endpoint
      R1 dPdA_o;
      if (i == 1) {
        dPdA_o = y[0].l_info.dPdA * y[0].l_info.pmf;
        delta  = y[0].l_info.light->delta_pnt;
      } else {
        const R1 dPdSig_o = i == 2 ? y[0].l_info.dPdSig_o : y[i - 2].v_info.dPdSig_o;
        dPdA_o            = y[i - 2].delta() ? 1 : dPdSig_o * G(y[i - 1], y[i - 2]);
        delta             = y[i - 1].delta() || y[i - 2].delta();
      }
      pdf_ratio = dPdA_i / dPdA_o;
    }
    p_i *= pdf_ratio;
    R1 r_i = i == 1 ? p_i * CSUBPATHS / static_cast<R1>(CSUBPATHS + LSUBPATHS - 1) : p_i;
    if (!delta) { inv_w += r_i * r_i; }
  }

  R1 p_j = p_s;
  for (u32 j = t; j > 1; j--) { // j to j-1 (contrib. from t-1 to 1 camera vertices)
    R1 pdf_ratio;
    if (inf_light && s == 0 && j == t) { // camera subpath endpoint is infinite light
      const auto &z_last = z.back();
      R1          dPdOmega_i;
      if (z_last.delta()) {
        dPdOmega_i = 1;
      } else {
        const Vec3 w_cond = z_last.basis.toBasis((z[t - 3].p - z_last.p)).normalized();
        const Vec3 w_samp = z_last.basis.toBasis(u_esc);
        dPdOmega_i        = z_last.v_info.sf().pdfDir(w_samp, w_cond, TransportType::RADIANCE);
      }

      const R1 pmf        = light_sampler.pmfLight(l_ctx, inf_light);
      const R1 dPdOmega_o = inf_light->delta_dir ? pmf : pmf * inf_light->dPdSig(-u_esc);
      pdf_ratio           = dPdOmega_o / dPdOmega_i;
    } else { // other cases
      R1 dPdA_o;
      if (inf_light && ((s == 0 && j == t - 1) || (s == 1 && j == t))) { // infinite endpoint
        // inf_light and s==0 ALWAYS has t==csubp.size()+1, so the last vertex is at t-2,
        // s==1 case happens for any path with t at most csubp.size() => last vert. at t-1
        const u32 idx = s == 0 ? t - 2 : t - 1;

        const R1 fs = z[idx].onSurface() ? abs(z[idx].basis.e2 % u_esc) : 1; // foreshortening
        dPdA_o      = inf_light->dPdA() * fs;
      } else {
        if (s == 0 && j == t) { // interpret camera subpath endpoint as light source
          const auto &intr = z[t - 1].v_info.intr;
          const R1    pmf  = light_sampler.pmfLight(l_ctx, intr.light());
          dPdA_o           = pmf * intr.light()->dPdA();
        } else {
          const auto &z_j = j == t ? y[s - 1] : z[j];
          R1          dPdSig_o;
          if (s == 0 && j == t - 1) {
            const Vec3  w_o  = z[t - 1].basis.toBasis(z[t - 2].p - z[t - 1].p).normalized();
            const auto &intr = z[t - 1].v_info.intr;
            dPdSig_o         = intr.type == SFType::BXDF ? intr.light()->dPdSig(w_o.z) : 0;
          } else if (j == t && s == 1) { // calculate dPdSig_o for connection edge
            const Vec3 w_o = z_j.basis.toBasis(z[j - 1].p - z_j.p).normalized();
            dPdSig_o       = z_j.l_info.light->dPdSig(w_o);
          } else if (j >= t - 1) {
            const Vec3  w_o = z_j.basis.toBasis(z[j - 1].p - z_j.p).normalized();
            const Pnt3 &p_i = j == t ? y[s - 2].p : y[s - 1].p;
            const Vec3  u_i = (inf_light && s == 1 && j == t - 1) ? u_esc : p_i - z_j.p;
            const Vec3  w_i = z_j.basis.toBasis(u_i).normalized();
            dPdSig_o        = z_j.v_info.sf().pdfDir(w_o, w_i, TransportType::IMPORTANCE);
            if (z_j.onSurface()) { dPdSig_o /= abs(w_o.z); }
          } else {
            dPdSig_o = z_j.v_info.dPdSig_o;
          }
          const R1 G_o = G(z_j, z[j - 1]);
          dPdA_o       = z_j.delta() ? 1 : dPdSig_o * G_o;
        }
      }
      const R1 dPdSig_i = j == 2 ? z[0].c_info.dPdSig_i : z[j - 2].v_info.dPdSig_i;
      const R1 dPdA_i   = z[j - 2].delta() ? 1 : dPdSig_i * G(z[j - 1], z[j - 2]);
      pdf_ratio         = dPdA_o / dPdA_i;
    }
    p_j *= pdf_ratio;
    const R1 r_j =
      s == 0 ? p_j * (CSUBPATHS + LSUBPATHS - 1) / static_cast<R1>(CSUBPATHS) : p_j;

    const bool delta_j1 =
      (inf_light && s == 0 && j == t) ? inf_light->delta_dir : z[j - 1].delta();
    if (!delta_j1 && !z[j - 2].delta()) { inv_w += r_j * r_j; }
  }
  // don't do t==0 weight since I don't do those paths

  return 1.f / inv_w;
}

Radiance BPTIntegrator::connectSubpathPrefix(Film *film, const N2 &px, u32 s, const Subpath &y,
  const LightSampleCtx &l_ctx, const Vec3 &u_emission, u32 t, const Subpath &z, u8 i,
  const Attenuation &lambda_weight, NumSampler &sampler) const {
  if (s == 0 && t > 1) { // camera subpath becomes full path
    // *********************************************************
    /// @subsection area light emission from vertices on camera subpaths
    const auto    &z_t = z[t - 1];
    const Radiance Le  = z_t.v_info.intr.Le();
    // Non-emitting endpoints can have zero PDFs, but cannot contribute to this strategy.
    if (!Le.nonzero()) { return 0; }
    return misWeight(s, y, l_ctx, t, z) * Le * z_t.v_info.throughput /
           z_t.v_info.medium_pdf.avg();

  } else if (s == 1 && t > 1) { // connect camera subpath directly to light
    // *********************************************************
    /// @subsection direct lighting
    const auto &z_t = z[t - 1];
    if (z_t.delta()) { return 0; }
    const auto y_0 = y[0];
    if (y_0.l_info.light->infinite) { // infinite light, connect in same direction as emitted
      ReqPtr<Light> inf_light = y_0.l_info.light;
      const R1      d         = aggregate->bounds().diameter();
      const auto    Tr_info   = transmittance({z_t.p, -u_emission}, d, sampler, i);
      if (!Tr_info.Tr.nonzero()) { return 0; } // connection occluded
      const Vec3        w_i = z_t.basis.toBasis(-u_emission);
      const Vec3        w_o = z_t.basis.toBasis(z[t - 2].p - z_t.p).normalized();
      const Attenuation f_c = z_t.v_info.sf().f(w_i, w_o);
      // note that f_l is omitted bc current infinite lights have no directional attenuation
      const R1          fs = z_t.onSurface() ? abs(w_i.z) : 1;
      if (!f_c.nonzero()) { return 0; }
      return misWeight(s, y, l_ctx, t, z, -u_emission, inf_light.ptr) * y_0.l_info.alphaL_1 *
             Tr_info.Tr * fs * f_c * z_t.v_info.throughput /
             (z_t.v_info.medium_pdf * Tr_info.m_pdf).avg();
    } else { // finite light
      const Vec3 l       = y_0.p - z_t.p;
      const R1   d2      = l.normSquared();
      const R1   d       = sqrt(d2);
      const Vec3 u       = l / d;
      const auto Tr_info = transmittance({z_t.p, u}, d - TOL, sampler, i);
      if (!Tr_info.Tr.nonzero()) { return 0; } // connection obstructed
      const Vec3        w_iz = z_t.basis.toBasis(u);
      const Vec3        w_oz = z_t.basis.toBasis(z[t - 2].p - z_t.p).normalized();
      const Vec3        w_oy = y_0.basis.toBasis(-u);
      const R1          f_l  = y_0.l_info.light->dirAttenuation(abs(w_oy.z));
      const Attenuation f_c  = z_t.v_info.sf().f(w_iz, w_oz);

      R1 G = 1 / d2;
      if (y_0.onSurface()) { G *= abs(w_oy.z); }
      if (z_t.onSurface()) { G *= abs(w_iz.z); }
      if (G == 0 || !f_c.nonzero()) { return 0; }
      return misWeight(s, y, l_ctx, t, z) * y_0.l_info.alphaL_1 * f_l * G * Tr_info.Tr * f_c *
             z_t.v_info.throughput / (z_t.v_info.medium_pdf * Tr_info.m_pdf).avg();
    }
  } else if (s > 1 && t == 1) { // connect light subpath to camera
    // *********************************************************
    /// @subsection light tracing
    const auto             &y_s       = y[s - 1];
    const R2                U_lens    = sampler.R2();
    const CameraWeSampleCtx We_ctx    = {y_s.p, U_lens};
    const auto              We_sample = camera->sampleWe(We_ctx);
    if (!We_sample) { return 0; } // ray misses sensor
    const auto Tr_info = transmittance({y_s.p, We_sample->u}, We_sample->d - TOL, sampler, i);
    if (!Tr_info.Tr.nonzero()) { return 0; }
    const N2          px  = film->pxOf(We_sample->uv_film);
    const Vec3        w_i = y_s.basis.toBasis(y[s - 2].p - y_s.p).normalized();
    const Vec3        w_o = y_s.basis.toBasis(We_sample->u);
    const Attenuation f_s = y_s.v_info.sf().f(w_i, w_o);
    R1                G   = 1.f / (We_sample->d * We_sample->d);
    if (y_s.onSurface()) { G *= abs(w_o.z); }
    if (!f_s.nonzero()) { return 0; }

    // check for light subpath starting from infinite light
    Vec3          u_esc     = {0, 0, 0};
    OptPtr<Light> inf_light = nullptr;
    if (y[0].l_info.light->infinite) {
      inf_light = y[0].l_info.light.ptr;
      u_esc     = (y[0].p - y[1].p).normalized();
    }
    Radiance L = lambda_weight * misWeight(s, y, l_ctx, t, z, u_esc, inf_light) *
                 y_s.v_info.throughput * Tr_info.Tr * f_s * G * We_sample->We /
                 (y_s.v_info.medium_pdf * Tr_info.m_pdf).avg();

    // clamp to max contribution
    const R1 m = L.supNorm();
    if (m > MAX_CONTRIB) { L *= MAX_CONTRIB / m; }
    L *= 1 / static_cast<R1>(CSUBPATHS + LSUBPATHS - 1); // rescale based on total subpaths
    film->splatImageSample(px.x, px.y, L.val);           // splat into film
    return 0;

  } else if (s > 1 && t > 1) { // connect subpaths
    // *********************************************************
    /// @subsection regular subpath connection
    const auto &z_t = z[t - 1];
    const auto &y_s = y[s - 1];
    if (z_t.delta() || y_s.delta()) { return 0; } // specular vertex
    const Vec3 l       = y_s.p - z_t.p;
    const R1   d2      = l.normSquared();
    const R1   d       = sqrt(d2);
    const Vec3 u       = l / d;
    const auto Tr_info = transmittance({z_t.p, u}, d - TOL, sampler, i);
    if (!Tr_info.Tr.nonzero()) { return 0; } // occluded connection
    const Vec3        w_iy = y_s.basis.toBasis(y[s - 2].p - y_s.p).normalized();
    const Vec3        w_oy = y_s.basis.toBasis(-u);
    const Vec3        w_iz = z_t.basis.toBasis(u);
    const Vec3        w_oz = z_t.basis.toBasis(z[t - 2].p - z_t.p).normalized();
    const Attenuation f_y  = y_s.v_info.sf().f(w_iy, w_oy);
    const Attenuation f_z  = z_t.v_info.sf().f(w_iz, w_oz);
    R1                G    = 1.f / d2;
    if (y_s.onSurface()) { G *= abs(w_oy.z); }
    if (z_t.onSurface()) { G *= abs(w_iz.z); }
    if (G == 0 || !(f_y * f_z).nonzero()) { return 0; }

    // check for light subpath starting from infinite light
    Vec3          u_esc     = {0, 0, 0};
    OptPtr<Light> inf_light = nullptr;
    if (y[0].l_info.light->infinite) {
      inf_light = y[0].l_info.light.ptr;
      u_esc     = (y[0].p - y[1].p).normalized();
    }
    const R1 total_media_pdf =
      (y_s.v_info.medium_pdf * Tr_info.m_pdf * z_t.v_info.medium_pdf).avg();

    return misWeight(s, y, l_ctx, t, z, u_esc, inf_light) * y_s.v_info.throughput * f_y * G *
           Tr_info.Tr * f_z * z_t.v_info.throughput / total_media_pdf;
  }
  return 0;
}

Option<BPTIntegrator::EscapeInfo> BPTIntegrator::sampleCameraSubpath(Subpath &c_subp,
  const CameraRaySample &c_sample, u8 channel, R1 lambda, NumSampler &sampler) const {
  c_subp.emplace_back(c_sample, camera);
  return randomWalk(c_subp, c_sample.ray, channel, lambda, sampler, TransportType::RADIANCE);
}

void BPTIntegrator::sampleLightSubpath(Subpath &l_subp, ReqPtr<Light> light, R1 l_pmf,
  const LightLeSample &Le_sample, u8 channel, R1 lambda, NumSampler &sampler) const {
  l_subp.emplace_back(Le_sample, light, l_pmf);
  randomWalk(l_subp, Le_sample.ray, channel, lambda, sampler, TransportType::IMPORTANCE);
}

Option<BPTIntegrator::EscapeInfo> BPTIntegrator::randomWalk(Subpath &subp, const Ray &ray, u8 i,
  R1 lambda, NumSampler &sampler, TransportType type) const {
  Ray r = ray;

  // set subpath throughput for 2 vertex path
  Attenuation alpha;
  if (type == TransportType::RADIANCE) { // camera subpath
    const auto &v = subp[0].c_info;
    alpha         = v.alphaC_1 * v.W_e1 / v.dPdSig_i;
  } else { // light subpath
    const auto &v = subp[0].l_info;
    alpha         = v.alphaL_1 * v.L_e1 / (v.light->infinite ? v.dPdA : v.dPdSig_o);
  }

  Attenuation beta      = alpha; // subpath throughput for RR
  R1          eta_scale = 1;     // ior scaling
  R3          m_pdf     = 1;     // medium pdf for subpath
  u32         segs      = 0;     // number of segments
  while (true) {                 // extend path by up to n vertices
    const auto intr = aggregate->intersectSpectral(lambda, r, TOL, R1_SUP);
    if (!intr) {                                            // misses scene
      if (type == TransportType::IMPORTANCE) { return {}; } // terminate path

      // handle infinite lights
      return {alpha, r, m_pdf};
    }

    // account for participating media
    MediumInstance medium = intr->medium();
    bool           exited = false;
    if (medium.scatters()) { // delta tracking
      Attenuation Tr        = 1;
      bool        absorbed  = false;
      bool        scattered = false;
      R1          t         = 0;
      const R1    t_max     = intr->geom.t;
      NumSampler  maj_sampler(hash(std::bit_cast<u32>(sampler.R1())));
      maj_sampler.setSampleIdx(0);
      while (true) { // interaction loop tracking loop
        const MajorantSampleCtx ctx        = {r, t, t_max};
        const auto              maj_sample = medium.sampleMajorant(ctx, i, maj_sampler.R1());
        if (!maj_sample.intr) {
          if (maj_sample.pdf[i] == 0) { return {}; } // terminate path on 0 pdf
          Tr *= maj_sample.T_maj / maj_sample.pdf[i];
          m_pdf *= maj_sample.pdf / maj_sample.pdf[i];
        }
        if (maj_sample.exited) { // exited medium
          exited = true;
          alpha *= Tr;
          beta *= Tr;
          break; // go to surface scattering/medium continuation
        }
        t = maj_sample.t;                   // update beginning of next majorant
        if (!maj_sample.intr) { continue; } // no medium interaction for this segment

        // medium interaction: one of absorption, scattering, or null-scattering
        exited            = false;
        const R1   p_abs  = maj_sample.intr->sigma_a[i] / maj_sample.sigma_maj[i];
        const R1   p_scat = maj_sample.intr->sigma_s[i] / maj_sample.sigma_maj[i];
        const R1   U_lobe = maj_sampler.R1();
        const Pnt3 p_intr = r(maj_sample.t);
        if (U_lobe < p_abs) { // absorption, end path at previous vertex
          absorbed = true;
          /// TODO: figure out how to include volume emission without adding a vertex for it
          // alpha *= Tr * maj_sample.intr.sigma_a / p_abs;
          break;                              // exit delta-tracking
        } else if (U_lobe < p_abs + p_scat) { // scattering, add vertex, continue path
          scattered = true;

          // update throughput tracking
          const Attenuation scatter = maj_sample.T_maj * maj_sample.intr->sigma_s;
          if (scatter[i] == 0) { return {}; } // terminate path on 0 pdf
          const Attenuation throughput = Tr * scatter / scatter[i];
          alpha *= throughput;
          beta *= throughput;
          m_pdf *= scatter / scatter[i];

          if (++segs == max_segs) { // max length, add scattering endpoint
            absorbed = true;
            subp.emplace_back(
              VertexType::MEDIUM, p_intr, Basis::axes, maj_sample.intr.val, alpha, m_pdf);
            break; // end path
          }

          // sample new direction, compute directional pdfs
          const PhaseFunction pf        = maj_sample.intr->pf.val;
          const Vec3          u_prev    = (r.o - p_intr).normalized();
          const auto          pf_sample = pf::sampleDir(pf, u_prev, sampler.R2());
          if (!pf_sample) { // no new direction, place endpoint vertex
            absorbed = true;
            subp.emplace_back(
              VertexType::MEDIUM, p_intr, Basis::axes, maj_sample.intr.val, alpha, m_pdf);
            break; // end path
          }

          // place scattering vertex
          const Vec3 u_next      = pf_sample->u;
          const R1   dPdSig_next = pf_sample->pdf;
          const R1   dPdSig_prev = pf::pdfDir(pf, u_prev, u_next);
          const R1   dPdSig_o    = type == TransportType::RADIANCE ? dPdSig_prev : dPdSig_next;
          const R1   dPdSig_i    = type == TransportType::RADIANCE ? dPdSig_next : dPdSig_prev;
          subp.emplace_back(VertexType::MEDIUM, p_intr, Basis::axes, maj_sample.intr.val, alpha,
            dPdSig_o, dPdSig_i, m_pdf);

          // update for next path segment
          alpha *= pf_sample->weight;
          beta *= pf_sample->weight;
          r = {p_intr, u_next};
          break; // exit delta-tracking, continue path
        } else { // null-scattering
          const Attenuation sigma_n = max(
            R3(0), (maj_sample.sigma_maj - maj_sample.intr->sigma_a - maj_sample.intr->sigma_s)
                     .val.rgb);
          const Attenuation null = maj_sample.T_maj * sigma_n;
          if (null[i] == 0) { return {}; } // terminate path on 0 pdf
          Tr *= null / null[i];
          m_pdf *= null / null[i];
        }
      }
      if (absorbed) { break; }     // end path
      if (scattered) { continue; } // skip surface scattering
    } else {
      exited               = true;
      const TrInfo Tr_info = medium.transmittance(r, intr->geom.t, sampler.R1());
      m_pdf *= Tr_info.m_pdf;
      alpha *= Tr_info.Tr;
      beta *= Tr_info.Tr;
    }

    if (!intr->surf && exited) { // volume boundary without surface, continue path
      r = intr->continueRay(r);
      continue;
    }

    // surface scattering vertex attributes
    const VertexType            v_type = VertexType::SURFACE;
    const ScatteringInteraction s_intr(intr->surf.val);
    const ScatteringFunction    sf(intr->surf->bxdf);
    const Pnt3                  p(intr->geom.p);
    const Basis                 basis(intr->geom.basis());

    // going to place a vertex, increment segments
    if (++segs == max_segs) { // max length reached, place endpoint vertex
      subp.emplace_back(v_type, p, basis, s_intr, alpha, m_pdf);
      break;
    }

    // sample new direction
    const Vec3 w_prev    = basis.toBasis(-r.u);
    const auto sf_sample = sf.sampleDir(w_prev, sampler.R1(), sampler.R2(), type);
    if (!sf_sample || !sf_sample->weight.nonzero()) { // no scattering, keep the endpoint
      subp.emplace_back(v_type, p, basis, s_intr, alpha, m_pdf);
      break;
    }

    const Vec3 w_next      = sf_sample->w;
    const R1   dPdSig_next = sf_sample->pdf / abs(w_next.z);

    // RR termination
    beta *= sf_sample->weight;
    if (sf_sample->transmission && type == TransportType::RADIANCE) {
      eta_scale *= sqr(bxdf::invEta(sf.bxdf));
    }
    R1 p_RR = 1;
    if (segs > 2) {
      p_RR = min(beta.supNorm() * eta_scale, 1.f);
      if (sampler.R1() >= p_RR) { // subpath terminated
        subp.emplace_back(v_type, p, basis, s_intr, alpha, m_pdf);
        break;
      }
      beta *= 1 / p_RR;
    }

    // place scattering vertex
    const R1 dPdSig_prev = (s_intr.delta ? 1 : sf.pdfDir(w_prev, w_next, type)) / abs(w_prev.z);
    const R1 dPdSig_o    = type == TransportType::RADIANCE ? dPdSig_prev : dPdSig_next;
    const R1 dPdSig_i    = type == TransportType::RADIANCE ? dPdSig_next : dPdSig_prev;
    subp.emplace_back(v_type, p, basis, s_intr, alpha, dPdSig_o, dPdSig_i, m_pdf);

    // update for next vertex
    alpha *= sf_sample->weight / p_RR;
    r = intr->continueRay({p, basis.fromBasis(w_next)});
  }
  return {};
}

TrInfo BPTIntegrator::transmittance(const Ray &ray, R1 d_max, NumSampler &sampler, u8 i) const {
  Ray    r = ray;
  R1     d = d_max;
  TrInfo info;

  while (true) {
    const auto intr = aggregate->intersect(r, TOL);
    if (!intr) { break; }          // escaped scene
    if (intr->geom.t >= d - TOL) { // last segment
      const auto seg_info = intr->medium().transmittance(r, d, sampler.R1(), i);
      info.Tr *= seg_info.Tr;
      info.m_pdf *= seg_info.m_pdf;
      break;
    }
    if (intr->surf) { return {0, 0}; } // obstructed

    // changes medium
    const auto seg_info = intr->medium().transmittance(r, intr->geom.t, sampler.R1(), i);
    info.Tr *= seg_info.Tr;
    info.m_pdf *= seg_info.m_pdf;
    d -= intr->geom.t + TOL;
    r = intr->continueRay(r);
  }
  return info;
}

void BPTIntegrator::integrate(Film *film, const N2 &px, NumSampler &sampler) const {
  // ***********************************************************
  /// @subsection channel and wavelength selection

  // choose primary channel for volume sampling
  const u8 channel = min(static_cast<u8>(3 * sampler.R1()), 2);

  // choose wavelength for dispersion
#if defined(EOS_SPECTRAL)
  const R1          lmda   = cmf.sample(sampler.R1());
  const Attenuation w_lmda = cie1931NormalizedCMF(lmda) / cmf.pdf(lmda);
#else
  const R1          lmda   = 0;
  const Attenuation w_lmda = 1;
#endif

  // ***********************************************************
  /// @subsection generate subpaths

  LightSampleCtx                            ls_ctx;
  std::array<Subpath, CSUBPATHS>            csubps;
  std::array<Option<EscapeInfo>, CSUBPATHS> escapes;
  for (u32 c = 0; c < CSUBPATHS; c++) { // generate camera subpaths

    // generate camera sample
    const R4 xi      = sampler.R4();
    const R2 uv_film = {(px.x + xi.x) / film->px.w, (film->px.h - px.y - xi.y) / film->px.h};
    const R2 U_lens  = {xi.z, xi.w};
    const CameraSampleCtx cs_ctx     = {uv_film, U_lens};
    const auto            cam_sample = camera->sampleRay(cs_ctx);
    if (c == 0) { ls_ctx = camera->getLightSampleCtx(cam_sample.p_lens); }

    escapes[c] = sampleCameraSubpath(csubps[c], cam_sample, channel, lmda, sampler);
  }

  std::array<Subpath, LSUBPATHS> lsubps;
  std::array<Vec3, LSUBPATHS>    emission_dirs;
  for (u32 l = 0; l < LSUBPATHS; l++) { // for light subpaths per camera subpath

    // generate light sample
    const auto light_sample = light_sampler.sampleLight(ls_ctx, sampler.R1());
    const R4   U_Le         = sampler.R4();
    if (!light_sample) { continue; } // no light
    const auto Le_sample = light_sample->light->sampleLe(U_Le);
    emission_dirs[l]     = Le_sample.ray.u;

    sampleLightSubpath(
      lsubps[l], light_sample->light, light_sample->pmf, Le_sample, channel, lmda, sampler);
  }

  // *********************************************************
  /// @subsection connect subpaths

  // CSUBPATH samples of s=0 connections
  Radiance L_s0 = 0;
  for (u32 c = 0; c < CSUBPATHS; c++) {
    for (u32 t = 2; t <= csubps[c].size(); t++) {
      if (t - 1 <= max_segs) {
        L_s0 += connectSubpathPrefix(film, px, 0, lsubps[0], ls_ctx, emission_dirs[0], t,
          csubps[c], channel, w_lmda, sampler);
      }
    }
    if (escapes[c] && csubps[c].size() <= max_segs) { // contribution from infinite lights
      Subpath nopath;
      for (const auto inf_light : infinite_lights) {
        L_s0 += escapes[c]->throughput * inf_light->Le(escapes[c]->ray) *
                misWeight(0, nopath, ls_ctx, csubps[c].size() + 1, csubps[c], escapes[c]->ray.u,
                  inf_light.ptr) /
                escapes[c]->m_pdf.avg();
      }
    }
  }
  L_s0 *= 1 / static_cast<R1>(CSUBPATHS);

  // LSUBPATHS + CSUBPATHS - 1 samples of s,t >= 1 connections
  Radiance L_s1       = 0;
  auto     connection = [&](u32 c, u32 l) {
    for (u32 s = 1; s <= lsubps[l].size(); s++) {
      for (u32 t = 1; t <= csubps[c].size(); t++) {
        if (s + t - 1 <= max_segs) {
          L_s1 += connectSubpathPrefix(film, px, s, lsubps[l], ls_ctx, emission_dirs[l], t,
            csubps[c], channel, w_lmda, sampler);
        }
      }
    }
  };
  for (u32 c = 0; c < CSUBPATHS; c++) { connection(c, 0); }
  for (u32 l = 1; l < LSUBPATHS; l++) { connection(0, l); }
  L_s1 *= 1 / static_cast<R1>(CSUBPATHS + LSUBPATHS - 1);

  const Radiance L = w_lmda * (L_s0 + L_s1);
  const R1       m = L.supNorm();
  film->splat(px.x, px.y, m > MAX_CONTRIB ? (L * MAX_CONTRIB / m).val : L.val);
  film->imageSampled();
}

} // namespace eos
