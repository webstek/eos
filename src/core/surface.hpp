// *********************************************************************************************
/// @file surface.hpp
/// @version 0.2
/// @date 2026 July 6
/// @author Kyle Webster
/// @brief Surface definition
// **************************
#pragma once

#include "base/transport.hpp"
#include "base/utiltypes.hpp"
#include "core/bxdfs.hpp"
#include "core/geometry.hpp"
#include "core/lights.hpp"
#include "core/materials.hpp"

namespace eos {

/// @brief Information at a surface interaction
struct SurfaceInteraction {
  BxDF     bxdf; ///< bxdf at interaction
  Radiance Le;   ///< emission at interaction
};

/// @brief Information at a surface
struct Surface {
  ReqPtr<Material>  material; ///< surface reflectance properties
  OptPtr<AreaLight> emission; ///< surface emission

  Surface(ReqPtr<Material> mat, OptPtr<AreaLight> light) : material(mat), emission(light) {}

  /// @brief creates a surface interaction from interaction direction and geometry interaction
  SurfaceInteraction interaction(const GeometryIntersection &gintr) const {
    /// TODO: fix interaction generation
    // return {material->bxdf(gintr.uv), emission ? emission->Le(gintr.uv) : Radiance(0)};
    return {BxDF(), Radiance(0)};
  }
};

} // namespace eos
