// *********************************************************************************************
/// @file shapes.hpp
/// @version 0.5
/// @date 2026-08-01
/// @author Kyle Webster
/// @brief Shape interface and definitions
// ***************************************
#pragma once

#include "base/numeric.hpp"
#include "base/spatial.hpp"
#include "base/utils.hpp"
#include "interface/intersectable.h"
#include "interface/surfacesampleable.h"

namespace eos {

// *********************************************************************************************
/// @section Shape-related structs

/// @brief information at shape intersection
struct ShapeIntersection {
  R1   t;  ///< distance from ray-origin to hit point
  R2   uv; ///< parametric coordinates of p
  Pnt3 p;  ///< intersection point on shape's surface
};

/// @brief shape sample information
struct ShapeSample {
  R1   pdf; ///< area measure pdf of p
  R2   uv;  ///< parametric coordinates of p
  Pnt3 p;   ///< point on shape's surface
};

// *********************************************************************************************
/// @section Shape interface and definitions
/// TODO: surface sampling

/// @brief Shape interface
class Shape
    : public Intersectable<ShapeIntersection> /*, public SurfaceSampleable<ShapeSample>*/ {
public:
  virtual ~Shape() = default;

  virtual Nrm3 normal(const R2 &uv) const = 0; ///< normal vector at uv
  virtual Vec3 dpdv(const R2 &uv) const   = 0; ///< bitangent vector at uv
};

// *********************************************************************************************
/// @subsection shape definitions

/// @brief unit sphere
struct Sphere : public Shape {
  force_inline Nrm3 normal(const R2 &uv) const override {
    return {sin(uv.y) * cos(uv.x), sin(uv.y) * sin(uv.x), cos(uv.y)};
  }
  force_inline Vec3 dpdv(const R2 &uv) const override {
    return {cos(uv.y) * cos(uv.x), cos(uv.y) * sin(uv.x), -sin(uv.y)};
  }

  constexpr Bounds          bounds() const override { return {{-1, -1, -1}, {1, 1, 1}}; }
  bool                      intersectBool(const Ray &ray, R1 t_min, R1 t_max) const override;
  Option<ShapeIntersection> intersect(const Ray &ray, R1 t_min, R1 t_max) const override;
};

/// @brief unit plane: [-1,1]x[-1,1]
struct Plane : public Shape {
  force_inline Nrm3 normal(const R2 &uv) const override { return {0, 0, 1}; }
  force_inline Vec3 dpdv(const R2 &uv) const override { return {0, 1, 0}; }

  constexpr Bounds          bounds() const override { return {{-1, -1, 0}, {1, 1, 0}}; }
  bool                      intersectBool(const Ray &ray, R1 t_min, R1 t_max) const override;
  Option<ShapeIntersection> intersect(const Ray &ray, R1 t_min, R1 t_max) const override;
};

/// @brief Triangle in 3d space
struct Triangle : public Shape {
  Pnt3 v0, v1, v2; ///< vertices
};

} // namespace eos
