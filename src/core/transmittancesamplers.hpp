// *********************************************************************************************
/// @file transmittancesamplers.hpp
/// @version 0.2
/// @date 2026-08-06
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

enum FreePathInteractionType { ABSORBED, SCATTERED, NULL_SCATTERED, EXITED };

/// @brief transmittance sample along a ray segment
struct TrSample {
  R1                      csd;  ///< combined sample density (pdf)
  R1                      d;    ///< distance sampled for interaction
  Attenuation             Tr;   ///< transmittance for distance d
  FreePathInteractionType type; ///< type of sampled free path interaction
};

/// @brief majorant info along a ray segment
struct RaySegmentMajorant {
  R1          t_min, t_max;
  Attenuation majorant; ///< majorant: sigma_t = sigma_a + sigma_s + sigma_n
};

/// TODO: segment iterator, ratio tracking, delta tracking, etc.

} // namespace eos
