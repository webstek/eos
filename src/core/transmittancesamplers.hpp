// *********************************************************************************************
/// @file transmittancesamplers.hpp
/// @version 0.1
/// @date 2026-08-05
/// @author Kyle Webster
/// @brief Transmittance sampler interface and definitions
// *******************************************************
#pragma once

#include "base/numeric.hpp"
#include "base/spatial.hpp"
#include "base/transport.hpp"
#include "base/utils.hpp"

namespace eos {

// *********************************************************************************************
/// @section medium transmittance structs
/// TODO: refine Tr structs

struct TrSampleCtx { Ray ray; };

struct TrSample {
  R1          pdf;
  R1          t;
  Attenuation Tr;
};

// *********************************************************************************************
/// TODO: medium transmittance concept definition, implementations, and alias on compilation

} // namespace eos
