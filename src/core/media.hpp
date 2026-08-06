// *********************************************************************************************
/// @file media.hpp
/// @version 0.4
/// @date 2026-08-06
/// @author Kyle Webster
/// @brief Medium interface and definitions
// ****************************************
#pragma once

#include "base/utils.hpp"
#include "core/phasefunctions.hpp"

namespace eos {

// *********************************************************************************************
/// @section medium related structs

enum TransferType { ABSORBED, SCATTERED, EXITED };

/// @brief medium transfer sample information
struct TransferSample {
  TransferType type; ///< free path interaction sampled
  Attenuation  Tr;   ///< transmittance for any type
  R1           csd;  ///< combined sample density (pdf) of sample
  R1           d;    ///< sampled free path distance

  /// @section absorption type values
  Radiance    L_e     = 0; ///< emitted radiance at p
  Attenuation sigma_a = 0; ///< absorption coefficient at p

  /// @section scattering type values ~ medium holds phase function
  Attenuation sigma_s = 0; ///< scattering coefficient at p
};

/// @brief medium properties
struct MediumProperties {
  Attenuation           sigma_a; ///< absorption coefficient
  Attenuation           sigma_s; ///< scattering coefficient
  Radiance              L_e;     ///< emission
  Option<PhaseFunction> pf;      ///< phase-function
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
  virtual TransferSample           sampleTransfer(const Ray &ray, R1 t_max) const = 0;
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
  inline TransferSample sampleTransfer(const Ray &ray, R1 t_max) const override {
    return {TransferType::EXITED, 1, 1, t_max};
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
  inline TransferSample sampleTransfer(const Ray &ray, R1 t_max) const override {
    /// TODO: full transfer sampling
    return {TransferType::EXITED, transmittance(ray, t_max), 1, t_max};
  }
};

/// @brief spatially uniform medium
class HomogenousMedium : public Medium {
  MediumProperties properties;

public:
  HomogenousMedium(R1 _ior, const MediumProperties _properties) : properties(_properties) {
    ior = _ior;
  }

  inline ReqPtr<MediumProperties> sampleProperties(const Pnt3 &p) const override {
    return properties;
  }
  inline Attenuation transmittance(const Ray &ray, R1 t_max) const override {
    const Attenuation sigma_t = properties.sigma_a + properties.sigma_s;
    return exp(-sigma_t * t_max);
  }
  inline TransferSample sampleTransfer(const Ray &ray, R1 t_max) const override {
    /// TODO: full transfer sampling
    return {TransferType::EXITED, transmittance(ray, t_max), 1, t_max};
  };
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
