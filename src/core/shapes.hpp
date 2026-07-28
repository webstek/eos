// *********************************************************************************************
/// @file shapes.hpp
/// @version 0.3
/// @date 2026-07-28
/// @author Kyle Webster
/// @brief Shape interface and definitions
// ***************************************
#pragma once

#include "base/numeric.hpp"
#include "base/spatial.hpp"
#include "base/utils.hpp"
#include "interface/intersectable.h"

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

/// TODO: refactor shape sampling into SurfaceSampleable interface
/// @brief context for a shape sample
struct ShapeSampleCtx {
  Pnt3         p; ///< point that the shape sample is from
  Option<Nrm3> n; ///< shading normal at p
};

// *********************************************************************************************
/// @section Shape interface and definitions

/// @brief Shape interface
class Shape : public Intersectable<ShapeIntersection> {
public:
  virtual ~Shape() = default;

  /// @brief samples a point on the shape's visible surface with area measure pdf
  virtual Option<ShapeSample> sampleSurface(const ShapeSampleCtx &ctx, const R2 &U) const = 0;
  /// @brief area measure pdf of the shape's visible surface sampling routine
  virtual R1                  pdfSurface(const ShapeSampleCtx &ctx, const R2 &U) const = 0;
};

// *********************************************************************************************
/// @subsection shape definitions

/// @brief unit sphere
struct Sphere : public Shape {
  constexpr Bounds          bounds() const override { return {{-1, -1, -1}, {1, 1, 1}}; }
  bool                      intersectBool(const Ray &ray, R1 t_min, R1 t_max) const override;
  Option<ShapeIntersection> intersect(const Ray &ray, R1 t_min, R1 t_max) const override;
};

/// @brief unit plane: [-1,1]x[-1,1]
struct Plane : public Shape {
  constexpr Bounds          bounds() const override { return {{-1, -1, 0}, {1, 1, 0}}; }
  bool                      intersectBool(const Ray &ray, R1 t_min, R1 t_max) const override;
  Option<ShapeIntersection> intersect(const Ray &ray, R1 t_min, R1 t_max) const override;
};

/// @brief Triangle in 3d space
struct Triangle : public Shape {
  Pnt3 v0, v1, v2; ///< vertices
};

} // namespace eos
