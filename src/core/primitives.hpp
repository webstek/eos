// *********************************************************************************************
/// @file primitives.hpp
/// @version 0.2
/// @date 2026 July 4
/// @author Kyle Webster
/// @brief Primitive definitions
// *****************************
#pragma once

#include "base/utiltypes.hpp"
#include "core/geometry.hpp"
#include "core/media.hpp"
#include "core/surfaces.hpp"
#include "interface/intersectable.h"

namespace eos {

/// @brief information at primitive intersection
struct PrimitiveInteraction {
  Vec3                       w;     ///< direction of ray interacting with primitive
  R1                         t;     ///< distance along ray to interaction point
  GeometryIntersect          geom;  ///< geometry of interaction
  MediumBoundary             media; ///< interior and exterior media
  Option<SurfaceInteraction> surf;  ///< possible surface properties at interaction
};

/// @brief primitive object: geometry + surface + medium
class Primitive : public Intersectable<PrimitiveInteraction> {
  Geometry        geom;  ///< geometric properties
  MediumBoundary  media; ///< interior and exterior media
  Option<Surface> surf;  ///< surface properties

  /// @brief gets the primitive's bounds
  Bounds                       bounds() const { return geom.bounds(); }
  /// @brief closest intersection of a primitive
  Option<PrimitiveInteraction> intersect(const Ray &ray, R1 t_min, R1 t_max) const {
    auto gintr = geom.intersect(ray, t_min, t_max);
    if (!gintr) return {};
    const Vec3 w = -ray.u.normalized();
    if (!surf) return {w, gintr.t, gintr, media, {}};
    return {w, gintr.t, gintr, media, surf.interaction(gintr)};
  }
  /// @brief returns true if the ray intersects the primitive at all
  bool intersectBool(const Ray &ray, R1 t_min, R1 t_max) const {
    return geom.intersectBool(ray, t_min, t_max);
  }
};

} // namespace eos
