// *********************************************************************************************
/// @file surface.hpp
/// @version 0.10
/// @date 2026-11-28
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
  ReqPtr<Material> material; ///< surface reflectance properties
  AreaLight       *emission; ///< surface emission

  Surface(ReqPtr<Material> mat, AreaLight *light) : material(mat), emission(light) {}

  /// @brief creates a surface interaction from interaction direction and geometry interaction
  /// @param lambda optional wavelength at surface interaction, 0 specifies no wavelength data
  SurfaceInteraction interaction(const Vec3 &u_o, const GeometryIntersection &geom,
    const MediumBoundary &media, R1 lambda = 0) const {
    return {material->bxdf(geom, media, lambda),
      emission ? emission->L(u_o, geom) : Radiance(0), emission};
  }
};

} // namespace eos
