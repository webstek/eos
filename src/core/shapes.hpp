// *********************************************************************************************
/// @file shapes.hpp
/// @version 0.12
/// @date 2026-09-22
/// @author Kyle Webster
/// @brief Shape interface and definitions
// ***************************************
#pragma once

#include "base/numeric.hpp"
#include "base/sampling.hpp"
#include "base/spatial.hpp"
#include "base/transform.hpp"
#include "base/utils.hpp"
#include "interface/intersectable.h"
#include "interface/surfacesampleable.h"

namespace eos {

// *********************************************************************************************
/// @section Shape-related structs

/// @brief information at shape intersection
struct ShapeIntersection {
  R1   t;        ///< distance from ray-origin to hit point
  R2   uv;       ///< parametric coordinates of p
  Pnt3 p;        ///< intersection point on shape's surface
  Nrm3 n;        ///< geometric normal at p
  Vec3 dpdv;     ///< bitangent at p
  bool exiting;  ///< true if ray comes from the shape's interior
  bool backface; ///< true if ray hits backface of the shape
};

/// @brief shape sample information
struct ShapeSample {
  R1   pdf;    ///< area measure pdf of p
  R1   cosine; ///< cosine of angle between n and ray from p to ctx.p
  Pnt3 p;      ///< point on shape's surface
  Nrm3 n;      ///< normal at p
};

// *********************************************************************************************
/// @section Shape interface and definitions

/// @brief Shape interface
class Shape : public Intersectable<ShapeIntersection>, public SurfaceSampleable<ShapeSample> {
public:
  bool closed; ///< true if shape has an interior

  virtual ~Shape() = default;

  virtual R1 invSA(const Transform &T) const = 0;
};

// *********************************************************************************************
/// @subsection shape definitions

/// @brief unit sphere
struct Sphere : public Shape {
  Sphere() { closed = true; }

  inline R1 invSA(const Transform &T) const override {
    constexpr R1 p  = 1.6075;
    constexpr R1 hp = p / 2; // a, b, c are squared semi-axes
    const R1     a  = T.x.normSquared();
    const R1     b  = T.y.normSquared();
    const R1     c  = T.z.normSquared();
    return INV_4PI * pow((pow(a * b, hp) + pow(a * c, hp) + pow(b * c, hp)) / 3, -1 / p);
  }

  inline Bounds bounds() const override { return {{-1, -1, -1}, {1, 1, 1}}; }

  bool                      intersectBool(const Ray &ray, R1 t_min, R1 t_max) const override;
  Option<ShapeIntersection> intersect(const Ray &ray, R1 t_min, R1 t_max) const override;

  /// TODO: solid-angle sampling for spheres
  inline Option<ShapeSample> sampleVisibleSurface(const Pnt3 &p, const R2 &U) const override {
    const Pnt3 x    = sampleUnitSphereUniform(U);
    const R1   cosu = x % (p - x).normalized();
    if (cosu <= 0 && p % p > 1) { return {}; } // backface-occlusion outside of shape
    return {INV_4PI, cosu, x, x};
  }
  inline R1 pdfVisibleSurface(const Pnt3 &p, const Vec3 &w) const override {
    return pdfUnitSphereUniform();
  }
  inline SurfaceSample sampleSurface(const R2 &U) const override {
    const Pnt3 p         = sampleUnitSphereUniform(U);
    const Nrm3 n         = p;
    const R1   cos_theta = clamp(-1, p.z, 1);
    const R1   phi       = atan2f(p.y, p.x);
    const Vec3 v         = {cos_theta * cos(phi), cos_theta * sin(phi), -sin(acos(cos_theta))};
    return {p, {v ^ n, v, n}};
  }

private:
  inline Vec3 dpdv(const R2 &uv) const {
    const R1 phi   = uv.x * 2 * PI - PI;
    const R1 theta = uv.y * PI;
    return {cos(theta) * cos(phi), cos(theta) * sin(phi), -sin(theta)};
  }
};

/// @brief unit disk: radius 1
struct Disk : public Shape {
  Disk() { closed = false; }

  inline R1 invSA(const Transform &T) const override {
    const R1 a = T.x.normSquared();
    const R1 b = T.y.normSquared();
    return INV_PI / sqrt(a * b);
  }

  inline Bounds bounds() const override { return {{-1, -1, 0}, {1, 1, 0}}; }

  bool                      intersectBool(const Ray &ray, R1 t_min, R1 t_max) const override;
  Option<ShapeIntersection> intersect(const Ray &ray, R1 t_min, R1 t_max) const override;

  Option<ShapeSample> sampleVisibleSurface(const Pnt3 &p, const R2 &U) const override;
  R1                  pdfVisibleSurface(const Pnt3 &p, const Vec3 &w) const override;
  SurfaceSample       sampleSurface(const R2 &U) const override;
};

/// @brief unit plane: [-1,1]x[-1,1]
struct Plane : public Shape {
  Plane() { closed = false; }

  inline R1 invSA(const Transform &T) const override {
    const R1 a = T.x.normSquared();
    const R1 b = T.y.normSquared();
    return 0.25 / sqrt(a * b);
  }

  inline Bounds bounds() const override { return {{-1, -1, 0}, {1, 1, 0}}; }

  bool                      intersectBool(const Ray &ray, R1 t_min, R1 t_max) const override;
  Option<ShapeIntersection> intersect(const Ray &ray, R1 t_min, R1 t_max) const override;

  inline Option<ShapeSample> sampleVisibleSurface(const Pnt3 &p, const R2 &U) const override {
    if (p.z == 0) { return {}; }
    const Pnt3 x    = R3(2 * U - 1, 0);
    const R1   cosu = (p - x).normalized().z;
    return {0.25f, cosu, x, R3(0, 0, 1)};
  }
  inline R1 pdfVisibleSurface(const Pnt3 &p, const Vec3 &w) const override { return 0.25; }
  inline SurfaceSample sampleSurface(const R2 &U) const override {
    const Pnt3 p = R3(2 * U - 1, 0);
    return {p, {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}}};
  }

private:
  inline Vec3 dpdv() const { return {0, 1, 0}; }
};

/// @brief unit cube: [-1,1]^3
/// @details
/// uv mapped by unwrapping:
/// [+z]      [-x] [-y]
/// [+x] [+y]      [-z]
/// +x -> [0,1/4)   x [0,1/2)
/// +y -> [1/4,1/2) x [0,1/2)
/// +z -> [0,1/4)   x [1/2,1)
/// -x -> [1/2,3/4) x [1/2,1)
/// -y -> [3/4,1)   x [1/2,1)
/// -z -> [3/4,1)   x [0,1/2)
struct Cube : public Shape {
  Cube() { closed = true; }

  inline R1 invSA(const Transform &T) const override {
    const R1 a = T.x.normSquared();
    const R1 b = T.y.normSquared();
    const R1 c = T.z.normSquared();
    return 0.125 / (sqrt(a * b) + sqrt(a * c) + sqrt(b * c));
  }

  inline Bounds bounds() const override { return {{-1, -1, -1}, {1, 1, 1}}; }

  bool                      intersectBool(const Ray &ray, R1 t_min, R1 t_max) const override;
  Option<ShapeIntersection> intersect(const Ray &ray, R1 t_min, R1 t_max) const override;

  inline Option<ShapeSample> sampleVisibleSurface(const Pnt3 &p, const R2 &U) const override {
    const Pnt3 x      = Cube::p(U);
    const Nrm3 n      = normal(x);
    const R1   cosu   = n % (p - x).normalized();
    const bool inside = abs(p.x) < 1 && abs(p.y) < 1 && abs(p.z) < 1;
    if (cosu <= 0 && !inside) { return {}; } // backface culling outside of cube
    return {1.f / 24, cosu, x, n};
  }
  inline R1 pdfVisibleSurface(const Pnt3 &p, const Vec3 &w) const override { return 1.f / 24; }
  inline SurfaceSample sampleSurface(const R2 &U) const override {
    const Pnt3 p = Cube::p(U);
    Nrm3       n = normal(p);
    Vec3       v = dpdv(p);
    return {p, {v ^ n, v, n}};
  }

private:
  inline Nrm3 normal(const Pnt3 &p) const {
    const R1 abs_x = abs(p.x);
    const R1 abs_y = abs(p.y);
    const R1 abs_z = abs(p.z);
    if (abs_x > abs_y && abs_x > abs_z) { // x
      return {sign(p.x), 0, 0};
    } else if (abs_y > abs_z) { // y
      return {0, sign(p.y), 0};
    } else { // z
      return {0, 0, sign(p.z)};
    }
  }
  inline Vec3 dpdv(const Pnt3 &p) const {
    const R1 abs_x = abs(p.x);
    const R1 abs_y = abs(p.y);
    const R1 abs_z = abs(p.z);
    if (abs_x > abs_y && abs_x > abs_z) { // x
      return {0, 0, 1};
    } else if (abs_y > abs_z) { // y
      return {0, 0, 1};
    } else { // z
      return {0, 1, 0};
    }
  }
  inline R2 uv(const Pnt3 &p) const {
    const R1 abs_x = abs(p.x);
    const R1 abs_y = abs(p.y);
    const R1 abs_z = abs(p.z);
    if (abs_x > abs_y && abs_x > abs_z) {
      if (p.x > 0) { // +x
        return {(p.y + 1) / 8, (p.z + 1) / 4};
      } else { // -x
        return {(p.y + 1) / 8 + 0.5f + R1_EPS, (p.z + 1) / 4 + 0.5f};
      }
    } else if (abs_y > abs_z) {
      if (p.y > 0) { // +y
        return {(p.x + 1) / 8 + 0.25f, (p.z + 1) / 4};
      } else { // -y
        return {(p.x + 1) / 8 + 0.75f, (p.z + 1) / 4 + 0.5f};
      }
    } else {
      if (p.z > 0) { // +z
        return {(p.x + 1) / 8, (p.y + 1) / 4 + 0.5f};
      } else { // -z
        return {(p.x + 1) / 8 + 0.75f, (p.y + 1) / 4};
      }
    }
  }
  inline Pnt3 p(const R2 &uv) const {
    if (uv.x <= 0.5) {
      if (uv.x <= 0.25 && uv.y < 0.5) { return {1, uv.x * 8 - 1, uv.y * 4 - 1}; } // +x
      if (uv.x > 0.25 && uv.y <= 0.5) {                                           // +y
        return {(uv.x - 0.25f) * 8 - 1, 1, uv.y * 4 - 1};
      }
      if (uv.x <= 0.25 && uv.y >= 0.5) {
        return {uv.x * 8 - 1, (uv.y - 0.5f) * 4 - 1, 1};
      } // +z
    } else {
      if (uv.x < 0.75 && uv.y >= 0.5) { // -x
        return {-1, (uv.x - 0.5f) * 8 - 1, (uv.y - 0.5f) * 4 - 1};
      }
      if (uv.x >= 0.75 && uv.y >= 0.5) { // -y
        return {(uv.x - 0.75f) * 8 - 1, -1, (uv.y - 0.5f) * 4 - 1};
      }
      if (uv.x >= 0.75 && uv.y < 0.5) { // -z
        return {(uv.x - 0.75f) * 8 - 1, (uv.y) * 4 - 1, -1};
      }
    }
    assert(false && "p(uv) called from unallowed uv");
    return {0, 0, 0};
  }
};

// *********************************************************************************************
/// @section triangle struct and routines

/// @brief minimal triangle data
struct Triangle {
  Pnt3   v0, v1, v2;
  R2     vt0, vt1, vt2;
  Bounds bnd;

  inline Bounds bounds() const {
    Bounds bnd;
    bnd += v0;
    bnd += v1;
    bnd += v2;
    return bnd;
  }

  bool                      intersectBool(const Ray &ray, R1 t_min, R1 t_max) const;
  Option<ShapeIntersection> intersect(const Ray &ray, R1 t_min, R1 t_max) const;

private:
  inline R2   interpVt(const R3 &b) const { return vt0 * b[0] + vt1 * b[1] + vt2 * b[2]; }
  inline Vec3 bitangent(const R3 &) const {
    const R2   duv02 = vt0 - vt2;
    const R2   duv12 = vt1 - vt2;
    const Vec3 dp02  = v0 - v2;
    const Vec3 dp12  = v1 - v2;
    const R1   det   = duv02 ^ duv12; // 2D cross product
    // degenerate or missing uvs: fall back to an arbitrary in-plane direction
    if (abs(det) < R1_EPS) [[unlikely]] { return (v1 - v0).normalized(); }
    return ((dp12 * duv02.x - dp02 * duv12.x) / det).normalized();
  }
};

} // namespace eos
