// *********************************************************************************************
/// @file energynormalization.hpp
/// @version 0.4
/// @date 2026-11-13
/// @author Kyle Webster
/// @brief Microfacet energy normalization (Turquin 2019 albedo scaling)
// *********************************************************************
#pragma once

#include "base/numeric.hpp"
#include "base/parallelism.hpp"
#include "base/rng.hpp"
#include "base/scattering.hpp"
#include "base/spatial.hpp"
#include "core/textures.hpp"

namespace eos {
namespace energynormalization {

// *********************************************************************************************
/// @section table configuration

constexpr u32 MU_RES    = 32;  ///< cos(theta_o) axis resolution, linear in mu
constexpr u32 ALPHA_RES = 32;  ///< roughness axis resolution, linear in alpha
constexpr u32 STRATA    = 128; ///< jittered strata per axis, STRATA^2 samples per cell
constexpr R1  MIN_ALPHA = 1e-4f;

constexpr R1  ETA_MAX           = 3;   ///< dielectric table maximum ior ratio
constexpr u32 ETA_RES           = 32;  ///< eta axis resolution
constexpr u32 DIELECTRIC_STRATA = 128; ///< dielectric cell strata
constexpr R1  S_MAX             = (ETA_MAX - 1) / (ETA_MAX + 1); // parametric mapping max

// *********************************************************************************************
/// @section conductor energy normalization table

/// @brief single-scatter sample weight G2/G1 with F = 1, zero if the sample is invalid
inline R1 conductorSampleWeight(R1 mu, R1 alpha, const R2 &U) {
  const TrowbridgeReitzGGX ggx{R2(alpha)};
  const Vec3               w(sqrt(max(0, 1 - sqr(mu))), 0, mu);
  const Nrm3               w_m    = ggx.sampleVNDF(w, U.x, U.y);
  const Vec3               w_samp = reflect(w, w_m);
  if (w_samp.z * w.z <= 0 || w % w_m <= 0) { return 0; }
  return ggx.G2(w_samp, w, w_m) / ggx.G1(w, w_m);
}

/// @brief bakes E(mu, alpha) into a lookup texture indexed by uv = (mu, alpha)
inline LUT2D<R1> bakeConductorE() {
  LUT2D<R1> lut(MU_RES, ALPHA_RES);
#if defined(EOS_OMP)
#pragma omp parallel for collapse(2) schedule(dynamic)
#endif
  for (u32 j = 0; j < ALPHA_RES; j++) {
    for (u32 i = 0; i < MU_RES; i++) {
      const R1 mu    = (i + R1(0.5)) / MU_RES;
      const R1 alpha = max(MIN_ALPHA, (j + R1(0.5)) / ALPHA_RES);
      PCG32    rng(static_cast<u64>(j) * MU_RES + i, 0);
      f64      sum = 0;
      for (u32 sy = 0; sy < STRATA; sy++) {
        for (u32 sx = 0; sx < STRATA; sx++) {
          const R2 U((sx + rng.flt()) / STRATA, (sy + rng.flt()) / STRATA);
          sum += conductorSampleWeight(mu, alpha, U);
        }
      }
      lut.data[j][i] = static_cast<R1>(sum / (STRATA * STRATA));
    }
  }
  return lut;
}

/// @brief baked conductor albedo table, built on first use (thread-safe static init)
inline const LUT2D<R1> &conductorTable() {
  static const LUT2D<R1> lut = bakeConductorE();
  return lut;
}

// *********************************************************************************************
/// @section dielectric energy normalization table

/// @brief eta to u mapping functions
namespace {

/// @brief mapping from eta to u in [0,1]
inline R1 etaToU(R1 eta) { return R1(0.5) + R1(0.5) * ((eta - 1) / (eta + 1)) / S_MAX; }

/// @brief mapping from u to eta
inline R1 uToEta(R1 u) {
  const R1 s = (2 * u - 1) * S_MAX;
  return (1 + s) / (1 - s);
}
} // namespace

/// @brief single-scatter albedo contribution of one VNDF sample, both lobes, no radiance eta^2
/// @param eta_w ior on the side of the conditioned direction w (z > 0 in the bake)
/// @param eta_t ior on the opposite side
inline R1 dielectricSampleWeight(R1 mu, R1 alpha, R1 eta_w, R1 eta_t, const R2 &U) {
  const TrowbridgeReitzGGX ggx{R2(alpha)};
  const Vec3               w(sqrt(max(0, 1 - sqr(mu))), 0, mu);
  const Nrm3               h       = ggx.sampleVNDF(w, U.x, U.y);
  const R1                 w_dot_h = w % h;
  if (w_dot_h <= 0) { return 0; }
  const R1 G1 = ggx.G1(w, h);
  const R1 F  = dielectricFr(w_dot_h, eta_w, eta_t);

  R1         sum    = 0;
  const Vec3 w_refl = reflect(w, h);
  if (w_refl.z * w.z > 0) {
    sum += F * ggx.G2(w_refl, w, h) / G1;
  } // else reflected to interior

  const auto w_trans = refract(w, h, eta_w, eta_t);
  if (!w_trans || w_trans->z * w.z >= 0) { return sum; } // total internal reflection or invalid
  return sum + (1 - F) * ggx.G2(w_trans.val, w, h) / G1;
}

/// @brief bakes E(mu, alpha, eta) into a LUT indexed by uvw = (mu, alpha, u(eta))
inline LUT3D<R1> bakeDielectricE() {
  LUT3D<R1> lut(MU_RES, ALPHA_RES, ETA_RES);
#if defined(EOS_OMP)
#pragma omp parallel for collapse(3) schedule(dynamic)
#endif
  for (u32 k = 0; k < ETA_RES; k++) {
    for (u32 j = 0; j < ALPHA_RES; j++) {
      for (u32 i = 0; i < MU_RES; i++) {
        const R1 eta   = uToEta((k + R1(0.5)) / ETA_RES);
        const R1 mu    = (i + R1(0.5)) / MU_RES;
        const R1 alpha = max(MIN_ALPHA, (j + R1(0.5)) / ALPHA_RES);
        PCG32    rng((static_cast<u64>(k) * ALPHA_RES + j) * MU_RES + i, 0);
        f64      sum = 0;
        for (u32 sy = 0; sy < DIELECTRIC_STRATA; sy++) {
          for (u32 sx = 0; sx < DIELECTRIC_STRATA; sx++) {
            const R2 U(
              (sx + rng.flt()) / DIELECTRIC_STRATA, (sy + rng.flt()) / DIELECTRIC_STRATA);
            sum += dielectricSampleWeight(mu, alpha, 1, eta, U);
          }
        }
        lut.data.at(i, j, k) = static_cast<R1>(sum / (DIELECTRIC_STRATA * DIELECTRIC_STRATA));
      }
    }
  }
  return lut;
}

/// @brief baked dielectric albedo table, built on first use (thread-safe static init)
inline const LUT3D<R1> &dielectricTable() {
  static const LUT3D<R1> lut = bakeDielectricE();
  return lut;
}

} // namespace energynormalization

// *********************************************************************************************
/// @section table evaluation free functions

/// @brief directional albedo of the single-scatter lobe with F = 1
/// @param mu cos(theta_cond) in [0,1]
/// @param alpha GGX alpha in [0,1]
inline R1 conductorEss(R1 mu, R1 alpha) {
  const R2 uv(clamp(0, mu, R1_ONE_MINUS_EPS), clamp(0, alpha, R1_ONE_MINUS_EPS));
  return energynormalization::conductorTable().eval(uv);
}

/// @brief albedo of the single-scatter dielectric BSDF (radiance eta^2 factor excluded)
/// @param mu cos(theta_cond) of the conditioned direction
/// @param alpha GGX alpha in [0,1]
/// @param eta relative ior eta_t / eta_i. LUT effectively clamps to [1 / ETA_MAX, ETA_MAX]
inline R1 dielectricEss(R1 mu, R1 alpha, R1 eta) {
  using namespace energynormalization;
  const R3 uvw(clamp(0, mu, R1_ONE_MINUS_EPS), clamp(0, alpha, R1_ONE_MINUS_EPS),
    clamp(0, etaToU(eta), R1_ONE_MINUS_EPS));
  return dielectricTable().eval(uvw);
}

} // namespace eos