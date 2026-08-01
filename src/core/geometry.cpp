// *********************************************************************************************
/// @file geometry.cpp
/// @version 0.3
/// @date 2026-07-31
/// @author Kyle Webster
/// @brief Geometry definitions
// ****************************

#include "core/geometry.hpp"

namespace eos {

Option<GeometryIntersection> ShapeGeometry::intersect(
    const Ray &ray, R1 t_min, R1 t_max) const {
  auto sii = shape->intersect(ray, t_min, t_max);
  if (!sii) return {};
  /// TODO: generate GeometryIntersection from uv's
  return {sii->t, sii->uv, sii->p};
}

} // namespace eos
