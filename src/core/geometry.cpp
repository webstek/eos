// *********************************************************************************************
/// @file geometry.cpp
/// @version 0.4
/// @date 2026-08-01
/// @author Kyle Webster
/// @brief Geometry definitions
// ****************************

#include "core/geometry.hpp"

namespace eos {

Option<GeometryIntersection> ShapeGeometry::intersect(
    const Ray &ray, R1 t_min, R1 t_max) const {
  auto sii = shape->intersect(ray, t_min, t_max);
  if (!sii) return {};

  const R2 uv   = sii->uv;
  Nrm3     n    = shape->normal(uv);
  Vec3     dpdv = shape->dpdv(uv);
  if (n % ray.u > 0) { // flip n for back facing hits
    n *= -1;
    dpdv *= -1;
  }
  return {sii->t, uv, sii->p, n, n ^ dpdv, dpdv};
}

} // namespace eos
