// *********************************************************************************************
/// @file phasefunctions.hpp
/// @version 0.4
/// @date 2026-11-3
/// @author Kyle Webster
/// @brief Phase function interface and definitions
// ************************************************
#pragma once

#include "base/numeric.hpp"
#include "base/sampling.hpp"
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
  { pf.phi(u, u) } -> std::same_as<Attenuation>;            ///< phase function evaluation
  { pf.sampleDir(u, U) } -> std::same_as<Option<PFSample>>; ///< I.S. direction sample
  { pf.pdfDir(u, u) } -> std::same_as<R1>;                  ///< solid angle measure pdf
};

// *********************************************************************************************
/// @section phase function definitions

class IsotropicPF {
public:
  inline Attenuation      phi(const Vec3 &u_i, const Vec3 &u_o) const { return INV_4PI; }
  inline Option<PFSample> sampleDir(const Vec3 &u, const R2 &U) const {
    Vec3 u_p = sampleUnitSphereUniform(U);
    return {INV_4PI, INV_4PI, 1, u_p};
  }
  inline R1 pdfDir(const Vec3 &u_samp, const Vec3 &u_cond) const { return INV_4PI; }
};

// *********************************************************************************************
/// @section phase function interface implementation

template <PFInterface... Ts> using PFVariant = std::variant<Ts...>;

/// @brief variant of all implemented phase functions
using PhaseFunction = PFVariant<IsotropicPF>;
namespace pf {

/// @brief phase function evaluation
/// @param pf phase function to use for evaluation
/// @param w_i incoming direction
/// @param w_o outgoing direction
/// @return phase function attenuation
inline Attenuation phi(const PhaseFunction &pf, const Vec3 &u_i, const Vec3 &u_o) {
  return std::visit([&](const auto p) { return p.phi(u_i, u_o); }, pf);
}

/// @brief phase function direction sampling
/// @param pf phase function implementation to sample
/// @param ctx sample context
/// @param U 2D uniform random sample
/// @return optional phase function sample
inline Option<PFSample> sampleDir(const PhaseFunction &pf, const Vec3 &u, const R2 &U) {
  return std::visit([&](const auto p) { return p.sampleDir(u, U); }, pf);
}

/// @brief phase function direction sampling solid-angle pdf
/// @param pf phase function implementation to evaluate pdf of
/// @param ctx pdf evaluation context
/// @param w unit-vector direction
/// @return solid-angle measure pdf evaluation
inline R1 pdfDir(const PhaseFunction &pf, const Vec3 &u_samp, const Vec3 &u_cond) {
  return std::visit([&](const auto p) { return p.pdfDir(u_samp, u_cond); }, pf);
}

} // namespace pf

} // namespace eos
