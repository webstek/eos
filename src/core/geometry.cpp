// *********************************************************************************************
/// @file geometry.cpp
/// @version 0.6
/// @date 2026-08-04
/// @author Kyle Webster
/// @brief Geometry definitions
// ****************************

#include "core/geometry.hpp"

namespace eos {

Option<GeometryIntersection> ShapeGeometry::intersect(
    const Ray &ray, R1 t_min, R1 t_max) const {
  auto sii = shape->intersect(ray, t_min, t_max);
  if (!sii) return {};
  const Vec3 dpdv = shape->dpdv(sii->uv);
  return {sii->t, sii->uv, sii->p, sii->n, dpdv ^ sii->n, dpdv, sii->exiting};
}

} // namespace eos
