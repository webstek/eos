// *********************************************************************************************
/// @file energynormalization.hpp
/// @version 0.1
/// @date 2026-11-13
/// @author Kyle Webster
/// @brief Microfacet conductor energy normalization (Turquin 2019 albedo scaling)
/// @details
/// E(mu, alpha) is the directional albedo of the single-scatter GGX conductor lobe with
/// Fresnel factored out (F = 1), so it depends only on the NDF/G model and not on the ior.
/// The table is baked with the same TrowbridgeReitzGGX code path as ConductorBRDF::sampleDir,
/// so it stays in sync with the BxDF. Apply turquinScale per channel to both f and the sample
/// weight; the pdf is unchanged.
// *************************************************************************************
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

constexpr u32 MU_RES    = 32; ///< cos(theta_o) axis resolution, linear in mu
constexpr u32 ALPHA_RES = 32; ///< roughness axis resolution, linear in alpha
constexpr u32 STRATA    = 64; ///< jittered strata per axis, STRATA^2 samples per cell
constexpr R1  MIN_ALPHA = 1e-3f;

// *********************************************************************************************
/// @section conductor energy normalization table

/// @brief single-scatter sample weight G2/G1 with F = 1, zero if the sample is invalid
/// @details mirrors ConductorBRDF::sampleDir
inline R1 conductorSampleWeight(R1 mu, R1 alpha, const R2 &U) {
  const TrowbridgeReitzGGX ggx{R2(alpha)};
  const Vec3               w(sqrt(max(0, 1 - sqr(mu))), 0, mu);
  const Nrm3               w_m    = ggx.sampleVNDF(w, U.x, U.y);
  const Vec3               w_samp = reflect(w, w_m);
  if (w_samp.z * w.z <= 0 || w % w_m <= 0) { return 0; }
  return ggx.G2(w_samp, w, w_m) / ggx.G1(w, w_m);
}

/// @brief bakes E(mu, alpha) into a lookup texture indexed by uv = (mu, alpha)
/// @details cells are baked at their centres to match LUT2D::eval's floor indexing, and each
/// cell has its own rng stream so the result is independent of thread count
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
/// @details call once at startup so render threads don't pay for the bake
inline const LUT2D<R1> &conductorTable() {
  static const LUT2D<R1> lut = bakeConductorE();
  return lut;
}

} // namespace energynormalization

// *********************************************************************************************
/// @section table evaluation free functions

/// @brief directional albedo of the single-scatter lobe with F = 1
/// @param mu cos(theta_o) in [0,1]
/// @param alpha GGX alpha in [0,1]
inline R1 conductorEss(R1 mu, R1 alpha) {
  const R2 uv(clamp(0, mu, ONE_MINUS_EPS), clamp(0, alpha, ONE_MINUS_EPS));
  return energynormalization::conductorTable().eval(uv);
}

} // namespace eos
