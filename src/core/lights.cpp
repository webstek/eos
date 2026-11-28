// *********************************************************************************************
/// @file lights.cpp
/// @version 0.3
/// @date 2026-08-28
/// @author Kyle Webster
/// @brief Light implementations
// *****************************

#include "core/lights.hpp"

namespace eos {

// *********************************************************************************************
/// @section area light implementation

Option<LightLiSample> AreaLight::sampleLi(const LightSampleCtx &ctx, const R2 &U) const {
  assert((geom != nullptr) && "geom must be non-null");
  const auto p_sample =
    geom->sampleVisibleSurface(transform.inversePnt(ctx.p), U); // local area-measure pdf of p
  if (!p_sample) { return {}; }
  if (!two_sided && p_sample->cosine < 0) { return {}; }
  const Vec3 l         = transform.forwardPnt(p_sample->p) - ctx.p;
  const Vec3 u_l       = l.normalized();
  const R1   l2        = l.normSquared();
  const R1   pdf_denom = abs(transform.det() * transform.forwardNrm(p_sample->n) % u_l);
  if (pdf_denom < R1_EPS) { return {}; } // zero measure sample
  const R1       pdf      = p_sample->pdf * l2 / pdf_denom;
  const Radiance emission = L_e * dirAttenuation(abs(p_sample->cosine));
  return {pdf, emission, u_l, l.norm()};
}

R1 AreaLight::pdfLi(const LightSampleCtx &ctx, const Vec3 &u_l) const {
  assert((geom != nullptr) && "geom must be non-null");
  const Pnt3 x    = transform.inversePnt(ctx.p);
  const Vec3 w_l  = transform.inverseVec(u_l);
  const auto intr = geom->intersect(Ray(x, w_l));
  if (!intr) { return 0; }
  if (!two_sided && intr->backface) { return 0; }
  const R1 pdf_A     = geom->pdfVisibleSurface(x, w_l);
  const R1 pdf_denom = abs(transform.det() * transform.forwardNrm(intr->n) % u_l);
  if (pdf_denom < R1_EPS) { return 0; } // zero measure sample is never returned
  return pdf_A * sqr(intr->t) / pdf_denom;
}

} // namespace eos
