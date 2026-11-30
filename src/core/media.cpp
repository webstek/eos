// *********************************************************************************************
/// @file media.cpp
/// @version 0.9
/// @date 2026-11216
/// @author Kyle Webster
/// @brief Medium implementations
// ******************************

#include "core/media.hpp"
#include "core/numsamplers.hpp"

namespace eos {

// *********************************************************************************************
/// @section NonScatteringMedium implementation

TransferSample NonScatteringMedium::sampleTransfer(
  const Ray &ray, R1 t_max, u8 i, R1 U_dist, R1 U_type, R1 U_equiangular, const Pnt3 &p) const {
  if (!sigma_a.nonzero()) { return {TransferType::EXITED, 1, 1}; } // check for no absorption

  // select channel to use
  const R1 sigma_i = sigma_a.component(i);

  // csd free path sample
  const R1 d = sampleExponential(sigma_i, U_dist);
  if (d >= t_max) { // check for exit and compute exit csd if so
    const Attenuation T_exit = exp(-sigma_a * t_max);
    const R3          pdf    = T_exit;
    return {TransferType::EXITED, T_exit, pdf};
  }

  // absorbed
  const Attenuation Tr  = exp(-sigma_a * d);
  const R3          pdf = sigma_a * Tr;
  return {TransferType::ABSORBED, Tr, pdf, L_e, sigma_a};
}

MajorantSample NonScatteringMedium::sampleMajorant(
  const MajorantSampleCtx &ctx, u8 i, R1 U_t) const {
  if (!sigma_a.nonzero()) { return MajorantSample::vacuum(ctx.t_max); } // effectively vacuum

  // sample free path length
  const R1 sigma_maj_i = sigma_a.component(i);
  const R1 d           = sampleExponential(sigma_maj_i, U_t);
  const R1 d_max       = ctx.t_max - ctx.t_min;
  if (d >= d_max) { // exited medium
    const Attenuation T_exit = exp(-sigma_a * d_max);
    const R3          pdf    = T_exit;
    return {pdf, ctx.t_max, T_exit, 0, {}, true};
  }
  // absorbed at distance d
  const Attenuation T_maj = exp(-sigma_a * d);
  const R3          pdf   = sigma_a * T_maj;
  return {pdf, ctx.t_min + d, T_maj, sigma_a, MediumInteraction{L_e, sigma_a, 0, {}}, false};
}

// *********************************************************************************************
/// @section HomogenousMedium implementation

TransferSample HomogenousMedium::sampleTransfer(const Ray &ray, R1 t_max, u8 i, R1 U_dist,
  R1 U_type, R1 U_eq, const Pnt3 &p_equiangular) const {
  if (!sigma_t.nonzero()) { return {TransferType::EXITED, 1, 1}; } // check for no attenuation

  const EquiangularGeom eqg(p_equiangular, ray, TOL, t_max);

  const R1 p_eq = 0.5f;
  R1       d, pdf_eq;
  R3       pdf_exp;
  if (U_eq < p_eq) { // equiangular distance sample
    const R1 t_eq = sampleEquiangular(eqg.D, eqg.theta_a, eqg.theta_b, U_eq / p_eq);
    d             = t_eq + eqg.delta;
    pdf_eq        = pdfEquiangular(eqg.D, eqg.theta_a, eqg.theta_b, t_eq);
    pdf_exp       = sigma_t * exp(-sigma_t * d);
  } else {
    d       = sampleExponential(sigma_t[i], U_dist);
    pdf_exp = d < t_max ? sigma_t * exp(-sigma_t * d) : exp(-sigma_t * t_max);
    pdf_eq  = d < t_max ? pdfEquiangular(eqg.D, eqg.theta_a, eqg.theta_b, d - eqg.delta) : 0;
  }

  if (d >= t_max) { // check for exit from exponential sample technique
    const Attenuation Tr_exit = exp(-sigma_t * t_max);
    const R3          pdf     = (1 - p_eq) * pdf_exp;
    return {TransferType::EXITED, Tr_exit, pdf};
  }
  if (sigma_t[i] == 0) { // check for no scattering on selected channel
    const Attenuation Tr_exit = exp(-sigma_t * t_max);
    return {TransferType::EXITED, Tr_exit, 1};
  }

  // decide between absorbed and scattered
  const Attenuation Tr       = exp(-sigma_t * d);
  const R1          p_absorb = sigma_a[i] / sigma_t[i];
  if (U_type < p_absorb) { // absorption
    const R3 pdf = (p_eq * R3(pdf_eq) + (1 - p_eq) * pdf_exp) * sigma_a / sigma_t;
    return {TransferType::ABSORBED, Tr, pdf, L_e, sigma_a};
  } else { // scattering
    const R3 pdf = (p_eq * R3(pdf_eq) + (1 - p_eq) * pdf_exp) * sigma_s / sigma_t;
    return {TransferType::SCATTERED, Tr, pdf, L_e, sigma_a, sigma_s, d, pf};
  }
}

MajorantSample HomogenousMedium::sampleMajorant(
  const MajorantSampleCtx &ctx, u8 i, R1 U_t) const {
  if (!sigma_t.nonzero()) { return MajorantSample::vacuum(ctx.t_max); } // vacuum medium

  // sample free path length
  const R1 sigma_maj_i = sigma_t.component(i);
  const R1 d           = max(TOL, sampleExponential(sigma_maj_i, U_t)); // clamp to avoid tiny d
  const R1 d_max       = ctx.t_max - ctx.t_min;
  if (d >= d_max) { // exits medium
    const Attenuation T_exit = exp(-sigma_t * d_max);
    const R3          pdf    = T_exit;
    return {pdf, ctx.t_max, T_exit, sigma_t, {}, true};
  }

  // medium event happens
  const Attenuation T_maj = exp(-sigma_t * d);
  const R3          pdf   = sigma_t * T_maj;
  return {
    pdf, ctx.t_min + d, T_maj, sigma_t, MediumInteraction{L_e, sigma_a, sigma_s, pf}, false};
}

// *********************************************************************************************
/// @section HeterogeneousMedium implementation

std::unique_ptr<LUT3D<Attenuation, LUTMode::NEAREST>> HeterogeneousMedium::computeMajGrid(
  const N3 &res, R1 scale, u32 steps) {
  auto grid = std::make_unique<LUT3D<Attenuation, LUTMode::NEAREST>>(res.x, res.y, res.z);

  for (u32 i = 0; i < res.x; i++) {
    for (u32 j = 0; j < res.y; j++) {
      for (u32 k = 0; k < res.z; k++) {
        R1 max_ext_r = 0;
        R1 max_ext_g = 0;
        R1 max_ext_b = 0;
#if defined(EOS_OMP)
#pragma omp parallel for collapse(3) schedule(dynamic)                                         \
  reduction(max : max_ext_r, max_ext_g, max_ext_b)
#endif
        for (u32 sx = 0; sx < steps; sx++) {
          for (u32 sy = 0; sy < steps; sy++) {
            for (u32 sz = 0; sz < steps; sz++) {
              R1          u   = (i + (sx + 0.5f) / steps) / res.x;
              R1          v   = (j + (sy + 0.5f) / steps) / res.y;
              R1          w   = (k + (sz + 0.5f) / steps) / res.z;
              Attenuation ext = sigma_a->at(R3(u, v, w)) + sigma_s->at(R3(u, v, w));
              max_ext_r       = max(max_ext_r, ext.val.rgb.x);
              max_ext_g       = max(max_ext_g, ext.val.rgb.y);
              max_ext_b       = max(max_ext_b, ext.val.rgb.z);
            }
          }
        }
        Attenuation max_ext    = R3(max_ext_r, max_ext_g, max_ext_b);
        grid->data.at(i, j, k) = max_ext * scale;
      }
    }
  }
  return grid;
}

MajorantInfo HeterogeneousMedium::lookupMajorant(const Ray &ray) const {
  const R3   res   = retype<R1>(maj_grid->res());
  const R3   p     = max(R3(0), min((ray.o + ray.u * TOL) * res, res - 1));
  const N3   idx   = retype<u32>(p);
  const R3   inv_u = 1 / ray.u;
  const Vec3 t0    = (retype<R1>(idx) / res - ray.o) * inv_u;
  const Vec3 t1    = (retype<R1>(idx + 1) / res - ray.o) * inv_u;
  const Vec3 tf    = max(t0, t1);
  return {min(tf.x, tf.y, tf.z), maj_grid->data.at(idx.x, idx.y, idx.z)};
}

TrInfo HeterogeneousMedium::transmittance(const Ray &ray, R1 t_max, R1 U, u8 i) const {
  NumSampler maj_sampler(hash(std::bit_cast<u32>(U)));
  maj_sampler.setSampleIdx(0);
  Attenuation Tr    = 1;
  R3          m_pdf = 1;
  R1          t     = 0;
  while (Tr.nonzero()) { // ratio tracking
    // Resample so pdf.avg() is the conditional mixture density at every step.
    const MajorantSampleCtx ctx = {ray, t, t_max};
    const auto              maj = sampleMajorant(ctx, i, maj_sampler.R1());
    if (maj.pdf[i] == 0) { return {0, 0}; } // no connection
    Tr *= maj.T_maj / maj.pdf[i];
    m_pdf *= maj.pdf / maj.pdf[i];
    if (maj.exited) { break; }
    t = maj.t;
    if (!maj.intr) { continue; }

    // null-scattering required to continue
    const Attenuation sigma_n = max(R3(0.f), (maj.sigma_maj - maj.intr->sigma_t()).val.rgb);
    Tr *= sigma_n;
  }
  return {Tr, m_pdf};
}

MajorantSample HeterogeneousMedium::sampleMajorant(
  const MajorantSampleCtx &ctx, u8 i, R1 U_t) const {
  // get majorant info from texture-space
  const R1   scale   = ctx.ray.u.norm();
  const Ray  tex_ray = {toVolSpace(ctx.ray(ctx.t_min)), trans.inverseVec(ctx.ray.u) / scale};
  const auto maj     = lookupMajorant(tex_ray);
  const R1   t_maj   = clamp(ctx.t_min + TOL, ctx.t_min + maj.dist / scale, ctx.t_max);
  const Attenuation sigma_maj = maj.sigma_maj;

  // sample free path length
  const R1 d     = max(TOL, sampleExponential(sigma_maj[i], U_t)); // clamp to avoid tiny d
  const R1 d_maj = t_maj - ctx.t_min;
  if (d >= d_maj) { // exits majorant segment
    const Attenuation T_exit = exp(-sigma_maj * d_maj);
    const R3          pdf    = T_exit;
    const bool        exit   = t_maj == ctx.t_max;
    return {pdf, ctx.t_min + d_maj, T_exit, sigma_maj, {}, exit};
  }

  // medium interactions occurs
  const Attenuation T_maj = exp(-sigma_maj * d);
  const R3          pdf   = sigma_maj * T_maj;
  const R1          t     = ctx.t_min + d;
  return {pdf, t, T_maj, sigma_maj, sampleProperties(ctx.ray(t)), false};
}

} // namespace eos
