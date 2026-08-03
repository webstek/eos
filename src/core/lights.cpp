// *********************************************************************************************
/// @file lights.cpp
/// @version 0.3
/// @date 2026-08-03
/// @author Kyle Webster
/// @brief Light implementations
// *****************************

#include "core/lights.hpp"

namespace eos {

// *********************************************************************************************
/// @section sampleLi implementations

Option<LightLiSample> PointLight::sampleLi(const LightSampleCtx &ctx, const R2 &U) const {
  const Vec3 l  = p - ctx.p;
  R1         d2 = l.normSquared();
  return {1.f, L_e / d2, l.normalized(), sqrt(d2)}; // {pdf, Li, w_l, d}
}

Option<LightLiSample> BackgroundLight::sampleLi(const LightSampleCtx &ctx, const R2 &U) const {
  return {pdfS2(), L_e, sampleS2(U), R1_SUP};
}

} // namespace eos