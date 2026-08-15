// *********************************************************************************************
/// @file geometry.cpp
/// @version 0.7
/// @date 2026-08-15
/// @author Kyle Webster
/// @brief Geometry definitions
// ****************************

#include "core/geometry.hpp"

namespace eos {

Option<GeometryIntersection> ShapeGeometry::intersect(
  const Ray &ray, R1 t_min, R1 t_max) const {
  auto sii = shape->intersect(ray, t_min, t_max);
  if (!sii) return {};
  const Vec3 dpdu = sii->dpdv ^ sii->n;
  return {sii->t, sii->uv, sii->p, sii->n, dpdu, sii->dpdv, sii->exiting};
}

} // namespace eos
