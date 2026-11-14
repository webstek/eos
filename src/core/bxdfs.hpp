// *********************************************************************************************
/// @file bxdfs.hpp
/// @version 0.11
/// @date 2026-11-13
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
#include "data/energynormalization.hpp"

#include <concepts>
#include <variant>

namespace eos {

// *********************************************************************************************
/// @section bxdf structs

/// @brief bxdf sample information
struct BxDFSample {
  R1          pdf;          ///< solid angle measure pdf of w
  Vec3        w;            ///< direction sampled
  Attenuation f;            ///< bxdf evaluated for sample
  Attenuation weight;       ///< simplified f cosw / pdf
  bool        transmission; ///< true if sample is transmission
};

// *********************************************************************************************
/// @section BxDF concept (interface definition)

template <typename T> concept BxDFInterface =
  requires(const T &bxdf, const Vec3 &w, R1 U_lobe, const R2 &U_dir, TransportType transport) {
    { bxdf.delta };
    { bxdf.ior_i };
    { bxdf.ior_t };
    { bxdf.f(w, w) } -> std::same_as<Attenuation>;        // BxDF value
    { bxdf.pdfDir(w, w, transport) } -> std::same_as<R1>; // solid-angle measure pdf
    {
      bxdf.sampleDir(w, U_lobe, U_dir, transport)
    } -> std::same_as<Option<BxDFSample>>; // direction sampling
  };

// *********************************************************************************************
/// @section BxDF definitions

/// @brief lambertian diffuse transmission
class LambertianBRDF {
  Attenuation k_d;

public:
  bool delta = false;
  R1   ior_i, ior_t; /// to satisfy interface

  LambertianBRDF(const Attenuation &k_d) : k_d(k_d) {}

  inline Attenuation f(const Vec3 &w_i, const Vec3 &w_o) const {
    return (w_i.z * w_o.z > 0) ? INV_PI * k_d : 0;
  }
  inline R1 pdfDir(const Vec3 &w_samp, const Vec3 &w_cond, TransportType transport) const {
    return pdfUnitHemisphereCosine(w_samp.z);
  };
  inline Option<BxDFSample> sampleDir(
    const Vec3 &w, R1 U_lobe, const R2 &U_dir, TransportType transport) const {
    Vec3 w_f = sampleUnitHemisphereCosine(U_dir); // cosine weighted sampling
    R1   pdf = pdfUnitHemisphereCosine(w_f.z);    // sample pdf
    return {pdf, w_f, INV_PI * k_d, k_d, false};
  };
};
static_assert(BxDFInterface<LambertianBRDF>, "interface not met");

/// @brief delta reflection
class DeltaBRDF {
  Attenuation k_s;

public:
  bool delta = true;
  R1   ior_i, ior_t; // only to satisfy interface

  DeltaBRDF(const Attenuation &k) : k_s(k) {}

  inline Attenuation f(const Vec3 &w_i, const Vec3 &w_o) const { return 0; }
  inline R1 pdfDir(const Vec3 &w_samp, const Vec3 &w_cond, TransportType transport) const {
    return 0;
  }
  inline Option<BxDFSample> sampleDir(
    const Vec3 &w, R1 U_lobe, const R2 &U_dir, TransportType transport) const {
    Vec3 w_f = {-w.x, -w.y, w.z};
    R1   pdf = 1;
    return {pdf, w_f, k_s / w.z, k_s, false};
  }
};
static_assert(BxDFInterface<DeltaBRDF>, "interface not met");

/// @brief delta dielectric bsdf
class DeltaDielectricBSDF {
public:
  bool delta = true;
  R1   ior_i;
  R1   ior_t;

  DeltaDielectricBSDF(R1 _ior_i, R1 _ior_t) : ior_i(_ior_i), ior_t(_ior_t) {}

  inline Attenuation f(const Vec3 &w_i, const Vec3 &w_o) const { return 0; }
  inline R1 pdfDir(const Vec3 &w_samp, const Vec3 &w_cond, TransportType transport) const {
    return 0;
  }
  Option<BxDFSample> sampleDir(
    const Vec3 &w, R1 U_lobe, const R2 &U_dir, TransportType transport) const;
};
static_assert(BxDFInterface<DeltaDielectricBSDF>, "interface not met");

/// @brief Smith shadowing/masking Trowbridge-Reitz/GGX NDF microfacet dielectric
class DielectricBSDF {
  TrowbridgeReitzGGX ggx;     // GGX microfacet parameters
  R1                 ior_ext; // ior of the +z hemisphere
  R1                 ior_int; // ior of the -z hemisphere

  /// @brief ior of the medium w points into
  inline R1 ior(const Vec3 &w) const { return w.z > 0 ? ior_ext : ior_int; }
  /// @brief ior of the medium opposite to the one w points into
  inline R1 iorOpposite(const Vec3 &w) const { return w.z > 0 ? ior_int : ior_ext; }

  /// @brief energy normalization factor
  static inline R1 K(R1 E_ss) { return 1 / E_ss; }

public:
  bool delta = false;
  R1   ior_i;
  R1   ior_t;

  DielectricBSDF(const R2 &_alpha, R1 _ior_ext, R1 _ior_int, bool exiting)
      : ggx(_alpha), ior_ext(_ior_ext), ior_int(_ior_int), ior_i(exiting ? _ior_int : _ior_ext),
        ior_t(exiting ? _ior_ext : _ior_int) {}

  Attenuation f(const Vec3 &w_i, const Vec3 &w_o) const;
  R1          pdfDir(const Vec3 &w_samp, const Vec3 &w_cond, TransportType transport) const;
  Option<BxDFSample> sampleDir(
    const Vec3 &w, R1 U_lobe, const R2 &U_dir, TransportType transport) const;
};
static_assert(BxDFInterface<DielectricBSDF>, "interface not met");

/// @brief Smith shadowing/masking Trowbridge-Reitz/GGX NDF microfacet conductor
class ConductorBRDF {
  TrowbridgeReitzGGX ggx;
  Attenuation        F0;  /// reflectance at normal incidence
  Attenuation        eta; /// real ior
  Attenuation        k;   /// imaginary ior

  /// @subsection artist friendly metallic fresnel conversion
  /// @details https://jcgt.org/published/0003/04/03/paper.pdf

  // r = 1 makes the mapping singular (n, k -> inf/NaN), so keep r strictly below 1
  static inline Attenuation clampR(Attenuation r) {
    for (int c = 0; c < 3; ++c) { r[c] = clamp(R1(0), r[c], R1(0.9999)); }
    return r;
  }
  static inline Attenuation nFromParams(const Attenuation &r, const Attenuation &g) {
    return g * (1 - r) / (1 + r) + (1 - g) * (1 + r.sqrt()) / (1 - r.sqrt());
  }
  static inline Attenuation kFromParams(const Attenuation &r, const Attenuation &n) {
    return max(R3(0), ((r * (n + 1).sqr() - (n - 1).sqr()) / (1 - r)).val.rgb).sqrt();
  }
  /// @brief energy normalization coefficient
  static inline Attenuation K(R1 E_ss, const Attenuation &F_ms) {
    return 1 + F_ms * (1 - E_ss) / E_ss;
  }

public:
  bool delta = false;
  R1   ior_i, ior_t; // only to satisfy interface

  ConductorBRDF(const R2 &alpha, const Attenuation &_k_r, const Attenuation &_tint, R1 _ior_i)
      : ggx(alpha), F0(clampR(_k_r)) {
    const Attenuation n = nFromParams(F0, _tint);
    eta                 = n / _ior_i;
    k                   = kFromParams(F0, n) / _ior_i;
  }

  /// @section BxDF interface functions
  Attenuation f(const Vec3 &w_i, const Vec3 &w_o) const;
  R1          pdfDir(const Vec3 &w_samp, const Vec3 &w_cond, TransportType transport) const;
  Option<BxDFSample> sampleDir(
    const Vec3 &w, R1 U_lobe, const R2 &U_dir, TransportType transport) const;
};
static_assert(BxDFInterface<ConductorBRDF>, "interface not met");

// *********************************************************************************************
/// @section BxDF interface implementation

template <BxDFInterface... Ts> using BxDFVariant = std::variant<Ts...>;

/// @brief variant including all implemented BxDFs
using BxDF =
  BxDFVariant<LambertianBRDF, DeltaBRDF, DeltaDielectricBSDF, DielectricBSDF, ConductorBRDF>;
namespace bxdf {

/// @brief bxdf delta distribution query
inline bool isDelta(const BxDF &bxdf) {
  return std::visit([](const auto b) { return b.delta; }, bxdf);
}

/// @brief ratio of eta_t/eta_i
/// @warning only use on transmission bxdfs
inline R1 invEta(const BxDF &bxdf) {
  return std::visit([](const auto b) { return b.ior_t / b.ior_i; }, bxdf);
}

/// @brief bxdf evaluation
inline Attenuation f(const BxDF &bxdf, const Vec3 &w_i, const Vec3 &w_o) {
  return std::visit([&](const auto b) { return b.f(w_i, w_o); }, bxdf);
}

/// @brief bxdf direction sampling
inline Option<BxDFSample> sampleDir(const BxDF &bxdf, const Vec3 &w, R1 U_lobe, const R2 &U_dir,
  TransportType transport = TransportType::RADIANCE) {
  return std::visit(
    [&](const auto b) { return b.sampleDir(w, U_lobe, U_dir, transport); }, bxdf);
}

/// @brief bxdf direction sampling solid-angle pdf
inline R1 pdfDir(const BxDF &bxdf, const Vec3 &w_samp, const Vec3 &w_cond,
  TransportType transport = TransportType::RADIANCE) {
  return std::visit([&](const auto b) { return b.pdfDir(w_samp, w_cond, transport); }, bxdf);
}

} // namespace bxdf

} // namespace eos
