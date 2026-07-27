// *********************************************************************************************
/// @file sampling.hpp
/// @version 0.4
/// @date 2026-07-26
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
/// r ~ R*sqrt(u), φ ~ 2π*u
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
/// f(θ) = int_0^2π f(π,θ) dφ = 0.5sinθ, f(φ) = f(φ,θ)/f(θ) = 1/2π
/// F(θ) = (1-cosθ)/2, F(φ) = φ/2π
/// cosθ ~ 1-2u, φ ~ 2π*u
inline R3 sampleUnitSphereUniform(const R2 &U) {
  const R1 cosp = cos(TWO_PI * U.x);
  const R1 sinp = sqrt(1 - cosp * cosp);
  const R1 cosu = 1 - 2 * U.y;
  const R1 sinu = sqrt(1 - cosu * cosu);
  return {cosp * sinu, sinp * sinu, cosu};
}
constexpr R1 pdfUnitSphereUniform() { return INV_4PI; }

inline constexpr auto &sampleS2 = sampleUnitSphereUniform;
inline constexpr auto &pdfS2    = pdfUnitSphereUniform;

} // namespace eos
