// *********************************************************************************************
/// @file primitive.hpp
/// @version 0.3
/// @date 2026 July 6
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
  GeometryIntersection       gintr; ///< geometry of interaction
  MediumBoundary             media; ///< interior and exterior media
  Option<SurfaceInteraction> surf;  ///< possible surface properties at interaction

  PrimitiveInteraction(const GeometryIntersection &gi, const MediumBoundary &mb,
      const Option<SurfaceInteraction> &si)
      : gintr(gi), media(mb), surf(si) {}
  PrimitiveInteraction(const GeometryIntersection &gi, const MediumBoundary &mb)
      : gintr(gi), media(mb) {}
};

/// @brief primitive object: geometry + surface + medium
class Primitive : public Intersectable<PrimitiveInteraction> {
  ReqPtr<Geometry> geom;  ///< geometric properties
  MediumBoundary   media; ///< interior and exterior media
  Option<Surface>  surf;  ///< surface properties

public:
  Primitive(ReqPtr<Geometry> g, const MediumBoundary &mb, const Surface &s)
      : geom(g), media(mb), surf(s) {}

  /// @brief gets the primitive's bounds
  inline Bounds                       bounds() const { return geom->bounds(); }
  /// @brief closest intersection of a primitive
  inline Option<PrimitiveInteraction> intersect(const Ray &ray, R1 t_min, R1 t_max) const {
    auto gintr = geom->intersect(ray, t_min, t_max);
    if (!gintr) return {};
    if (!surf) return PrimitiveInteraction(gintr.val, media);
    return PrimitiveInteraction(gintr.val, media, surf->interaction(gintr.val));
  }
  /// @brief returns true if the ray intersects the primitive at all
  constexpr bool intersectBool(const Ray &ray, R1 t_min, R1 t_max) const {
    return geom->intersectBool(ray, t_min, t_max);
  }
};

} // namespace eos
