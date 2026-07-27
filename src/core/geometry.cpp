// *********************************************************************************************
/// @file geometry.cpp
/// @version 0.1
/// @date 2026-07-25
/// @author Kyle Webster
/// @brief Geometry definitions
// ****************************

#include "core/geometry.hpp"

namespace eos {

Option<GeometryIntersection> ShapeGeometry::intersect(
    const Ray &ray, R1 t_min, R1 t_max) const {
  auto sii = shape->intersect(ray, t_min, t_max);
  if (!sii) return {};
  return {sii->t, sii->hit.uv, sii->hit.p};
}

} // namespace eos
