// *********************************************************************************************
/// @file interaction.hpp
/// @version 0.1
/// @date 2026 June 29
/// @author Kyle Webster
/// @brief Interaction definitions
// *******************************
#pragma once

#include "base/spatial.hpp"
#include "base/utiltypes.hpp"
#include "core/medium.hpp"

namespace eos {

/// @brief general interaction
struct Interaction {
  Pnt3                   p;        ///< point of interaction
  Vec3                   wo;       ///< outgoing light direction
  Medium                 medium;   ///< medium of the outgoing direction
  Option<MediumBoundary> boundary; ///< possible medium boundary at intersection
};

/// @brief surface interaction
struct MediumIntr : public Interaction {
  PhaseFunction phi; ///< phase function of interaction
};

/// @brief medium interaction
struct SurfaceIntr : public Interaction {
  Nrm3 n;          ///< geometric normal
  R2   uv;         ///< parametric coordinates
  Vec3 dpdu, dpdv; ///< tangent and bitangents
  struct {
    Nrm3 n;
    Vec3 dpdu, dpdv;
  } shading;                    ///< shading normal and differentials
  Option<Material>  material;   ///< optional material at surface
  Option<AreaLight> area_light; ///< optional area light at surface
};

} // namespace eos
