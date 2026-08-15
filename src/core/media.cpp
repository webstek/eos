// *********************************************************************************************
/// @file media.cpp
/// @version 0.5
/// @date 2026-08-15
/// @author Kyle Webster
/// @brief Medium implementations
// ******************************

#include "core/media.hpp"

namespace eos {

// *********************************************************************************************
/// @section NonScatteringMedium implementation

TransferSample NonScatteringMedium::sampleTransfer(
  const Ray &ray, R1 t_max, R1 U_component, R1 U_dist, R1 U_type) const {
  if (!sigma_a.nonzero()) { return {TransferType::EXITED, 1, 1}; } // check for no absorption

  // select channel to use
  const u32 i       = samplePMF<3>({1.f / 3, 1.f / 3, 1.f / 3}, U_component);
  const R1  sigma_i = sigma_a.component(i);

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

TransferSample HomogenousMedium::sampleTransfer(
  const Ray &ray, R1 t_max, R1 U_component, R1 U_dist, R1 U_type) const {
  if (!sigma_t.nonzero()) { return {TransferType::EXITED, 1, 1}; } // check for no attenuation

  // select channel to use
  const u32 i       = samplePMF<3>({1.f / 3, 1.f / 3, 1.f / 3}, U_component);
  const R1  sigma_i = sigma_t.component(i);

  // csd free path sample
  const R1 d = sampleExponential(sigma_i, U_dist);
  if (d >= t_max) { // check for exit and compute exit csd if so
    const Attenuation T_exit = exp(-sigma_t * t_max);
    const R3          pdf    = T_exit;
    return {TransferType::EXITED, T_exit, pdf};
  }

  const Attenuation Tr = exp(-sigma_t * d);
  // absorption/scattering choice
  const R1          p_absorb = sigma_a.component(i) / sigma_i;
  if (U_type < p_absorb) { // absorbed
    const R3 pdf = sigma_a * Tr * p_absorb;
    return {TransferType::ABSORBED, Tr, pdf, L_e, sigma_a};
  } else { // scattered
    const R1 p_scatter = 1 - p_absorb;
    const R3 pdf       = sigma_s * Tr * p_scatter;
    return {TransferType::SCATTERED, Tr, pdf, L_e, sigma_a, sigma_s, d, pf};
  }
}

} // namespace eos
