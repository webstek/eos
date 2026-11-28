// *********************************************************************************************
/// @file instance.hpp
/// @version 0.8
/// @date 2026-11-28
/// @author Kyle Webster
/// @brief Instance definitions
// ****************************
#pragma once

#include "base/spatial.hpp"
#include "base/transform.hpp"
#include "core/geometry.hpp"
#include "core/primitive.hpp"
#include "interface/intersectable.h"

namespace eos {

/// @brief information at instance interaction
struct InstanceInteraction {
  GeometryIntersection       geom;  ///< geometry of the interaction
  MediumBoundary             media; ///< media at the surface interaction
  Option<SurfaceInteraction> surf;  ///< possible surface properties at interaction

  inline Ray continueRay(const Ray &ray) const { return {geom.p + TOL * geom.N(ray.u), ray.u}; }
  inline MediumInstance medium() const {
    return geom.exiting ? media.interior : media.exterior;
  }
  inline MediumInstance transmittedMedium() const {
    return geom.exiting ? media.exterior : media.interior;
  }
};

/// @brief Instance of a scene primitive
class Instance : public Intersectable<InstanceInteraction> {
public:
  ReqPtr<Primitive> prim;      ///< pointer to primitive
  Transform         transform; ///< primitive-to-render space transform
  MediumBoundary    media;     ///< interior and exterior media instance pointers

  Instance(Primitive &p, const Transform &T, ReqPtr<Medium> interior, ReqPtr<Medium> exterior,
    const Transform &T_exterior_medium)
      : prim(p), transform(T), media(interior, T, exterior, T_exterior_medium) {
    if (p.surf && p.surf->emission) { p.surf->emission->setGeometry(p.geom.ptr, transform); }
  }

  /// @section intersectable interface
  inline Bounds bounds() const { return transform.forward(prim->bounds()); }
  inline bool   intersectBool(const Ray &ray, R1 t_min, R1 t_max) const {
    const Ray inst_ray = transform.inverse(ray);
    return prim->intersectBool(inst_ray, t_min, t_max);
  }
  inline Option<InstanceInteraction> intersect(const Ray &ray, R1 t_min, R1 t_max) const {
    const Ray inst_ray = transform.inverse(ray);
    auto      intr     = prim->intersect(inst_ray, t_min, t_max);
    if (!intr) return {};
    const Option<SurfaceInteraction> s_intr =
      intr->surf ? intr->surf->interaction(-inst_ray.u, intr->geom, media)
                 : Option<SurfaceInteraction>{};
    return {transform.forward(intr->geom), media, s_intr};
  }
  inline Option<InstanceInteraction> intersect(
    R1 lambda, const Ray &ray, R1 t_min, R1 t_max) const {
    const Ray inst_ray = transform.inverse(ray);
    auto      intr     = prim->intersect(inst_ray, t_min, t_max);
    if (!intr) return {};
    const Option<SurfaceInteraction> s_intr =
      intr->surf ? intr->surf->interaction(-inst_ray.u, intr->geom, media, lambda)
                 : Option<SurfaceInteraction>{};
    return {transform.forward(intr->geom), media, s_intr};
  }
};

} // namespace eos
