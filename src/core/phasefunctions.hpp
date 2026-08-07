// *********************************************************************************************
/// @file phasefunctions.hpp
/// @version 0.2
/// @date 2026-08-07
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

/// @brief phase function sample context
struct PFSampleCtx {
  Vec3 w; ///< conditioning direction
};

/// @brief phase function sample information
struct PFSample {
  R1   pdf;    ///< solid angle measure pdf of w
  R1   phi;    ///< phase function evaluated for sample
  R1   weight; ///< phi/pdf
  Vec3 w;      ///< direction sampled
};

// *********************************************************************************************
/// @section phase function concept (interface definition)

template <typename T> concept PFInterface = requires(
    const T &pf, const PFSampleCtx &ctx, const Vec3 &w_o, const Vec3 &w_i, const R2 &U) {
  { pf.phi(w_i, w_o) } -> std::same_as<Attenuation>;          ///< phase function evaluation
  { pf.sampleDir(ctx, U) } -> std::same_as<Option<PFSample>>; ///< I.S. direction sample
  { pf.pdfDir(ctx, w_i) } -> std::same_as<R1>;                ///< solid angle measure pdf
};

// *********************************************************************************************
/// @section phase function definitions

class IsotropicPF {
public:
  inline Attenuation      phi(const Vec3 &w_i, const Vec3 &w_o) const { return INV_4PI; }
  inline Option<PFSample> sampleDir(const PFSampleCtx &ctx, const R2 &U) const {
    Vec3 w = sampleUnitSphereUniform(U);
    return {INV_4PI, INV_4PI, 1, w};
  }
  inline R1 pdfDir(const PFSampleCtx &ctx, const Vec3 &w_i) const { return INV_4PI; }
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
inline Attenuation phi(const PhaseFunction &pf, const Vec3 &w_i, const Vec3 &w_o) {
  return std::visit([&](const auto p) { return p.phi(w_i, w_o); }, pf);
}

/// @brief phase function direction sampling
/// @param pf phase function implementation to sample
/// @param ctx sample context
/// @param U 2D uniform random sample
/// @return optional phase function sample
inline Option<PFSample> sampleDir(
    const PhaseFunction &pf, const PFSampleCtx &ctx, const R2 &U) {
  return std::visit([&](const auto p) { return p.sampleDir(ctx, U); }, pf);
}

/// @brief phase function direction sampling solid-angle pdf
/// @param pf phase function implementation to evaluate pdf of
/// @param ctx pdf evaluation context
/// @param w unit-vector direction
/// @return solid-angle measure pdf evaluation
inline R1 pdfDir(const PhaseFunction &pf, const PFSampleCtx &ctx, const Vec3 &w) {
  return std::visit([&](const auto p) { return p.pdfDir(ctx, w); }, pf);
}

} // namespace pf

} // namespace eos
