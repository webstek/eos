// *********************************************************************************************
/// @file bxdfs.hpp
/// @version 0.12
/// @date 2026-11-18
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

#include <array>
#include <concepts>
#include <stdexcept>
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

  LambertianBRDF() = default;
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
static_assert(BxDFInterface<LambertianBRDF>, "BxDF interface not met");

/// @brief delta reflection
class DeltaBRDF {
  Attenuation k_s;

public:
  bool delta = true;
  R1   ior_i, ior_t; // only to satisfy interface

  DeltaBRDF() = default;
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
static_assert(BxDFInterface<DeltaBRDF>, "BxDF interface not met");

/// @brief delta dielectric bsdf
class DeltaDielectricBSDF {
public:
  bool delta = true;
  R1   ior_i;
  R1   ior_t;

  DeltaDielectricBSDF() = default;
  DeltaDielectricBSDF(R1 _ior_i, R1 _ior_t) : ior_i(_ior_i), ior_t(_ior_t) {}

  inline Attenuation f(const Vec3 &w_i, const Vec3 &w_o) const { return 0; }
  inline R1 pdfDir(const Vec3 &w_samp, const Vec3 &w_cond, TransportType transport) const {
    return 0;
  }
  Option<BxDFSample> sampleDir(
    const Vec3 &w, R1 U_lobe, const R2 &U_dir, TransportType transport) const;
};
static_assert(BxDFInterface<DeltaDielectricBSDF>, "BxDF interface not met");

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
  R1   ior_i, ior_t;

  DielectricBSDF() = default;
  DielectricBSDF(const R2 &_alpha, R1 _ior_ext, R1 _ior_int, bool exiting)
      : ggx(_alpha), ior_ext(_ior_ext), ior_int(_ior_int), ior_i(exiting ? _ior_int : _ior_ext),
        ior_t(exiting ? _ior_ext : _ior_int) {}

  Attenuation f(const Vec3 &w_i, const Vec3 &w_o) const;
  R1          pdfDir(const Vec3 &w_samp, const Vec3 &w_cond, TransportType transport) const;
  Option<BxDFSample> sampleDir(
    const Vec3 &w, R1 U_lobe, const R2 &U_dir, TransportType transport) const;
};
static_assert(BxDFInterface<DielectricBSDF>, "BxDF interface not met");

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

  ConductorBRDF() = default;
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
static_assert(BxDFInterface<ConductorBRDF>, "BxDF interface not met");

/// @brief Blinn-based cosine lobe dielectric coated diffuse BRDF
class CoatedDiffuseBRDF {
  Attenuation k_d; ///< diffuse albeda
  R1          n;   ///< cosine lobe power (glossiness)
  R1          eta; ///< relative ior of coating

  inline Attenuation f_diffuse(R1 F) const { return k_d * INV_PI * sqr(1 - F); }

  inline Attenuation f_specular(R1 F, R1 cos_hn) const {
    return F * (n + 2) * std::pow(cos_hn, n) * INV_2PI;
  }

public:
  bool delta = false;
  R1   ior_i, ior_t; // only to satisfy interface

  CoatedDiffuseBRDF(const Attenuation &_k_d, R1 _n, R1 _eta) : k_d(_k_d), n(_n), eta(_eta) {}

  /// @section BxDF interface functions
  inline Attenuation f(const Vec3 &w_i, const Vec3 &w_o) const {
    if (w_i.z <= 0 || w_o.z <= 0) { return 0; }
    const Vec3 w_h    = (w_i + w_o).normalized();
    const R1   cos_ih = w_i % w_h;
    const R1   F      = dielectricFr(cos_ih, 1, eta);
    return f_diffuse(F) + f_specular(F, w_h.z);
  }
  inline R1 pdfDir(const Vec3 &w_samp, const Vec3 &w_cond, TransportType transport) const {
    if (w_samp.z <= 0 || w_cond.z <= 0) { return 0; }
    const Vec3 w_h      = (w_samp + w_cond).normalized();
    const R1   cos_ih   = w_samp % w_h;
    const R1   pdf_spec = pdfUnitHemisphereCosinePower(w_h.z, n) * 0.25 / cos_ih;
    const R1   pdf_diff = pdfUnitHemisphereCosine(w_samp.z);
    const R1   p_spec   = dielectricFr(w_cond.z, 1, eta);
    return p_spec * pdf_spec + (1 - p_spec) * pdf_diff;
  }
  inline Option<BxDFSample> sampleDir(
    const Vec3 &w, R1 U_lobe, const R2 &U_dir, TransportType transport) const {
    if (w.z <= 0) { return {}; } // no reflection off of underside
    const R1 F = dielectricFr(w.z, 1, eta);
    Vec3     w_samp;
    if (U_lobe < F) { // specular lobe
      const Vec3 h = sampleUnitHemisphereCosinePower(n, U_dir);
      w_samp       = reflect(w, h);
      if (w_samp.z <= 0) { return {}; }
    } else { // diffuse lobe
      w_samp = sampleUnitHemisphereCosine(U_dir);
    }
    const Attenuation f_samp   = f(w, w_samp);
    const R1          pdf_samp = pdfDir(w_samp, w, transport);
    const R1          cos_i    = transport == TransportType::RADIANCE ? w_samp.z : w.z;
    const Attenuation weight   = f_samp * cos_i / pdf_samp;
    return BxDFSample{pdf_samp, w_samp, f_samp, weight, false};
  }
};
static_assert(BxDFInterface<CoatedDiffuseBRDF>, "BxDF interface not met");

// *************************************************************
/// @section BxDFInterface implementation interlude

template <BxDFInterface... Ts> using BxDFVariant = std::variant<Ts...>;

/// @brief variant of individual, non-mixture BxDFs
using SingleBxDF = BxDFVariant<LambertianBRDF, DeltaBRDF, DeltaDielectricBSDF, DielectricBSDF,
  ConductorBRDF, CoatedDiffuseBRDF>;

namespace bxdf {

/// @brief bxdf delta distribution query
template <BxDFInterface... Ts> inline bool isDelta(const BxDFVariant<Ts...> &bxdf) {
  return std::visit([](const auto &b) { return b.delta; }, bxdf);
}

/// @brief ratio of eta_t/eta_i
/// @warning only use on transmission bxdfs
template <BxDFInterface... Ts> inline R1 invEta(const BxDFVariant<Ts...> &bxdf) {
  return std::visit([](const auto &b) { return b.ior_t / b.ior_i; }, bxdf);
}

/// @brief bxdf evaluation
template <BxDFInterface... Ts>
inline Attenuation f(const BxDFVariant<Ts...> &bxdf, const Vec3 &w_i, const Vec3 &w_o) {
  return std::visit([&](const auto &b) { return b.f(w_i, w_o); }, bxdf);
}

/// @brief bxdf direction sampling
template <BxDFInterface... Ts>
inline Option<BxDFSample> sampleDir(const BxDFVariant<Ts...> &bxdf, const Vec3 &w, R1 U_lobe,
  const R2 &U_dir, TransportType transport = TransportType::RADIANCE) {
  return std::visit(
    [&](const auto &b) { return b.sampleDir(w, U_lobe, U_dir, transport); }, bxdf);
}

/// @brief bxdf direction sampling solid-angle pdf
template <BxDFInterface... Ts>
inline R1 pdfDir(const BxDFVariant<Ts...> &bxdf, const Vec3 &w_samp, const Vec3 &w_cond,
  TransportType transport = TransportType::RADIANCE) {
  return std::visit([&](const auto &b) { return b.pdfDir(w_samp, w_cond, transport); }, bxdf);
}

} // namespace bxdf

// *************************************************************
/// @section combination BxDFs

/// TODO: Layered BxDf

/// @brief Mixture BxDF
class MixtureBxDF {
public:
  static constexpr u32 MAX_BXDFS = 8;

private:
  std::array<SingleBxDF, MAX_BXDFS> bxdfs;
  std::array<R1, MAX_BXDFS>         weights;
  u32                               count;
  R1                                inv_count;

public:
  bool delta = true;
  R1   ior_i, ior_t;

  MixtureBxDF(const std::array<SingleBxDF, MAX_BXDFS> &_bxdfs,
    const std::array<R1, MAX_BXDFS> &_weights, u8 _count, R1 _ior_i, R1 _ior_t)
      : bxdfs(std::move(_bxdfs)), weights(std::move(_weights)), count(_count), ior_i(_ior_i),
        ior_t(_ior_t) {
    if (count == 0 || count > MAX_BXDFS) {
      throw std::invalid_argument("mixture must contain between 1 and MAX_BXDFS");
    }
    inv_count = 1 / static_cast<R1>(count);
    for (u8 i = 0; i < count; i++) { delta &= bxdf::isDelta(bxdfs[i]); }
  }

  inline Attenuation f(const Vec3 &w_i, const Vec3 &w_o) const {
    Attenuation f_tot = 0;
    for (u8 i = 0; i < count; i++) { f_tot += weights[i] * bxdf::f(bxdfs[i], w_i, w_o); }
    return f_tot;
  }
  inline R1 pdfDir(const Vec3 &w_samp, const Vec3 &w_cond, TransportType transport) const {
    R1 pdf_tot = 0;
    for (u8 i = 0; i < count; i++) {
      pdf_tot += weights[i] * bxdf::pdfDir(bxdfs[i], w_samp, w_cond, transport);
    }
    return pdf_tot;
  }
  inline Option<BxDFSample> sampleDir(
    const Vec3 &w, R1 U_mat, const R2 &U_dir, TransportType transport) const {
    u8 i = 0;
    while (i < count && U_mat >= weights[i]) { // choose a lobe
      U_mat -= weights[i];
      i++;
    }
    if (i == count) { return {}; } // failed to pick bxdf

    R1                U_lobe = U_mat / weights[i]; // rescale to lobe probability
    const SingleBxDF &bxdf   = bxdfs[i];
    auto              sample = bxdf::sampleDir(bxdf, w, U_lobe, U_dir, transport);
    if (!sample) { return {}; }
    if (!bxdf::isDelta(bxdf)) { // non-delta sampled, evaluate full mixture
      const Vec3 w_i = transport == TransportType::RADIANCE ? sample->w : w;
      const Vec3 w_o = transport == TransportType::RADIANCE ? w : sample->w;
      sample->pdf    = pdfDir(sample->w, w, transport);
      sample->f      = f(w_i, w_o);
      sample->weight = sample->f * abs(w_i.z) / sample->pdf;
    } else { // delta lobe, account for bxdf mixture
      sample->pdf *= weights[i];
      sample->weight *= 1 / weights[i];
    }
    return sample;
  }
};
static_assert(BxDFInterface<MixtureBxDF>, "BxDF interface not met");

// *********************************************************************************************
/// @section BxDF interface implementation

/// @brief variant including all implemented BxDFs
using BxDF = BxDFVariant<LambertianBRDF, DeltaBRDF, DeltaDielectricBSDF, DielectricBSDF,
  ConductorBRDF, CoatedDiffuseBRDF, MixtureBxDF>;

} // namespace eos
