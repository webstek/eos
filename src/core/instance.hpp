// *********************************************************************************************
/// @file instance.hpp
/// @version 0.4
/// @date 2026-07-31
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
  ReqPtr<Primitive> prim;      ///< pointer to primitive
  Transform         transform; ///< primitive-to-render space transform

public:
  Instance(ReqPtr<Primitive> p, const Transform &T) : prim(p), transform(T) {}

  inline Bounds bounds() const { return transform.forward(prim->bounds()); }
  inline Option<PrimitiveInteraction> intersect(const Ray &ray, R1 t_min, R1 t_max) const {
    const Ray inst_ray = transform.inverse(ray);
    auto      intr     = prim->intersect(inst_ray, t_min, t_max);
    if (!intr) return {};
    return {transform.forward(intr->geom), intr->media, intr->surf};
  }
  inline bool intersectBool(const Ray &ray, R1 t_min, R1 t_max) const {
    const Ray inst_ray = transform.inverse(ray);
    return prim->intersectBool(inst_ray, t_min, t_max);
  }
};

} // namespace eos
