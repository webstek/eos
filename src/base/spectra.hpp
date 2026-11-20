// *********************************************************************************************
/// @file spectra.hpp
/// @version 0.1
/// @date 2026-11-19
/// @author Kyle Webster
/// @brief Spectral utilities
// **************************
#pragma once

#include "base/numeric.hpp"
#include "base/transport.hpp"

#include <algorithm>
#include <array>

namespace eos {

// *********************************************************************************************
/// @section CIE standard observer curves
/// @details
/// adapted from Simple Analytic Approximations to the CIE XYZ Color Matching Functions
/// (Wyman, Sloan, Shirley 2013) https://jcgt.org/published/0002/02/01/paper.pdf

constexpr float xFit_1931(float lambda) {
  float t1 = (lambda - 442.0f) * ((lambda < 442.0f) ? 0.0624f : 0.0374f);
  float t2 = (lambda - 599.8f) * ((lambda < 599.8f) ? 0.0264f : 0.0323f);
  float t3 = (lambda - 501.1f) * ((lambda < 501.1f) ? 0.0490f : 0.0382f);
  return 0.362f * expf(-0.5f * t1 * t1) + 1.056f * expf(-0.5f * t2 * t2) -
         0.065f * expf(-0.5f * t3 * t3);
}
constexpr float yFit_1931(float lambda) {
  float t1 = (lambda - 568.8f) * ((lambda < 568.8f) ? 0.0213f : 0.0247f);
  float t2 = (lambda - 530.9f) * ((lambda < 530.9f) ? 0.0613f : 0.0322f);
  return 0.821f * expf(-0.5f * t1 * t1) + 0.286f * expf(-0.5f * t2 * t2);
}
constexpr float zFit_1931(float lambda) {
  float t1 = (lambda - 437.0f) * ((lambda < 437.0f) ? 0.0845f : 0.0278f);
  float t2 = (lambda - 459.0f) * ((lambda < 459.0f) ? 0.0385f : 0.0725f);
  return 1.217f * expf(-0.5f * t1 * t1) + 0.681f * expf(-0.5f * t2 * t2);
}

constexpr float r_cmf_normalization = 1.f / 128.16704f;
constexpr float g_cmf_normalization = 1.f / 101.63222f;
constexpr float b_cmf_normalization = 1.f / 97.03692f;

inline Attenuation cie1931NormalizedCMF(R1 lambda) {
  return xyz2RGBf({xFit_1931(lambda), yFit_1931(lambda), zFit_1931(lambda)}) *
         R3{r_cmf_normalization, g_cmf_normalization, b_cmf_normalization};
}

// *********************************************************************************************
/// @section spectra sampling

/// @brief returns a wavelength between 380nm and 780nm
constexpr R1 sampleVisibleSpectrum(R1 U) { return 380.f + U * 400.f; }
constexpr R1 pdfSampleVisibleSpectrum() { return 1.f / 400; }

/// @brief CMF importance sampling
template <u16 BINS> struct CMFImportanceSampler {
  static_assert(BINS > 0);

  std::array<f64, BINS + 1> cdf{};
  f64                       dLmda = 400.0 / BINS;

  CMFImportanceSampler() {
    for (u16 i = 0; i < BINS; i++) {
      const R1 lmda = 380.0 + (f64(i) + 0.5) * dLmda;
      cdf[i + 1]    = cdf[i] + cie1931NormalizedCMF(lmda).val.rgb.norm();
    }
    const f64 total = cdf[BINS];
    for (f64 &value : cdf) { value /= total; }
  }

  R1 sample(R1 U) const {
    const auto i      = std::upper_bound(cdf.begin(), cdf.end(), f64(U)) - cdf.begin() - 1;
    const f64  offset = (f64(U) - cdf[i]) / (cdf[i + 1] - cdf[i]);
    return std::min(R1(380.0 + (f64(i) + offset) * dLmda), std::nextafter(780.f, 380.f));
  }
  constexpr R1 pdf(R1 lmda) const {
    if (lmda < 380 || lmda >= 780) { return 0.f; }
    const u16 bin = static_cast<u16>((f64(lmda) - 380.0) / dLmda);
    return (cdf[bin + 1] - cdf[bin]) / dLmda;
  }
};
inline const CMFImportanceSampler<200> cmf{};

} // namespace eos