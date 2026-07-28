// *********************************************************************************************
/// @file shapes.cpp
/// @version 0.2
/// @date 2026-07-28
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
  if (desc < 0) return false; // ray misses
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

  return {t, R2(phi, theta), p};
}

// *********************************************************************************************
/// @section plane implementation
/// TODO: plane member function implementations

bool Plane::intersectBool(const Ray &ray, R1 t_min, R1 t_max) const { return false; }
Option<ShapeIntersection> Plane::intersect(const Ray &ray, R1 t_min, R1 t_max) const {
  return {};
}

// *********************************************************************************************
/// @section triangle implementation
/// TODO: triangle member function implementations

} // namespace eos