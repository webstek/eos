// *********************************************************************************************
/// @file surface.hpp
/// @version 0.7
/// @date 2026-08-14
/// @author Kyle Webster
/// @brief Surface definition
// **************************
#pragma once

#include "base/transport.hpp"
#include "base/utils.hpp"
#include "core/bxdfs.hpp"
#include "core/geometry.hpp"
#include "core/lights.hpp"
#include "core/materials.hpp"

namespace eos {

/// @brief Information at a surface interaction
struct SurfaceInteraction {
  BxDF              bxdf;     ///< bxdf at interaction
  Radiance          Le;       ///< emission at interaction
  OptPtr<AreaLight> emission; ///< area light at interaction
};

/// @brief Information at a surface
struct Surface {
  ReqPtr<Material>  material; ///< surface reflectance properties
  OptPtr<AreaLight> emission; ///< surface emission

  Surface(ReqPtr<Material> mat, OptPtr<AreaLight> light) : material(mat), emission(light) {}

  /// @brief creates a surface interaction from interaction direction and geometry interaction
  SurfaceInteraction interaction(
    const GeometryIntersection &geom, const MediumBoundary &media) const {
    return {material->bxdf(geom, media), emission ? emission->L() : Radiance(0), emission};
  }
};

} // namespace eos
