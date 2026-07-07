// *********************************************************************************************
/// @file primitive.hpp
/// @version 0.3
/// @date 2026 July 6
/// @author Kyle Webster
/// @brief Primitive definitions
// *****************************
#pragma once

#include "base/utiltypes.hpp"
#include "core/geometry.hpp"
#include "core/media.hpp"
#include "core/surface.hpp"
#include "interface/intersectable.h"

namespace eos {

/// @brief information at primitive intersection
struct PrimitiveInteraction {
  GeometryIntersect          gintr; ///< geometry of interaction
  MediumBoundary             media; ///< interior and exterior media
  Option<SurfaceInteraction> surf;  ///< possible surface properties at interaction
};

/// @brief primitive object: geometry + surface + medium
class Primitive : public Intersectable<PrimitiveInteraction> {
  ReqPtr<Geometry> geom;  ///< geometric properties
  MediumBoundary   media; ///< interior and exterior media
  Option<Surface>  surf;  ///< surface properties

  /// @brief gets the primitive's bounds
  Bounds                       bounds() const { return geom->bounds(); }
  /// @brief closest intersection of a primitive
  Option<PrimitiveInteraction> intersect(const Ray &ray, R1 t_min, R1 t_max) const {
    auto gintr = geom->intersect(ray, t_min, t_max);
    if (!gintr) return {};
    if (!surf) return {gintr, media, {}};
    return {gintr, media, surf->interaction(gintr)};
  }
  /// @brief returns true if the ray intersects the primitive at all
  bool intersectBool(const Ray &ray, R1 t_min, R1 t_max) const {
    return geom->intersectBool(ray, t_min, t_max);
  }
};

} // namespace eos
