// *********************************************************************************************
/// @file primitive.hpp
/// @version 0.8
/// @date 2026-08-18
/// @author Kyle Webster
/// @brief Primitive definitions
// *****************************
#pragma once

#include "base/utils.hpp"
#include "core/geometry.hpp"
#include "core/media.hpp"
#include "core/surface.hpp"
#include "interface/intersectable.h"

namespace eos {

/// @brief information at primitive intersection
struct PrimitiveInteraction {
  GeometryIntersection       geom;  ///< geometry of interaction
  MediumBoundary             media; ///< interior and exterior media
  Option<SurfaceInteraction> surf;  ///< possible surface properties at interaction
  const Transform           *trans; ///< transform to world space

  inline Ray continueRay(const Ray &ray) const { return {geom.p + TOL * geom.N(ray.u), ray.u}; }
  inline ReqPtr<Medium> medium() const {
    return geom.exiting ? media.interior : media.exterior;
  }
  inline ReqPtr<Medium> transmittedMedium() const {
    return geom.exiting ? media.exterior : media.interior;
  }
};

/// @brief primitive object: geometry + surface + medium
class Primitive : public Intersectable<PrimitiveInteraction> {
public:
  ReqPtr<Geometry> geom;  ///< geometric properties
  MediumBoundary   media; ///< interior and exterior media
  Option<Surface>  surf;  ///< surface properties
  Primitive(ReqPtr<Geometry> _geom, const MediumBoundary &_media)
      : geom(_geom), media(_media), surf({}) {}
  Primitive(ReqPtr<Geometry> _geom, const MediumBoundary &_media, const Surface &_surf)
      : geom(_geom), media(_media), surf(_surf) {}

  /// @brief gets the primitive's bounds
  inline Bounds                       bounds() const { return geom->bounds(); }
  /// @brief closest intersection of a primitive
  inline Option<PrimitiveInteraction> intersect(const Ray &ray, R1 t_min, R1 t_max) const {
    auto gintr = geom->intersect(ray, t_min, t_max);
    if (!gintr) return {};
    if (!surf) return {gintr.val, media, Option<SurfaceInteraction>{}};
    return {gintr.val, media, surf->interaction(gintr.val, media)};
  }
  /// @brief returns true if the ray intersects the primitive at all
  inline bool intersectBool(const Ray &ray, R1 t_min, R1 t_max) const {
    if (!surf) { return false; }
    return geom->intersectBool(ray, t_min, t_max);
  }
};

} // namespace eos
