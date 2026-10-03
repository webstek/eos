// *********************************************************************************************
/// @file scattering.hpp
/// @version 0.3
/// @date 2026-10-03
/// @author Kyle Webster
/// @brief Scattering function abstraction
// ***************************************
#pragma once

#include "core/bxdfs.hpp"
#include "core/media.hpp"
#include "core/phasefunctions.hpp"
#include "core/surface.hpp"

namespace eos {

enum SFType { BXDF, PF };

struct ScatteringFunction {
  SFType type;
  union {
    BxDF          bxdf;
    PhaseFunction pf;
  };

  ScatteringFunction(BxDF _bxdf) : type(SFType::BXDF), bxdf(_bxdf) {}
  ScatteringFunction(PhaseFunction _pf) : type(SFType::PF), pf(_pf) {}
};

struct ScatteringInteraction {
  SFType type; ///< interaction type
  union {
    SurfaceInteraction surf; ///< surface scattering info
    MediumInteraction  medi; ///< medium scattering info
  };
  bool delta; ///< delta scattering flat

  ScatteringInteraction(const SurfaceInteraction &_surf)
      : type(SFType::BXDF), surf(_surf), delta(bxdf::isDelta(_surf.bxdf)) {}
  ScatteringInteraction(const MediumInteraction &_medi)
      : type(SFType::PF), medi(_medi), delta(false) {}

  /// @brief emitted radiance at scattering
  inline Radiance Le() const {
    if (type == SFType::BXDF) {
      return surf.Le;
    } else {
      return medi.Le;
    }
  }
};

} // namespace eos
