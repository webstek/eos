// *********************************************************************************************
/// @file sampling.hpp
/// @version 0.12
/// @date 2026-11-27
/// @author Kyle Webster
/// @brief Sampling routines
// *************************
#pragma once

#include "base/numeric.hpp"
#include "base/spatial.hpp"

#include <array>

namespace eos {

// *********************************************************************************************
/// @section discrete distribution sampling

/// @brief samples one of n discrete outcomes with probabilities p_i
/// @warning sum of all probabilities should be 1
template <u32 n> inline u32 samplePMF(const std::array<R1, n> p, R1 u) {
  R1 cdf = 0;
  for (u32 i = 0; i < n; i++) {
    cdf += p[i];
    if (u < cdf) return i;
  }
  return n - 1;
}

// *********************************************************************************************
/// @section continuous distribution sampling

/// @brief samples an exponential distribution
/// @details
/// f(x) = a*exp(-ax)
/// F(x) = 1 - exp(-ax)
/// x ~ -ln(1-u)/a, pdf(x) = a*exp(-ax)
inline R1 sampleExponential(R1 a, R1 u) { return a == 0 ? R1_SUP : -std::log(1 - u) / a; }
inline R1 pdfExponential(R1 a, R1 x) { return a * std::exp(-a * x); }

/// @brief equiangular sample along a ray w.r.t. a point on a light
/// @details
/// from a distance D, samples a distance from the center-point with theta in [theta_a,theta_b]
inline R1 sampleEquiangular(R1 D, R1 theta_a, R1 theta_b, R1 u) {
  return D * tan((1 - u) * theta_a + u * theta_b);
}
inline R1 pdfEquiangular(R1 D, R1 theta_a, R1 theta_b, R1 t) {
  return D / ((theta_b - theta_a) * (sqr(D) + sqr(t)));
}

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
  const R1 sinp = sin(TWO_PI * U.x);
  const R1 cosu = 1 - 2 * U.y;
  const R1 sinu = sqrt(1 - cosu * cosu);
  return {cosp * sinu, sinp * sinu, cosu};
}
constexpr R1 pdfUnitSphereUniform() { return INV_4PI; }
inline auto &sampleS2 = sampleUnitSphereUniform;
inline auto &pdfS2    = pdfUnitSphereUniform;

/// @brief uniform unit hemisphere sampling
inline R3 sampleUnitHemisphereUniform(const R2 &U) {
  const R1 cosp = cos(TWO_PI * U.x);
  const R1 sinp = sin(TWO_PI * U.x);
  const R1 cosu = 1 - U.y;
  const R1 sinu = sqrt(1 - sqr(cosu));
  return {cosp * sinu, sinp * sinu, cosu};
}
constexpr R1 pdfUnitHemisphereUniform() { return INV_2PI; }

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
  const R1 sinp = sin(TWO_PI * U.x);
  const R1 cosu = sqrt(1 - U.y);
  const R1 sinu = sqrt(U.y);
  return {cosp * sinu, sinp * sinu, cosu};
}
constexpr R1 pdfUnitHemisphereCosine(R1 cosu) { return cosu > 0 ? cosu * INV_PI : 0; }

/// @brief cosine power hemisphere sampling
/// @details
/// f(X) = C cos^n(θ)
/// f(X)dX = f(φ,θ)dU -> |dX/dU| = sinθ -> f(φ,θ) = Csinθcos^n(θ)
/// int_0^π/2 int_0^2π C f(φ,θ)cosθ = 1 -> C = (n+2)/2π
/// f(θ) = int_0^2π f(φ,θ) dφ = (n+2)sinθcos^(n+1)(θ), f(φ) = f(φ,θ)/f(θ) = 1/2π
/// F(θ) = 1-cos^(n+2)(θ), F(φ) = φ/2π
/// cosθ ~ (1-u)^(1/(n+2)), φ ~ 2π*u, pdf(w) = (n+2)cos^n(θ)/2π
inline R3 sampleUnitHemisphereCosinePower(R1 n, const R2 &U) {
  const R1 cosp = cos(TWO_PI * U.x);
  const R1 sinp = sin(TWO_PI * U.x);
  const R1 cosu = pow(1 - U.y, 1 / (n + 2));
  const R1 sinu = sqrt(1 - cosu * cosu);
  return {cosp * sinu, sinp * sinu, cosu};
}
constexpr R1 pdfUnitHemisphereCosinePower(R1 cos_h, R1 n) {
  return cos_h > 0 ? (n + 2) * pow(cos_h, n + 1) * INV_2PI : 0;
}

// *********************************************************************************************
/// @section multiple importance sampling utilities

/// @brief MIS weight w_f for combining estimators f and g
/// @warning both pdf_f and pdf_g CANNOT be 0, neither should be though
constexpr R1 powerHeuristic(u32 nf, R1 pdf_f, u32 ng, R1 pdf_g) {
  const R1 sqr_f = static_cast<R1>(nf * nf) * pdf_f * pdf_f;
  const R1 sqr_g = static_cast<R1>(ng * ng) * pdf_g * pdf_g;
  return sqr_f / (sqr_f + sqr_g);
}

} // namespace eos
