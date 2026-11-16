// *********************************************************************************************
/// @file primitive.hpp
/// @version 0.9
/// @date 2026-11-16
/// @author Kyle Webster
/// @brief Primitive definitions
// *****************************
#pragma once

#include "base/utils.hpp"
#include "core/geometry.hpp"
#include "core/surface.hpp"
#include "interface/intersectable.h"

namespace eos {

/// @brief information at primitive intersection
struct PrimitiveInteraction {
  GeometryIntersection geom; ///< geometry of interaction
  Option<Surface>      surf; ///< possible surface properties at interaction
};

/// @brief primitive object: geometry + surface + medium
class Primitive : public Intersectable<PrimitiveInteraction> {
public:
  ReqPtr<Geometry> geom; ///< geometric properties
  Option<Surface>  surf; ///< surface properties
  Primitive(ReqPtr<Geometry> _geom) : geom(_geom), surf({}) {}
  Primitive(ReqPtr<Geometry> _geom, const Surface &_surf) : geom(_geom), surf(_surf) {}

  /// @brief gets the primitive's bounds
  inline Bounds                       bounds() const { return geom->bounds(); }
  /// @brief closest intersection of a primitive
  inline Option<PrimitiveInteraction> intersect(const Ray &ray, R1 t_min, R1 t_max) const {
    auto gintr = geom->intersect(ray, t_min, t_max);
    if (!gintr) return {};
    if (!surf) return {gintr.val, Option<Surface>{}};
    return {gintr.val, surf};
  }
  /// @brief returns true if the ray intersects the primitive at all
  inline bool intersectBool(const Ray &ray, R1 t_min, R1 t_max) const {
    if (!surf) { return false; }
    return geom->intersectBool(ray, t_min, t_max);
  }
};

} // namespace eos
