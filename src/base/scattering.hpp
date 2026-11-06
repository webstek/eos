// *********************************************************************************************
/// @file scattering.hpp
/// @version 0.2
/// @date 2026-08-15
/// @author Kyle Webster
/// @brief Scattering routines
// ***************************
#pragma once

#include "base/numeric.hpp"
#include "base/spatial.hpp"
#include "base/utils.hpp"

namespace eos {

// *********************************************************************************************
/// @section specular scattering

/// @brief refraction in tangent-space
/// @details
/// normal on same side as w_i
/// n_i sinθ_i = n_t sinθ_t => sinθ_t = ηsinθ_i, η=n_i/n_t
inline Option<Vec3> refract(const Vec3 &w_i, R1 ior_i, R1 ior_t) {
  R1 cosu_i  = abs(w_i.z);
  R1 sin2u_i = 1 - sqr(cosu_i);
  R1 eta     = ior_i / ior_t;
  R1 sin2u_t = sqr(eta) * sin2u_i;
  if (sin2u_t > 1.0) { return {}; } // total internal reflection

  R1   cosu_t = sqrt(max(0, 1 - sin2u_t));
  Vec3 w_t    = {-eta * w_i.x, -eta * w_i.y, -sign(w_i.z) * cosu_t};
  return {w_t.normalized()};
}

/// @brief dielectric fresnel equations
/// @returns unpolarized dielectric (real ior) reflectance coefficient
/// @details
/// n_i sinθ_i = n_t sinθ_t => sinθ_t = ηsinθ_i, η=n_i/n_t
/// r_s = ηcosθ_i-cosθ_t / ηcosθ_i+cosθ_t
/// r_p = cosθ_i-ηcosθ_t / cosθ_i+ηcosθ_t
/// R = (r_s^2+r_p^2)/2
inline R1 dielectricFr(R1 cosu_i, R1 ior_i, R1 ior_t) {
  R1 sin2u_i = 1 - sqr(cosu_i);
  R1 eta     = ior_i / ior_t;
  R1 sin2u_t = sqr(eta) * sin2u_i;
  if (sin2u_t > 1.0) { return 1.0; } // total internal reflection

  R1 cosu_t = sqrt(max(0, 1 - sin2u_t));
  R1 r_s    = (eta * cosu_i - cosu_t) / (eta * cosu_i + cosu_t);
  R1 r_p    = (cosu_i - eta * cosu_t) / (cosu_i + eta * cosu_t);
  return (sqr(r_s) + sqr(r_p)) * 0.5;
}

} // namespace eos
