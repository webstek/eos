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
  auto opt_sii = shape->intersect(ray, t_min, t_max);
  if (!opt_sii) return {};
  auto     sii = opt_sii.val;
  const R2 uv  = sii.hit.uv;
  /// TODO: create geometry intersection from shape intersection/shape hit
  return {};
}

} // namespace eos
