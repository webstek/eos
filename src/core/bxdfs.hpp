// *********************************************************************************************
/// @file bxdfs.hpp
/// @version 0.7
/// @date 2026-08-04
/// @author Kyle Webster
/// @brief BxDF interface and definitions
// **************************************
#pragma once

#include "base/numeric.hpp"
#include "base/sampling.hpp"
#include "base/spatial.hpp"
#include "base/transport.hpp"
#include "base/utils.hpp"

#include <concepts>
#include <variant>

namespace eos {

// *********************************************************************************************
/// @section bxdf structs

/// @brief bxdf sample context
/// @details
/// All bxdf samples use normal vector of +z
struct BxDFSampleCtx {
  Vec3 w; ///< tangent-space conditioning direction
};

/// @brief bxdf sample information
struct BxDFSample {
  R1          pdf; ///< solid angle measure pdf of w
  Vec3        w;   ///< direction sampled
  Attenuation f;   ///< bxdf evaluated for sample
};

// *********************************************************************************************
/// @section BxDF concept (interface definition)

template <typename T> concept BxDFInterface = requires(
    const T &bxdf, const Vec3 &wo, const Vec3 &wi, const BxDFSampleCtx &ctx, const R2 &U) {
  { bxdf.delta };
  { bxdf.f(wo, wi) } -> std::same_as<Attenuation>;                // BxDF value
  { bxdf.sampleDir(ctx, U) } -> std::same_as<Option<BxDFSample>>; // I.S. direction sample
  { bxdf.pdfDir(ctx, wi) } -> std::same_as<R1>;                   // solid-angle measure pdf
};

// *********************************************************************************************
/// @section BxDF definitions

/// @brief lambertian diffuse transmission
class LambertianBRDF {
  Attenuation k_d;

public:
  bool delta = false;

  LambertianBRDF(const Attenuation &k_d) : k_d(k_d) {}

  inline Attenuation f(const Vec3 &w_i, const Vec3 &w_o) const {
    return (w_i.z * w_o.z > 0) ? INV_PI * k_d : 0;
  }
  inline Option<BxDFSample> sampleDir(const BxDFSampleCtx &ctx, const R2 &U) const {
    Vec3 w   = sampleUnitHemisphereCosine(U); // cosine weighted sampling
    R1   pdf = pdfUnitHemisphereCosine(w.z);  // sample pdf
    return {pdf, w, INV_PI * k_d};
  };
  inline R1 pdfDir(const BxDFSampleCtx &ctx, const Vec3 &w) const {
    return pdfUnitHemisphereCosine(w.z);
  };
};

/// @brief lambertian diffuse transmission, no fresnel calculation
class LambertianBTDF {
  Attenuation k_t;

public:
  bool delta = false;

  LambertianBTDF(const Attenuation &k) : k_t(k) {}

  inline Attenuation f(const Vec3 &w_i, const Vec3 &w_o) const {
    return (w_i.z * w_o.z < 0) ? INV_PI * k_t : 0;
  }
  inline Option<BxDFSample> sampleDir(const BxDFSampleCtx &ctx, const R2 &U) const {
    Vec3 w   = sampleUnitHemisphereCosine(U);
    R1   pdf = pdfUnitHemisphereCosine(w.z);
    w.z *= -1; // flip to opposite hemisphere
    return {pdf, w, INV_PI * k_t};
  }
  inline R1 pdfDir(const BxDFSampleCtx &ctx, const Vec3 &w) const {
    return pdfUnitHemisphereCosine(-w.z);
  }
};

/// @brief delta reflection
class DeltaBRDF {
  Attenuation k_s;

public:
  bool delta = true;

  DeltaBRDF(const Attenuation &k) : k_s(k) {}

  inline Attenuation        f(const Vec3 &w_i, const Vec3 &w_o) const { return 0; }
  inline Option<BxDFSample> sampleDir(const BxDFSampleCtx &ctx, const R2 &U) const {
    Vec3 w   = {-ctx.w.x, -ctx.w.y, ctx.w.z};
    R1   pdf = 1;
    return {pdf, w, k_s / ctx.w.z};
  }
  inline R1 pdfDir(const BxDFSampleCtx &ctx, const Vec3 &w) const { return 0; }
};

// *********************************************************************************************
/// @section BxDF interface implementation

template <BxDFInterface... Ts> using BxDFVariant = std::variant<Ts...>;

/// @brief variant including all implemented BxDFs
using BxDF = BxDFVariant<LambertianBRDF, LambertianBTDF, DeltaBRDF>;
namespace bxdf {

/// @brief bxdf delta distribution query
/// @param bxdf bxdf to check
/// @return true if the bxdf is a delta distribution
inline bool isDelta(const BxDF &bxdf) {
  return std::visit([](const auto b) { return b.delta; }, bxdf);
}

/// @brief bxdf evaluation
/// @param bxdf bxdf implementation to evaluate
/// @param w_i local-space unit-vector of incoming direction
/// @param w_o local-space unit-vector of outgoing direction
/// @return bxdf attenuation (Radiance)
inline Attenuation f(const BxDF &bxdf, const Vec3 &w_i, const Vec3 &w_o) {
  return std::visit([&](const auto b) { return b.f(w_i, w_o); }, bxdf);
}

/// @brief bxdf direction sampling
/// @param bxdf bxdf implementation to sample
/// @param ctx bxdf sample context
/// @param U 2D uniform random sample
/// @return optional bxdf sample
inline Option<BxDFSample> sampleDir(const BxDF &bxdf, const BxDFSampleCtx &ctx, const R2 &U) {
  return std::visit([&](const auto b) { return b.sampleDir(ctx, U); }, bxdf);
}

/// @brief bxdf direction sampling solid-angle pdf
/// @param bxdf bxdf implementation to evaluate directional pdf of
/// @param ctx bxdf sample context
/// @param w local-space unit-vector of direction
/// @return solid-angle measure pdf
inline R1 pdfDir(const BxDF &bxdf, const BxDFSampleCtx &ctx, const Vec3 &w) {
  return std::visit([&](const auto b) { return b.pdfDir(ctx, w); }, bxdf);
}

} // namespace bxdf

} // namespace eos
