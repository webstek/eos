// *********************************************************************************************
/// @file bxdfs.hpp
/// @version 0.3
/// @date 2026-07-28
/// @author Kyle Webster
/// @brief BxDF interface and definitions
// **************************************
#pragma once

#include "base/numeric.hpp"
#include "base/spatial.hpp"
#include "base/transport.hpp"
#include "base/utils.hpp"

namespace eos {

/// @brief bxdf sample context
struct BxDFSampleCtx {
  Vec3 w;   ///< tangent-space conditioning direction
  Nrm3 n_s; ///< tangent-space shading normal - should be in upper hemisphere
};

/// @brief bxdf sample information
struct BxDFSample {
  R1          pdf; ///< solid angle measure pdf of w
  Vec3        w;   ///< direction sampled
  Attenuation f;   ///< bxdf evaluated for sample
};

class BxDF {
protected:
  bool delta_distrib;

public:
  virtual ~BxDF() = default;

  /// @brief attenuation defined by local-space w_i to w_o
  virtual Attenuation        f(const Vec3 &w_i, const Vec3 &w_o) const = 0;
  /// @brief direction sample conditioned on w
  virtual Option<BxDFSample> sampleDir(const BxDFSampleCtx &ctx, const R2 &U) const = 0;
  /// @brief solid angle measure direction sampling pdf evaluation
  virtual R1                 pdfDir(const BxDFSampleCtx &ctx) const = 0;
};

class Lambertian : public BxDF {
  Attenuation k_d;

public:
  inline Attenuation f(const Vec3 &w_i, const Vec3 &w_o) const override { return INV_PI * k_d; }

  /// @details
  /// samples the same hemisphere ctx.w is in if n_s is in the correct hemisphere
  inline Option<BxDFSample> sampleDir(const BxDFSampleCtx &ctx, const R2 &U) const override {
    if (ctx.n_s.z < 0) return {};           // shading normal is inconsistent - no sample
    Vec3 w = sampleUnitHemisphereCosine(U); // cosine weighted sampling
    if (ctx.w.z < 0) { w.z *= -1; }         // flip to same hemisphere as ctx.w
    return {pdfUnitHemisphereCosine(w), w, f(w, ctx.w)};
  };
  constexpr R1 pdfDir(const BxDFSampleCtx &ctx) const override {
    return pdfUnitHemisphereCosine(w);
  };
};

} // namespace eos
