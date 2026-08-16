// *********************************************************************************************
/// @file media.hpp
/// @version 0.7
/// @date 2026-08-10
/// @author Kyle Webster
/// @brief Medium interface and definitions
// ****************************************
#pragma once

#include "base/sampling.hpp"
#include "base/utils.hpp"
#include "core/numsamplers.hpp"
#include "core/phasefunctions.hpp"

namespace eos {

// *********************************************************************************************
/// @section medium related structs

enum TransferType { ABSORBED, SCATTERED, EXITED };

/// @brief medium transfer sample information
struct TransferSample {
  TransferType type; ///< free path interaction sampled
  Attenuation  Tr;   ///< transmittance for any type
  R3           pdf;  ///< per-channel pdf of sample

  /// @section absorption type values
  Radiance    L_e     = 0; ///< emitted radiance at p
  Attenuation sigma_a = 0; ///< absorption coefficient at p

  /// @section scattering type values ~ medium holds phase function
  Attenuation           sigma_s = 0;  ///< scattering coefficient at p
  R1                    d       = 0;  ///< sampled free path distance
  Option<PhaseFunction> pf      = {}; ///< phase function at p, exists if .type is SCATTERED
};

/// @brief medium properties
struct MediumProperties {
  Attenuation           sigma_a; ///< absorption coefficient
  Attenuation           sigma_s; ///< scattering coefficient
  Radiance              L_e;     ///< emission
  Option<PhaseFunction> pf;      ///< phase-function

  inline Attenuation sigma_t() const { return sigma_a + sigma_s; }
};

// *********************************************************************************************
/// @section medium interface

/// @brief medium interface
class Medium {
public:
  R1 ior;

  virtual ~Medium() = default;

  /// @brief get the medium properties at point p
  virtual ReqPtr<MediumProperties> sampleProperties(const Pnt3 &p) const = 0;
  /// @brief evaluate the transmittance along a ray segment
  virtual Attenuation              transmittance(const Ray &ray, R1 t_max) const = 0;
  /// @brief sample the transfer of a ray through the medium
  virtual TransferSample           sampleTransfer(
    const Ray &ray, R1 t_max, R1 U_component, R1 U_dist, R1 U_type) const = 0;
};

// *********************************************************************************************
/// @section medium implementations

/// @brief vacuum medium
class VacuumMedium : public Medium {
  static inline MediumProperties properties{0, 0, 0, {}};

public:
  VacuumMedium() { ior = 1.0; }

  inline ReqPtr<MediumProperties> sampleProperties(const Pnt3 &p) const override {
    return properties;
  }
  inline Attenuation    transmittance(const Ray &ray, R1 t_max) const override { return 1; }
  inline TransferSample sampleTransfer(
    const Ray &ray, R1 t_max, R1 U_component, R1 U_dist, R1 U_type) const override {
    return {TransferType::EXITED, 1, 1};
  }
};

/// @brief non-scattering medium
class NonScatteringMedium : public Medium {
  Attenuation             sigma_a;
  Radiance                L_e;
  inline MediumProperties properties() const {
    return {sigma_a, 0, L_e, {}};
  }

public:
  NonScatteringMedium(R1 _ior, const Attenuation _sigma_a, const Radiance _L_e)
      : sigma_a(_sigma_a), L_e(_L_e) {
    ior = _ior;
  }

  inline ReqPtr<MediumProperties> sampleProperties(const Pnt3 &p) const override {
    return properties();
  }
  inline Attenuation transmittance(const Ray &ray, R1 t_max) const override {
    return exp(-sigma_a * t_max);
  }
  TransferSample sampleTransfer(
    const Ray &ray, R1 t_max, R1 U_component, R1 U_dist, R1 U_type) const override;
};

/// @brief spatially uniform medium
class HomogenousMedium : public Medium {
  Attenuation             sigma_a;
  Attenuation             sigma_s;
  Attenuation             sigma_t;
  Radiance                L_e;
  PhaseFunction           pf;
  inline MediumProperties properties() const { return {sigma_a, sigma_s, L_e, pf}; }

public:
  HomogenousMedium(R1 _ior, const Attenuation &_sigma_a, const Attenuation &_sigma_s,
    const Radiance &_L_e, PhaseFunction _pf)
      : sigma_a(_sigma_a), sigma_s(_sigma_s), sigma_t(_sigma_a + _sigma_s), L_e(_L_e), pf(_pf) {
    ior = _ior;
  }

  inline ReqPtr<MediumProperties> sampleProperties(const Pnt3 &p) const override {
    return properties();
  }
  inline Attenuation transmittance(const Ray &ray, R1 t_max) const override {
    return exp(-sigma_t * t_max);
  }
  TransferSample sampleTransfer(
    const Ray &ray, R1 t_max, R1 U_component, R1 U_dist, R1 U_type) const override;
};

// *********************************************************************************************
/// @section medium boundary structs

/// @brief boundary between media
struct MediumBoundary {
  ReqPtr<Medium> interior; ///< medium inside the boundary
  ReqPtr<Medium> exterior; ///< medium outside the boundary

  MediumBoundary(const Medium &_interior, const Medium &_exterior)
      : interior(_interior), exterior(_exterior) {}
};

/// @brief tracks which medium a ray should transition into/from at medium boundaries
struct MediumTracker {};

} // namespace eos
