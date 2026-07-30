// *********************************************************************************************
/// @file sampling.hpp
/// @version 0.5
/// @date 2026-07-27
/// @author Kyle Webster
/// @brief Sampling routines
// *************************
#pragma once

#include "base/numeric.hpp"

namespace eos {

/// @brief samples a disk's area uniformly
/// @details
/// f(x,y) = 1/πR^2
/// f(x,y)dxdy = f(r,φ)drdφ -> |dxdy/drdφ| = r -> f(r,φ) = r/πR^2
/// f(r) = int_0^2π f(r,φ) dφ = 2r/R^2, f(φ) = f(r,φ)/f(r) = 1/2π
/// F(r) = r^2/R^2, F(φ) = φ/2π
/// r ~ R*sqrt(u), φ ~ 2π*u, pdf(p) = 1/πR^2
inline R2 sampleDiskUniform(R1 R, const R2 &U) {
  const R1 phi = TWO_PI * U.x;
  const R1 r   = R * sqrt(U.y);
  return {r * cos(phi), r * sin(phi)};
}
constexpr R1 pdfDiskUniform(R1 R) { return INV_PI / (R * R); }

/// @brief samples a point on the unit sphere
/// @details
/// f(X) = 1/4π
/// f(X)dX = f(φ,θ)dU -> |dX/dU| = sinθ -> f(φ,θ) = sinθ / 4π
/// f(θ) = int_0^2π f(φ,θ) dφ = 0.5sinθ, f(φ) = f(φ,θ)/f(θ) = 1/2π
/// F(θ) = (1-cosθ)/2, F(φ) = φ/2π
/// cosθ ~ 1-2u, φ ~ 2π*u, pdf(w) = 1/4π
inline R3 sampleUnitSphereUniform(const R2 &U) {
  const R1 cosp = cos(TWO_PI * U.x);
  const R1 sinp = sqrt(1 - cosp * cosp);
  const R1 cosu = 1 - 2 * U.y;
  const R1 sinu = sqrt(1 - cosu * cosu);
  return {cosp * sinu, sinp * sinu, cosu};
}
constexpr R1 pdfUnitSphereUniform() { return INV_4PI; }

inline auto &sampleS2 = sampleUnitSphereUniform;
inline auto &pdfS2    = pdfUnitSphereUniform;

/// @brief cosine weighted unit hemisphere sampling
/// @details
/// f(X) = C cosθ
/// f(X)dX = f(φ,θ)dU -> |dX/dU| = sinθ -> f(φ,θ) = Csinθcosθ
/// int_0^π/2 int_0^2π C f(φ,θ)cosθ = 1 -> C = 1/π
/// f(θ) = int_0^2π f(φ,θ) dφ = sinθcosθ, f(φ) = f(φ,θ)/f(θ) = 1/2π
/// F(θ) = (sinθ)^2, F(φ) = φ/2π
/// sinθ ~ sqrt(u), φ ~ 2π*u, pdf(w) = cosθ/π
inline R3 sampleUnitHemisphereCosine(const R2 &U) {
  const R1 cosp = cos(TWO_PI * U.x);
  const R1 sinp = sqrt(1 - cosp * cosp);
  const R1 cosu = sqrt(1 - U.y);
  const R1 sinu = sqrt(U.y);
  return {cosp * sinu, sinp * sinu, cosu};
}
inline R1 pdfUnitHemisphereCosine(R1 cosu) { return cosu > 0 ? cosu * INV_PI : 0; }

} // namespace eos
