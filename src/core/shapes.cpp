// *********************************************************************************************
/// @file shapes.cpp
/// @version 0.1
/// @date 2026-07-25
/// @author Kyle Webster
/// @brief Shape implementations
// *****************************

#include "core/shapes.hpp"

namespace eos {

/// @section sphere intersectable methods
/// TODO: sphere intersection
bool Sphere::intersectBool(const Ray &ray, R1 t_min, R1 t_max) const { return false; }
Option<ShapeIntersection> Sphere::intersect(const Ray &ray, R1 t_min, R1 t_max) const {
  return {};
}

} // namespace eos