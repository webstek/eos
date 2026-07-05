// *********************************************************************************************
/// @file surface.hpp
/// @version 0.1
/// @date 2026 July 2
/// @author Kyle Webster
/// @brief Surface definition
// **************************
#pragma once

#include "base/numeric.hpp"
#include "base/spatial.hpp"
#include "base/transport.hpp"
#include "base/utiltypes.hpp"
#include "core/bxdf.hpp"
#include "core/geometry.hpp"
#include "core/lights.hpp"

namespace eos {

/// @brief Information at a surface interaction
struct SurfaceInteraction {
  BxDF             bxdf; ///< bxdf at interaction
  Option<Radiance> Le;   ///< emission at interaction
};

/// @brief Information at a surface
struct Surface {
  Material          material; ///< surface reflectance properties
  Option<AreaLight> emission; ///< surface emission

  /// @brief creates a surface interaction from interaction direction and geometry interaction
  SurfaceInteraction interaction(const GeometryInteraction &intr) const {
    return {material.bxdf(intr.uv), emission ? emission.Le(intr.uv) : {}};
  }
};

} // namespace eos
