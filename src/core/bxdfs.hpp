// *********************************************************************************************
/// @file bxdfs.hpp
/// @version 0.8
/// @date 2026-08-05
/// @author Kyle Webster
/// @brief BxDF interface and definitions
// **************************************
#pragma once

#include "base/numeric.hpp"
#include "base/sampling.hpp"
#include "base/scattering.hpp"
#include "base/spatial.hpp"
#include "base/transport.hpp"
#include "base/utils.hpp"

#include <concepts>
#include <variant>

namespace eos {

// *********************************************************************************************
/// @section bxdf structs

/// @brief bxdf evaluation/sampling context
struct BxDFCtx {
  Vec3 w;     ///< tangent-space direction (used for conditioning in sampling)
  R1   ior_i; ///< index of refraction on w-hemisphere
  R1   ior_t; ///< index of refraction on other hemisphere
};

/// @brief bxdf sample information
struct BxDFSample {
  R1          pdf;          ///< solid angle measure pdf of w
  Vec3        w;            ///< direction sampled
  Attenuation f;            ///< bxdf evaluated for sample
  Attenuation weight;       ///< simplified f cosu / pdf
  bool        transmission; ///< true if sample is transmission
};

// *********************************************************************************************
/// @section BxDF concept (interface definition)

template <typename T> concept BxDFInterface = requires(const T &bxdf, const Vec3 &w_o,
    const Vec3 &w_i, R1 ior_i, R1 ior_t, const BxDFCtx &ctx, R1 U_lobe, const R2 &U_dir) {
  { bxdf.delta };
  { bxdf.f(w_o, w_i, ior_i, ior_t) } -> std::same_as<Attenuation>;            // BxDF value
  { bxdf.sampleDir(ctx, U_lobe, U_dir) } -> std::same_as<Option<BxDFSample>>; // w|ctx sampling
  { bxdf.pdfDir(ctx, w_i) } -> std::same_as<R1>; // solid-angle measure pdf
};

// *********************************************************************************************
/// @section BxDF definitions

/// @brief lambertian diffuse transmission
class LambertianBRDF {
  Attenuation k_d;

public:
  bool delta = false;

  LambertianBRDF(const Attenuation &k_d) : k_d(k_d) {}

  inline Attenuation f(const Vec3 &w_o, const Vec3 &w_i, R1 ior_i, R1 ior_t) const {
    return (w_i.z * w_o.z > 0) ? INV_PI * k_d : 0;
  }
  inline R1 pdfDir(const BxDFCtx &ctx, const Vec3 &w) const {
    return pdfUnitHemisphereCosine(w.z);
  };
  inline Option<BxDFSample> sampleDir(const BxDFCtx &ctx, R1 U_lobe, const R2 &U_dir) const {
    Vec3 w   = sampleUnitHemisphereCosine(U_dir); // cosine weighted sampling
    R1   pdf = pdfUnitHemisphereCosine(w.z);      // sample pdf
    return {pdf, w, INV_PI * k_d, k_d, false};
  };
};

/// @brief delta reflection
class DeltaBRDF {
  Attenuation k_s;

public:
  bool delta = true;

  DeltaBRDF(const Attenuation &k) : k_s(k) {}

  inline Attenuation f(const Vec3 &w_o, const Vec3 &w_i, R1 ior_i, R1 ior_t) const { return 0; }
  inline R1          pdfDir(const BxDFCtx &ctx, const Vec3 &w) const { return 0; }
  inline Option<BxDFSample> sampleDir(const BxDFCtx &ctx, R1 U_lobe, const R2 &U_dir) const {
    Vec3 w   = {-ctx.w.x, -ctx.w.y, ctx.w.z};
    R1   pdf = 1;
    return {pdf, w, k_s / ctx.w.z, k_s, false};
  }
};

/// @brief delta dielectric bsdf
class DeltaDielectricBSDF {
public:
  bool delta = true;

  DeltaDielectricBSDF() {}

  inline Attenuation f(const Vec3 &w_o, const Vec3 &w_i, R1 ior_i, R1 ior_t) const { return 0; }
  inline R1          pdfDir(const BxDFCtx &ctx, const Vec3 &w) const { return 0; }
  Option<BxDFSample> sampleDir(const BxDFCtx &ctx, R1 U_lobe, const R2 &U_dir) const;
};

// *********************************************************************************************
/// @section BxDF interface implementation

template <BxDFInterface... Ts> using BxDFVariant = std::variant<Ts...>;

/// @brief variant including all implemented BxDFs
using BxDF = BxDFVariant<LambertianBRDF, DeltaBRDF, DeltaDielectricBSDF>;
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
inline Attenuation f(const BxDF &bxdf, const BxDFCtx &ctx, const Vec3 &w_i) {
  return std::visit([&](const auto b) { return b.f(ctx.w, w_i, ctx.ior_i, ctx.ior_t); }, bxdf);
}

/// @brief bxdf direction sampling
/// @param bxdf bxdf implementation to sample
/// @param ctx bxdf sample context
/// @param U 2D uniform random sample
/// @return optional bxdf sample
inline Option<BxDFSample> sampleDir(
    const BxDF &bxdf, const BxDFCtx &ctx, R1 U_lobe, const R2 &U_dir) {
  return std::visit([&](const auto b) { return b.sampleDir(ctx, U_lobe, U_dir); }, bxdf);
}

/// @brief bxdf direction sampling solid-angle pdf
/// @param bxdf bxdf implementation to evaluate directional pdf of
/// @param ctx bxdf sample context
/// @param w local-space unit-vector of direction
/// @return solid-angle measure pdf
inline R1 pdfDir(const BxDF &bxdf, const BxDFCtx &ctx, const Vec3 &w) {
  return std::visit([&](const auto b) { return b.pdfDir(ctx, w); }, bxdf);
}

} // namespace bxdf

} // namespace eos
