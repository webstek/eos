// *********************************************************************************************
/// @file instance.hpp
/// @version 0.5
/// @date 2026-08-18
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

/// @brief Instance of a scene primitive
class Instance : public Intersectable<PrimitiveInteraction> {
public:
  ReqPtr<Primitive> prim;      ///< pointer to primitive
  Transform         transform; ///< primitive-to-render space transform

  Instance(Primitive &p, const Transform &T) : prim(p), transform(T) {
    if (p.surf && p.surf->emission) { p.surf->emission->setGeometry(p.geom.ptr, transform); }
  }

  inline Bounds bounds() const { return transform.forward(prim->bounds()); }
  inline Option<PrimitiveInteraction> intersect(const Ray &ray, R1 t_min, R1 t_max) const {
    const Ray inst_ray = transform.inverse(ray);
    auto      intr     = prim->intersect(inst_ray, t_min, t_max);
    if (!intr) return {};
    return {transform.forward(intr->geom), intr->media, intr->surf, &transform};
  }
  inline bool intersectBool(const Ray &ray, R1 t_min, R1 t_max) const {
    const Ray inst_ray = transform.inverse(ray);
    return prim->intersectBool(inst_ray, t_min, t_max);
  }
};

} // namespace eos
