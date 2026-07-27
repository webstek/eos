// *********************************************************************************************
/// @file lights.cpp
/// @version 0.1
/// @date 2026-07-26
/// @author Kyle Webster
/// @brief Light implementations
// *****************************

#include "core/lights.hpp"

namespace eos {

// *********************************************************************************************
/// @section point light implementation

Option<LightLiSample> PointLight::sampleLi(const LightSampleCtx &ctx, const R2 &xi) const {
  const Vec3 l = p - ctx.p;
  return {1.f, Li, l.normalized(), l.norm()}; // {pdf, Li, w_l, d}
}
R1 PointLight::pdfLi(const LightSampleCtx &ctx, const Vec3 &w_l) const { return R1(0); }

} // namespace eos