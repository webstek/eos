// *********************************************************************************************
/// @file shapes.cpp
/// @version 0.6
/// @date 2026-08-05
/// @author Kyle Webster
/// @brief Shape implementations
// *****************************

#include "core/shapes.hpp"

namespace eos {

// *********************************************************************************************
/// @section sphere implementation
/// TODO: sphere surface sampling

bool Sphere::intersectBool(const Ray &ray, R1 t_min, R1 t_max) const {
  const R1 a    = ray.u % ray.u;
  const R1 b    = ray.u % ray.o;
  const R1 c    = ray.o % ray.o - 1;
  const R1 desc = b * b - a * c;
  if (desc <= 0) return false; // ray misses
  const R1 sqrt_desc = sqrt(desc);
  R1       a_t       = -b - sqrt_desc;
  if (a_t < a * t_min) a_t = -b + sqrt_desc;
  if (a_t < a * t_min) return false; // too close/behind origin
  if (a_t > a * t_max) return false; // beyond z_max
  return true;
}

Option<ShapeIntersection> Sphere::intersect(const Ray &ray, R1 t_min, R1 t_max) const {
  const R1 a    = ray.u % ray.u;
  const R1 b    = ray.u % ray.o;
  const R1 c    = ray.o % ray.o - 1;
  const R1 desc = b * b - a * c;
  if (desc <= 0) return {}; // ray misses
  const R1 sqrt_desc = sqrt(desc);
  R1       a_t       = -b - sqrt_desc;
  if (a_t < a * t_min) a_t = -b + sqrt_desc;
  if (a_t < a * t_min) return {}; // too close/behind origin
  if (a_t > a * t_max) return {}; // beyond z_max

  const R1 t = a_t / a;
  const R3 p = ray(t);

  // theta, phi parameterization of p
  const R1   cos_theta = clamp(-1, p.z, 1);
  const R1   theta     = acos(cos_theta);
  const R1   phi       = clamp(-PI, atan2f(p.y, p.x), PI);
  const bool exiting   = p % ray.u > 0;

  return {t, R2(phi, theta), p, p, exiting};
}

// *********************************************************************************************
/// @section plane implementation
/// TODO: plane surface sampling

bool Plane::intersectBool(const Ray &ray, R1 t_min, R1 t_max) const {
  return static_cast<bool>(intersect(ray, t_min, t_max));
}
Option<ShapeIntersection> Plane::intersect(const Ray &ray, R1 t_min, R1 t_max) const {
  if (ray.u.z == 0.f) { return {}; } // parallel to plane
  const R1 t = -ray.o.z / ray.u.z;
  if (t < t_min || t > t_max) { return {}; } // t outside of requested range

  R3 p = ray(t);
  p.z  = 0;
  if (abs(p.x) > 1.f || abs(p.y) > 1.f) { return {}; } // doesn't hit plane
  const R1   u = 0.5 * (p.x + 1);
  const R1   v = 0.5 * (p.y + 1);
  const Nrm3 n = {0, 0, sign(ray.o.z)}; // normal always points towards ray origin
  return {t, R2(u, v), p, n, false};
}

// *********************************************************************************************
/// @section triangle implementation
/// TODO: triangle member function implementations

} // namespace eos