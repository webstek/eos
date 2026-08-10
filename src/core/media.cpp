// *********************************************************************************************
/// @file media.cpp
/// @version 0.2
/// @date 2026-08-10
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
  R3          w       = sigma_a / sigma_a.sum();
  u32         i       = samplePMF<3>({w[0], w[1], w[2]}, U_component);
  R1          sigma_i = sigma_a.component(i);
  Attenuation T_exit  = exp(-sigma_a * t_max);

  // csd free path sample
  R1 d = sampleExponential(sigma_i, U_dist);
  if (d >= t_max) { // check for exit and compute exit csd if so
    R1 exit_csd = w % T_exit;
    return {TransferType::EXITED, T_exit, exit_csd};
  }

  // absorbed
  Attenuation Tr           = exp(-sigma_a * d);
  R1          absorbed_csd = w % (sigma_a * Tr);
  return {TransferType::ABSORBED, Tr, absorbed_csd, L_e, sigma_a};
}

// *********************************************************************************************
/// @section HomogenousMedium implementation

TransferSample HomogenousMedium::sampleTransfer(
    const Ray &ray, R1 t_max, R1 U_component, R1 U_dist, R1 U_type) const {
  if (!sigma_t.nonzero()) { return {TransferType::EXITED, 1, 1}; } // check for no attenuation

  // select channel to use
  R3          w       = sigma_t / sigma_t.sum();
  u32         i       = samplePMF<3>({w[0], w[1], w[2]}, U_component);
  R1          sigma_i = sigma_t.component(i);
  Attenuation T_exit  = exp(-sigma_t * t_max);

  // csd free path sample
  R1 d = sampleExponential(sigma_i, U_dist);
  if (d >= t_max) { // check for exit and compute exit csd if so
    R1 exit_csd = w % T_exit;
    return {TransferType::EXITED, T_exit, exit_csd};
  }

  Attenuation Tr    = exp(-sigma_t * d);
  R1          t_csd = w % (sigma_t * Tr);

  // absorption/scattering choice
  R1 p_absorb = sigma_a.component(i) / sigma_i;
  if (U_type < p_absorb) { // absorbed
    R1 absorbed_csd = t_csd * p_absorb;
    return {TransferType::ABSORBED, Tr, absorbed_csd, L_e, sigma_a};
  } else { // scattered
    R1 scattered_csd = t_csd * (1 - p_absorb);
    return {TransferType::SCATTERED, Tr, scattered_csd, 0, 0, sigma_s, d, pf};
  }
}

} // namespace eos
