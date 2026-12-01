// *********************************************************************************************
/// @file shapes.cpp
/// @version 0.11
/// @date 2026-11-05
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
  assert(t >= t_min);
  const R3 p = ray(t);

  // theta, phi parameterization of p
  const R1   cos_theta = clamp(-1, p.z, 1);
  const R1   u         = (clamp(-PI, atan2f(p.y, p.x), PI) + PI) * INV_2PI;
  const R1   v         = acos(cos_theta) * INV_PI;
  const bool exiting   = p % ray.u > 0;

  return {t, R2(u, v), p, p, dpdv({u, v}), exiting, exiting};
}

// *********************************************************************************************
/// @section disk implementation

bool Disk::intersectBool(const Ray &ray, R1 t_min, R1 t_max) const {
  const R1 inv_u = safeInv(ray.u.z);
  const R1 t     = -ray.o.z * inv_u;
  if (t < t_min || t > t_max) { return false; }
  const R1 r2 = ray(t).normSquared();
  return r2 < 1;
}

Option<ShapeIntersection> Disk::intersect(const Ray &ray, R1 t_min, R1 t_max) const {
  const R1 inv_u = safeInv(ray.u.z);
  const R1 t     = -ray.o.z * inv_u;
  if (t < t_min || t > t_max) { return {}; } // t outside of requested range

  R3 p = ray(t);
  p.z  = 0;
  if (p.x * p.x + p.y * p.y > 1.f) { return {}; } // doesn't hit disk
  const R1   u = (clamp(-PI, atan2f(p.y, p.x), PI) + PI) * INV_2PI;
  const R1   v = sqrt(p.x * p.x + p.y * p.y);
  const Nrm3 n = {0, 0, sign(ray.o.z)}; // normal always points towards ray origin
  assert(t >= t_min);
  const Vec3 dpdv = v > 0 ? Vec3(p.x / v, p.y / v, 0) : Vec3(1, 0, 0);
  return {t, R2(u, v), p, n, dpdv, false, ray.u.z > 0};
}

Option<ShapeSample> Disk::sampleVisibleSurface(const Pnt3 &p, const R2 &U) const {
  if (p.z == 0) { return {}; }
  const Pnt3 x    = R3(sampleDiskUniform(1, U), 0);
  const R1   cosu = (p - x).normalized().z;
  return {pdfDiskUniform(1), cosu, x, R3(0, 0, 1)};
}

R1 Disk::pdfVisibleSurface(const Pnt3 &p, const Vec3 &w) const {
  return pdfDiskUniform(1);
}

SurfaceSample Disk::sampleSurface(const R2 &U) const {
  const Pnt3 p = R3(sampleDiskUniform(1, U), 0);
  return {p, Basis::axes};
}

// *********************************************************************************************
/// @section plane implementation
/// TODO: plane surface sampling

bool Plane::intersectBool(const Ray &ray, R1 t_min, R1 t_max) const {
  const R1 inv_u = safeInv(ray.u.z);
  const R1 t     = -ray.o.z * inv_u;
  if (t < t_min || t > t_max) { return false; }
  const Pnt3 p = ray(t);
  return abs(p.x) <= 1 && abs(p.y) <= 1;
}

Option<ShapeIntersection> Plane::intersect(const Ray &ray, R1 t_min, R1 t_max) const {
  const R1 inv_u = safeInv(ray.u.z);
  const R1 t     = -ray.o.z * inv_u;
  if (t < t_min || t > t_max) { return {}; } // t outside of requested range

  R3 p = ray(t);
  p.z  = 0;
  if (abs(p.x) > 1.f || abs(p.y) > 1.f) { return {}; } // doesn't hit plane
  const R1   u = 0.5 * (p.x + 1);
  const R1   v = 0.5 * (p.y + 1);
  const Nrm3 n = {0, 0, sign(ray.o.z)}; // normal always points towards ray origin
  assert(t >= t_min);
  return {t, R2(u, v), p, n, dpdv(), false, ray.u.z > 0};
}

// *********************************************************************************************
/// @section cube implementation

bool Cube::intersectBool(const Ray &ray, R1 t_min, R1 t_max) const {
  R3       inv_u = {safeInv(ray.u.x), safeInv(ray.u.y), safeInv(ray.u.z)};
  const R3 o     = ray.o;
  R1       t_0x  = (-1 - o.x) * inv_u.x;
  R1       t_1x  = (1 - o.x) * inv_u.x;
  if (t_0x > t_1x) std::swap(t_0x, t_1x);
  R1 t_0y = (-1 - o.y) * inv_u.y;
  R1 t_1y = (1 - o.y) * inv_u.y;
  if (t_0y > t_1y) std::swap(t_0y, t_1y);
  R1 t_0z = (-1 - o.z) * inv_u.z;
  R1 t_1z = (1 - o.z) * inv_u.z;
  if (t_0z > t_1z) std::swap(t_0z, t_1z);
  const R1 t_near = max(t_min, t_0x, t_0y, t_0z);
  const R1 t_far  = min(t_max, t_1x, t_1y, t_1z);
  return t_near < t_far;
}

Option<ShapeIntersection> Cube::intersect(const Ray &ray, R1 t_min, R1 t_max) const {
  const R3 inv_u = {safeInv(ray.u.x), safeInv(ray.u.y), safeInv(ray.u.z)};
  const R3 o     = ray.o;
  R1       t_0x  = (-1 - o.x) * inv_u.x;
  R1       t_1x  = (1 - o.x) * inv_u.x;
  if (t_0x > t_1x) std::swap(t_0x, t_1x);
  R1 t_0y = (-1 - o.y) * inv_u.y;
  R1 t_1y = (1 - o.y) * inv_u.y;
  if (t_0y > t_1y) std::swap(t_0y, t_1y);
  R1 t_0z = (-1 - o.z) * inv_u.z;
  R1 t_1z = (1 - o.z) * inv_u.z;
  if (t_0z > t_1z) std::swap(t_0z, t_1z);
  const R1 t_near = max(t_min, t_0x, t_0y, t_0z);
  const R1 t_far  = min(t_max, t_1x, t_1y, t_1z);
  if (t_near >= t_far) return {};       // misses
  const bool exiting = t_near == t_min; // origin already past every entry plane
  const R1   t       = exiting ? max(t_min, t_far) : t_near; // choose closest intersection
  const R3   p       = ray(t);
  assert(t >= t_min);
  return {t, uv(p), p, normal(p), dpdv(p), exiting, exiting};
}

// *********************************************************************************************
/// @section triangle implementation

bool Triangle::intersectBool(const Ray &ray, R1 t_min, R1 t_max) const {
  const Vec3 e0  = v1 - v0;
  const Vec3 e2  = v0 - v2;
  const Nrm3 n   = e2 ^ e0;
  const R1   det = ray.u % n;
  if (abs(det) <= R1_EPS * ray.u.norm() * n.norm()) [[unlikely]] { return false; }

  const R3 mr = ray.o ^ ray.u;
  const R3 m0 = v0 ^ e0;
  const R1 s0 = ray.u % m0 + e0 % mr;
  if (s0 * det < 0) { return false; }
  const R3 e1 = v2 - v1;
  const R3 m1 = v1 ^ e1;
  const R1 s1 = ray.u % m1 + e1 % mr;
  if (s1 * det < 0) { return false; }
  const R3 m2 = v2 ^ e2;
  const R1 s2 = ray.u % m2 + e2 % mr;
  if (s2 * det < 0) { return false; }
  if (s0 + s1 + s2 == 0) { return false; }

  const R1 inv_det = 1.f / det;
  const R1 t       = inv_det * n % (v0 - ray.o);
  if (t < t_min || t > t_max) { return false; }
  return true;
}

Option<ShapeIntersection> Triangle::intersect(const Ray &ray, R1 t_min, R1 t_max) const {
  const Vec3 e0  = v1 - v0;
  const Vec3 e2  = v0 - v2;
  const Nrm3 n   = e2 ^ e0;
  const R1   det = ray.u % n;
  if (abs(det) <= R1_EPS * ray.u.norm() * n.norm()) [[unlikely]] { return {}; }

  const R3 mr = ray.o ^ ray.u;
  const R3 m0 = v0 ^ e0;
  const R1 s0 = ray.u % m0 + e0 % mr;
  if (s0 * det < 0) { return {}; }
  const R3 e1 = v2 - v1;
  const R3 m1 = v1 ^ e1;
  const R1 s1 = ray.u % m1 + e1 % mr;
  if (s1 * det < 0) { return {}; }
  const R3 m2 = v2 ^ e2;
  const R1 s2 = ray.u % m2 + e2 % mr;
  if (s2 * det < 0) { return {}; }
  if (s0 + s1 + s2 == 0) { return {}; }

  const R1 inv_det = 1.f / det;
  const R1 t       = inv_det * n % (v0 - ray.o);
  if (t < t_min || t > t_max) { return {}; }

  const R3   bary     = {s1 * inv_det, s2 * inv_det, s0 * inv_det};
  const R2   uv       = interpVt(bary);
  const bool backface = ray.u % n > 0;
  return {t, uv, ray(t), n.normalized(), bitangent(bary), backface, backface};
}

} // namespace eos
