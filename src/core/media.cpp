// *********************************************************************************************
/// @file media.cpp
/// @version 0.1
/// @date 2026-08-07
/// @author Kyle Webster
/// @brief Medium implementations
// ******************************

#include "core/media.hpp"

namespace eos {

// *********************************************************************************************
/// @section NonScatteringMedium implementation

TransferSample NonScatteringMedium::sampleTransfer(const Ray &ray, R1 t_max, R1 U) const {
  if (!sigma_a.nonzero()) { return {TransferType::EXITED, 1, 1}; } // check for no absorption
  // sampling setup
  R1Sampler rng(hash(1e7 * U));

  /// TODO: refactor weighted channel selection into sampling file
  R1 r   = sigma_a.component(0);
  R1 g   = sigma_a.component(1);
  R1 b   = sigma_a.component(2);
  R1 tot = r + g + b;
  R3 w   = R3(r, g, b) / tot;

  // select channel to use
  u8 sigma_i;
  R1 U_channel = rng.R1();
  if (U_channel < w[2]) {
    sigma_i = b;
  } else if (U_channel < w[2] + w[1]) {
    sigma_i = g;
  } else {
    sigma_i = r;
  }

  Attenuation T_exit = exp(-sigma_a * t_max);

  // csd free path sample
  R1 d = sampleExponential(sigma_i, rng.R1());
  if (d >= t_max) { // check for exit and compute exit csd if so
    R1 exit_csd = w % T_exit.val.rgb;
    return {TransferType::EXITED, T_exit, exit_csd};
  }

  // absorbed
  Attenuation Tr  = exp(-sigma_a * d);
  R1 absorbed_csd = w % R3(pdfExponential(r, d), pdfExponential(g, d), pdfExponential(b, d));
  return {TransferType::ABSORBED, Tr, absorbed_csd, L_e, sigma_a};
}

// *********************************************************************************************
/// @section HomogenousMedium implementation

TransferSample HomogenousMedium::sampleTransfer(const Ray &ray, R1 t_max, R1 U) const {
  if (!sigma_t.nonzero()) { return {TransferType::EXITED, 1, 1}; } // check for no attenuation
  // sampling setup
  R1Sampler rng(hash(1e7 * U));

  /// TODO: refactor weighted channel selection into sampling file
  R1 r   = sigma_t.component(0);
  R1 g   = sigma_t.component(1);
  R1 b   = sigma_t.component(2);
  R1 tot = r + g + b;
  R3 w   = R3(r, g, b) / tot;

  // select channel to use
  u8 i;
  R1 sigma_i;
  R1 U_channel = rng.R1();
  if (U_channel < w[2]) {
    i       = 2;
    sigma_i = b;
  } else if (U_channel < w[2] + w[1]) {
    i       = 1;
    sigma_i = g;
  } else {
    i       = 0;
    sigma_i = r;
  }

  Attenuation T_exit = exp(-sigma_t * t_max);

  // csd free path sample
  R1 d = sampleExponential(sigma_i, rng.R1());
  if (d >= t_max) { // check for exit and compute exit csd if so
    R1 exit_csd = w % T_exit.val.rgb;
    return {TransferType::EXITED, T_exit, exit_csd};
  }

  Attenuation Tr    = exp(-sigma_a * d);
  R1          t_csd = w % R3(pdfExponential(r, d), pdfExponential(g, d), pdfExponential(b, d));

  // absorption/scattering choice
  R1 U_type   = rng.R1();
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
