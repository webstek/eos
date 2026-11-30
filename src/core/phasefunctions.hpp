// *********************************************************************************************
/// @file phasefunctions.hpp
/// @version 0.5
/// @date 2026-11-16
/// @author Kyle Webster
/// @brief Phase function interface and definitions
// ************************************************
#pragma once

#include "base/numeric.hpp"
#include "base/sampling.hpp"
#include "base/scattering.hpp"
#include "base/spatial.hpp"
#include "base/transport.hpp"

#include <concepts>
#include <variant>

namespace eos {

// *********************************************************************************************
/// @section phase function related structs

/// @brief phase function sample information
struct PFSample {
  R1   pdf;    ///< solid angle measure pdf of w
  R1   phi;    ///< phase function evaluated for sample
  R1   weight; ///< phi/pdf
  Vec3 u;      ///< direction sampled
};

// *********************************************************************************************
/// @section phase function concept (interface definition)

template <typename T> concept PFInterface = requires(const T &pf, const Vec3 &u, const R2 &U) {
  { pf.phi(u, u) } -> std::same_as<R1>;                     ///< phase function evaluation
  { pf.sampleDir(u, U) } -> std::same_as<Option<PFSample>>; ///< I.S. direction sample
  { pf.pdfDir(u, u) } -> std::same_as<R1>;                  ///< solid angle measure pdf
};

// *********************************************************************************************
/// @section phase function definitions

class IsotropicPF {
public:
  constexpr R1            phi(const Vec3 &u_i, const Vec3 &u_o) const { return INV_4PI; }
  inline Option<PFSample> sampleDir(const Vec3 &u, const R2 &U) const {
    Vec3 u_p = sampleUnitSphereUniform(U);
    return {INV_4PI, INV_4PI, 1, u_p};
  }
  constexpr R1 pdfDir(const Vec3 &u_samp, const Vec3 &u_cond) const { return INV_4PI; }
};
static_assert(PFInterface<IsotropicPF>, "PFInterface not met");

class RayleighPF {
public:
  constexpr R1 phi(const Vec3 &u_i, const Vec3 &u_o) const {
    return rayleigh(u_i % u_o);
  }
  inline Option<PFSample> sampleDir(const Vec3 &u, const R2 &U) const {
    const R1   cos_theta = sampleRayleighCos(U.x);
    const R1   sin_theta = sqrt(max(0, 1 - sqr(cos_theta)));
    const R1   uphi      = TWO_PI * U.y;
    const auto base      = orthoBasis(u);
    const Vec3 u_samp =
      base.fromBasis({sin_theta * cos(uphi), sin_theta * sin(uphi), cos_theta});
    const R1 pdf = pdfRayleighCos(cos_theta);
    return {pdf, pdf, 1, u_samp};
  }
  constexpr R1 pdfDir(const Vec3 &u_samp, const Vec3 &u_cond) const {
    return pdfRayleighCos(u_samp % u_cond);
  }
};
static_assert(PFInterface<RayleighPF>, "PFInterface not met");

class HenyeyGreensteinPF {
  R1   g;
  bool isotropic;

public:
  HenyeyGreensteinPF(R1 _g) : g(_g), isotropic(abs(g) < TOL) {}

  inline R1 phi(const Vec3 &u_i, const Vec3 &u_o) const {
    return henyeyGreenstein(u_i % u_o, g);
  }
  inline Option<PFSample> sampleDir(const Vec3 &u, const R2 &U) const {
    const R1   cos_theta = isotropic ? 1 - 2 * U.x : sampleHenyeyGreensteinCos(g, U.x);
    const R1   sin_theta = sqrt(max(0, 1 - sqr(cos_theta)));
    const R1   uphi      = TWO_PI * U.y;
    const auto base      = orthoBasis(u);
    const Vec3 u_samp =
      base.fromBasis({sin_theta * cos(uphi), sin_theta * sin(uphi), cos_theta});
    const R1 pdf    = henyeyGreenstein(cos_theta, g);
    const R1 pf_phi = pdf;
    const R1 weight = 1;
    return {pdf, pf_phi, weight, u_samp};
  }
  constexpr R1 pdfDir(const Vec3 &u_samp, const Vec3 &u_cond) const {
    return henyeyGreenstein(u_samp % u_cond, g);
  }
};
static_assert(PFInterface<HenyeyGreensteinPF>, "PFInterface not met");

// *********************************************************************************************
/// @section phase function interface implementation

template <PFInterface... Ts> using PFVariant = std::variant<Ts...>;

/// @brief variant of all implemented phase functions
using PhaseFunction = PFVariant<IsotropicPF, HenyeyGreensteinPF, RayleighPF>;

namespace pf {

/// @brief phase function evaluation
/// @param pf phase function to use for evaluation
/// @param u_i incoming direction
/// @param u_o outgoing direction
inline R1 phi(const PhaseFunction &pf, const Vec3 &u_i, const Vec3 &u_o) {
  return std::visit([&](const auto p) { return p.phi(u_i, u_o); }, pf);
}

/// @brief phase function direction sampling
/// @param pf phase function implementation to sample
/// @param u conditioning direction
/// @param U 2D uniform random sample
inline Option<PFSample> sampleDir(const PhaseFunction &pf, const Vec3 &u, const R2 &U) {
  return std::visit([&](const auto p) { return p.sampleDir(u, U); }, pf);
}

/// @brief phase function direction sampling solid-angle pdf
/// @param pf phase function implementation to evaluate pdf of
/// @param u_samp sampled direction
/// @param u_cond conditioning direction
inline R1 pdfDir(const PhaseFunction &pf, const Vec3 &u_samp, const Vec3 &u_cond) {
  return std::visit([&](const auto p) { return p.pdfDir(u_samp, u_cond); }, pf);
}

} // namespace pf

} // namespace eos
