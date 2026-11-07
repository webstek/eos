// *********************************************************************************************
/// @file scattering.hpp
/// @version 0.4
/// @date 2026-10-09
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

struct ScatteringDirSample {
  R1          pdf;
  Attenuation f;
  Vec3        w;
  bool        transmission;
  Attenuation weight;
};

struct ScatteringFunction {
  SFType type;
  union {
    BxDF          bxdf;
    PhaseFunction pf;
  };

  ScatteringFunction(BxDF _bxdf) : type(SFType::BXDF), bxdf(_bxdf) {}
  ScatteringFunction(PhaseFunction _pf) : type(SFType::PF), pf(_pf) {}

  Attenuation f(const Vec3 &w_i, const Vec3 &w_o) const {
    if (type == SFType::BXDF) {
      return bxdf::f(bxdf, w_i, w_o);
    } else { // SFType::PF
      return pf::phi(pf, w_i, w_o);
    }
  }

  Option<ScatteringDirSample> sampleDir(
    const Vec3 &w, R1 U_lobe, const R2 &U_dir, TransportType transport) const {
    if (type == SFType::BXDF) {
      const auto fs = bxdf::sampleDir(bxdf, w, U_lobe, U_dir, transport);
      if (!fs) { return {}; }
      return ScatteringDirSample{fs->pdf, fs->f, fs->w, fs->transmission, fs->weight};
    } else { // SFType::PF
      const auto pfs = pf::sampleDir(pf, w, U_dir);
      if (!pfs) { return {}; }
      return ScatteringDirSample{pfs->pdf, pfs->phi, pfs->u, false, pfs->weight};
    }
  }

  R1 pdfDir(const Vec3 &w_samp, const Vec3 &w_cond, TransportType transport) const {
    if (type == SFType::BXDF) {
      return bxdf::pdfDir(bxdf, w_samp, w_cond, transport);
    } else { // SFType::PF
      return pf::pdfDir(pf, w_samp, w_cond);
    }
  }
};

struct ScatteringInteraction {
  SFType type; ///< interaction type
  union {
    SurfaceInteraction surf; ///< surface scattering info
    MediumInteraction  medi; ///< medium scattering info
  };
  bool delta; ///< delta scattering flag

  ScatteringInteraction(const SurfaceInteraction &_surf)
      : type(SFType::BXDF), surf(_surf), delta(bxdf::isDelta(_surf.bxdf)) {}
  ScatteringInteraction(const MediumInteraction &_medi)
      : type(SFType::PF), medi(_medi), delta(false) {}

  /// @brief emitted radiance at scattering
  inline Radiance Le() const {
    if (type == SFType::BXDF) {
      return surf.Le;
    } else {
      return medi.L_e;
    }
  }

  /// @brief pointer to const area light at interaction if it exists
  inline const AreaLight *light() const {
    if (type == SFType::BXDF) {
      return surf.emission;
    } else {
      return nullptr;
    }
  }
};

} // namespace eos
