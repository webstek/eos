// *********************************************************************************************
/// @file media.hpp
/// @version 0.3
/// @date 2026-08-04
/// @author Kyle Webster
/// @brief Medium interface and definitions
// ****************************************
#pragma once

#include "base/utils.hpp"
#include "core/phasefunctions.hpp"

namespace eos {

// *********************************************************************************************
/// @section medium related structs

/// @brief medium properties
struct MediumProperties {
  Attenuation           sigma_a; ///< absorption coefficient
  Attenuation           sigma_s; ///< scattering coefficient
  Radiance              L_e;     ///< emission
  Option<PhaseFunction> pf;      ///< phase-function
};

/// @brief majorant info along a ray segment
struct RaySegmentMajorant {
  R1          t_min, t_max;
  Attenuation majorant; ///< majorant: sigma_t = sigma_a + sigma_s + sigma_n
};

// *********************************************************************************************
/// @section medium interface

/// @brief medium interface
class Medium {
public:
  R1 ior;

  virtual ~Medium() = default;

  virtual ReqPtr<MediumProperties> sampleProperties(const Pnt3 &p) const = 0;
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
};

/// @brief spatially uniform medium
class HomogenousMedium : public Medium {
  MediumProperties properties;

public:
  HomogenousMedium(R1 _ior, const MediumProperties _properties) : properties(_properties) {
    ior = _ior;
  }

  ReqPtr<MediumProperties> sampleProperties(const Pnt3 &p) const override { return properties; }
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
