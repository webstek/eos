// *********************************************************************************************
/// @file media.cpp
/// @version 0.7
/// @date 2026-08-20
/// @author Kyle Webster
/// @brief Medium implementations
// ******************************

#include "core/media.hpp"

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

} // namespace eos
