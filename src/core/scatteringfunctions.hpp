// *********************************************************************************************
/// @file scatteringfunctions.hpp
/// @version 0.1
/// @date 2026-08-13
/// @author Kyle Webster
/// @brief Scattering function abstraction
// ***************************************
#pragma once

#include "core/bxdfs.hpp"
#include "core/phasefunctions.hpp"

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

} // namespace eos
