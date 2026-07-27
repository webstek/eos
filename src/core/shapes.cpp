// *********************************************************************************************
/// @file shapes.cpp
/// @version 0.1
/// @date 2026-07-25
/// @author Kyle Webster
/// @brief Shape implementations
// *****************************

#include "core/shapes.hpp"

namespace eos {

// *********************************************************************************************
/// @section sphere intersectable methods
bool Sphere::intersectBool(const Ray &ray, R1 t_min, R1 t_max) const { return false; }

Option<ShapeIntersection> Sphere::intersect(const Ray &ray, R1 t_min, R1 t_max) const {
  const R1 a    = ray.u % ray.u;
  const R1 b    = ray.u % ray.o;
  const R1 c    = ray.o % ray.o - 1;
  const R1 desc = b * b - a * c;
  if (desc < 0) return {}; // ray misses
  const R1 sqrt_desc = sqrt(desc);
  R1       a_t       = -b - sqrt_desc;
  if (a_t < a * t_min) a_t = -b + sqrt_desc;
  if (a_t < a * t_min) return {}; // too close/behind origin
  if (a_t > a * t_max) return {}; // beyond z_max

  const R1 t = a_t / a;
  const R3 p = ray.o + t * ray.u;

  // theta, phi parameterization of p
  const R1 cos_theta = p.z;
  const R1 theta     = acos(cos_theta);
  const R1 phi       = atan2(p.y, p.x);
  const R3 tangent   = {-sin(theta) * sin(phi), sin(theta) * cos(phi), 0};

  return {t, ShapeHit(p, R2(phi, theta))};
}

} // namespace eos