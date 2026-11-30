// *********************************************************************************************
/// @file scattering.hpp
/// @version 0.4
/// @date 2026-11-16
/// @author Kyle Webster
/// @brief Scattering routines
// ***************************
#pragma once

#include "base/numeric.hpp"
#include "base/spatial.hpp"
#include "base/transport.hpp"
#include "base/utils.hpp"

namespace eos {

// *********************************************************************************************
/// @section specular scattering

/// @brief reflection of a vector over another vector
/// @warning assumes u and r are unit vectors
inline Vec3 reflect(const Vec3 &u, const Vec3 &r) { return -u + 2 * (u % r) * r; }

/// @brief refraction in tangent-space
/// @details
/// normal on same side as w_i
/// n_i sinθ_i = n_t sinθ_t => sinθ_t = ηsinθ_i, η=n_i/n_t
inline Option<Vec3> refract(const Vec3 &w_i, R1 ior_i, R1 ior_t) {
  R1 cosu_i  = abs(w_i.z);
  R1 sin2u_i = 1 - sqr(cosu_i);
  R1 eta     = ior_i / ior_t;
  R1 sin2u_t = sqr(eta) * sin2u_i;
  if (sin2u_t > 1.0) { return {}; } // total internal reflection

  R1   cosu_t = sqrt(max(0, 1 - sin2u_t));
  Vec3 w_t    = {-eta * w_i.x, -eta * w_i.y, -sign(w_i.z) * cosu_t};
  return {w_t.normalized()};
}

/// @brief refraction of a vector over normal n
/// @warning assumes incident and normal vectors are normalized
inline Option<Vec3> refract(const Vec3 u_i, const Nrm3 &n, R1 ior_i, R1 ior_t) {
  const R1 eta     = ior_i / ior_t;
  const R1 cosu_i  = abs(u_i % n);
  const R1 sin2u_t = sqr(eta) * (1 - sqr(cosu_i));
  if (sin2u_t > 1.f) { return {}; } // TiR
  const R1   cosu_t = sqrt(max(0, 1.f - sin2u_t));
  const Vec3 u_t    = -eta * u_i + (eta * cosu_i - cosu_t) * n;
  return u_t.normalized();
}

// *********************************************************************************************
/// @section Fresnel equations

/// @brief dielectric fresnel equations
/// @returns unpolarized dielectric (real ior) reflectance coefficient
/// @details
/// n_i sinθ_i = n_t sinθ_t => sinθ_t = ηsinθ_i, η=n_i/n_t
/// r_s = ηcosθ_i-cosθ_t / ηcosθ_i+cosθ_t
/// r_p = cosθ_i-ηcosθ_t / cosθ_i+ηcosθ_t
/// R = (r_s^2+r_p^2)/2
inline R1 dielectricFr(R1 cosu_i, R1 ior_i, R1 ior_t) {
  R1 sin2u_i = 1 - sqr(cosu_i);
  R1 eta     = ior_i / ior_t;
  R1 sin2u_t = sqr(eta) * sin2u_i;
  if (sin2u_t > 1.0) { return 1.0; } // total internal reflection

  R1 cosu_t = sqrt(max(0, 1 - sin2u_t));
  R1 r_s    = (eta * cosu_i - cosu_t) / (eta * cosu_i + cosu_t);
  R1 r_p    = (cosu_i - eta * cosu_t) / (cosu_i + eta * cosu_t);
  return (sqr(r_s) + sqr(r_p)) * 0.5;
}

namespace {

/// @brief approximate perpendicular polarization conductor reflectance
/// @details
/// approximation from Pharr and Humphreys 2010 PBR book
constexpr R1 rPerp(R1 cosu, R1 eta, R1 k) {
  const R1 C = sqr(eta) + sqr(k) + sqr(cosu);
  return (C - 2 * eta * cosu) / (C + 2 * eta * cosu);
}

/// @brief approximate parallel polarization conductor reflectance
/// @details
/// approximation from Pharr and Humphreys 2010 PBR book
constexpr R1 rPara(R1 cosu, R1 eta, R1 k) {
  const R1 C = (sqr(eta) + sqr(k)) * sqr(cosu) + 1;
  return (C - 2 * eta * cosu) / (C + 2 * eta * cosu);
}

} // namespace

/// @brief conductor fresnel equations
constexpr R1 conductorFr(R1 cosu, R1 eta, R1 k) {
  return (rPerp(cosu, eta, k) + rPara(cosu, eta, k)) / 2;
}

inline Attenuation conductorFr(R1 cosu, const Attenuation &eta, const Attenuation &k) {
  return R3(conductorFr(cosu, eta[0], k[0]), conductorFr(cosu, eta[1], k[1]),
    conductorFr(cosu, eta[2], k[2]));
}

// *********************************************************************************************
/// @section microfacet models

/// @brief Trowbridge-Reitz/GGX microfacet functions
struct TrowbridgeReitzGGX {
  R2 alpha;

  /// @brief effective isotropic alpha
  constexpr R1 isoAlpha() const { return sqrt(alpha.x * alpha.y); }

  /// @brief normal distribution function
  constexpr R1 D(const Nrm3 &n) const {
    return INV_PI /
           (alpha.x * alpha.y * sqr(sqr(n.x / alpha.x) + sqr(n.y / alpha.y) + sqr(n.z)));
  }

  /// @brief smith masking auxiliary function
  constexpr R1 Lambda(const Vec3 &v) const {
    return (-1 + sqrt(1 + (sqr(alpha.x * v.x) + sqr(alpha.y * v.y)) / sqr(v.z))) / 2;
  }

  /// @brief Smith anisotropic shadowing/masking function
  constexpr R1 G1(const Vec3 &w, const Nrm3 &n) const { return 1 / (1 + Lambda(w)); }

  /// TODO: consider decorrelated shadowing-masking functions
  /// @brief shadowing-masking function
  constexpr R1 G2(const Vec3 &w_o, const Vec3 &w_i, const Nrm3 &n) const {
    return G1(w_i, n) * G1(w_o, n);
  }

  /// @brief Visible normal distribution function VNDF
  constexpr R1 VNDF(const Vec3 &v, const Nrm3 n) const {
    return G1(v, n) * max(0, n % v) * D(n) / abs(v.z);
  }

  /// @brief generates a normal with pdf VNDF(n|v)
  /// @details
  /// Adapted from Sampling the GGX Distribution of Visible Normals
  /// https://jcgt.org/published/0007/04/01/
  inline Nrm3 sampleVNDF(const Vec3 &v, R1 U_r, R1 U_phi) const {
    // get hemisphere basis
    const R1   sign_v   = sign(v.z);
    const Vec3 Vh       = sign_v * Vec3(alpha.x * v.x, alpha.y * v.y, v.z).normalized();
    const R1   Vh_xylen = sqr(Vh.x) + sqr(Vh.y);
    const Vec3 T1       = Vh_xylen > 0 ? Vec3(-Vh.y, Vh.x, 0).normalized() : Vec3(1, 0, 0);
    const Vec3 T2       = Vh ^ T1;

    // parameterize the projected areas
    const R1 r   = sqrt(U_r);
    const R1 phi = TWO_PI * U_phi;
    const R1 s   = (1 + Vh.z) / 2;
    const R1 t1  = r * cos(phi);
    const R1 t2  = (1.0 - s) * sqrt(1.0 - sqr(t1)) + s * r * sin(phi);

    // reproject onto hemisphere and transform normal back to ellipsoid
    const Vec3 Nh = t1 * T1 + t2 * T2 + sqrt(max(0.f, 1.f - sqr(t1) - sqr(t2))) * Vh;
    const Vec3 Ne = sign_v * Vec3(alpha.x * Nh.x, alpha.y * Nh.y, max(0.f, Nh.z)).normalized();
    return Ne;
  }
};

// *********************************************************************************************
/// @section phase functions

/// @brief Rayleigh phase function for the cosine between two outward directions
constexpr R1 rayleigh(R1 cosu) { return 0.75f * INV_4PI * (1 + sqr(cosu)); }

/// @brief samples the Rayleigh cosine distribution by inverting F(c) = (c^3 + 3c + 4) / 8
inline R1 sampleRayleighCos(R1 U) {
  return clamp(-1, 2 * std::sinh(std::asinh(4 * U - 2) / 3), 1);
}
/// @brief solid-angle PDF for a Rayleigh cosine sample
constexpr R1 pdfRayleighCos(R1 cosu) { return rayleigh(cosu); }

constexpr R1 henyeyGreenstein(R1 cosu, R1 g) {
  const R1 denom = 1 + sqr(g) + 2 * g * cosu;
  return INV_4PI * (1 - sqr(g)) / (denom * sqrt(max(0, denom)));
}

/// @brief Henyey-Greenstein phase-function cosine sample
/// @details
/// from https://www.pbr-book.org/4ed/Volume_Scattering/Phase_Functions
constexpr R1 sampleHenyeyGreensteinCos(R1 g, R1 U) {
  return -0.5 * (1 + sqr(g) - sqr((1 - sqr(g)) / (1 + g - 2 * g * U))) / g;
}
constexpr R1 pdfHenyeyGreensteinCos(R1 cosu, R1 g) { return henyeyGreenstein(cosu, g); }

} // namespace eos
