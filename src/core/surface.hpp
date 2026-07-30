// *********************************************************************************************
/// @file surface.hpp
/// @version 0.3
/// @date 2026-7-30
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
  BxDF       bxdf; ///< bxdf at interaction
  Emissivity Le;   ///< emission at interaction
};

/// @brief Information at a surface
struct Surface {
  ReqPtr<Material>  material; ///< surface reflectance properties
  OptPtr<AreaLight> emission; ///< surface emission

  Surface(ReqPtr<Material> mat, OptPtr<AreaLight> light) : material(mat), emission(light) {}

  /// @brief creates a surface interaction from interaction direction and geometry interaction
  SurfaceInteraction interaction(const GeometryIntersection &g_intrsc) const {
    return {material->bxdf(g_intrsc.uv), emission ? emission->L() : Radiance(0)};
  }
};

} // namespace eos
