// *********************************************************************************************
/// @file shapes.hpp
/// @version 0.1
/// @date 2026 June 29
/// @author Kyle Webster
/// @brief Shape interface and definitions
// ***************************************
#pragma once

#include "base/numeric.hpp"
#include "base/spatial.hpp"
#include "base/utiltypes.hpp"

namespace eos {

// *********************************************************************************************
/// @section Shape-related structs

struct ShapeHit {
  Pnt3 p;  ///< object-space hit point
  R2   uv; ///< parametric coordinates of p
}

/// @brief
struct ShapeIntrsec {
  R1       t_hit; ///< distance from ray-origin to hit point
  ShapeHit hit;   ///< hit info
};

struct ShapeSample {
  R1       pdf; ///< pdf of p
  ShapeHit hit; ///< hit info
};

struct ShapeSampleCtx {
  Pnt3 p;  ///< point solid-angle sample is from
  Nrm3 n;  ///< geometric normal at p
  Nrm3 ns; ///< shading normal at p
};

// *********************************************************************************************
/// @section Shape interface and definitions

/// @brief Shape interface
class Shape {
public:
  virtual ~Shape() = default;

  /// @brief returns the closest intersection with the shape
  virtual Option<ShapeIntrsec> intersect(const Ray &r, R1 tmin, R1 tmax) const = 0;
  /// @brief returns true if the ray intersects the shape at all
  virtual bool                 boolIntersect(const Ray &r, R1 tmin, R1 tmax) const = 0;
  /// @brief samples a point on the shape's surface
  virtual Option<ShapeSample>  sampleSurface(const R2 &xi) const = 0;
  /// @brief pdf of the shape's surface sampling routine
  virtual R1                   pdfSurface(/* TODO */) const = 0;
  /// @brief samples a point on the shape's surface using solid angle
  virtual Option<ShapeSample>  sampleAngle(const ShapeSampleCtx &ctx, const R2 &xi) const = 0;
  /// @brief pdf of the shape's solid angle sampling routine
  virtual R1                   pdfAngle(/* TODO */) const = 0;

  /// @brief total surface area of the shape
  virtual inline R1     area() const = 0;
  /// @brief bounds of the shape
  virtual inline Bounds bounds() const = 0;
}

/// @brief Unit sphere
class Sphere {
};
/// @brief Plane of sidelength 2 at the origin
class Plane {};
/// @brief Triangle in 3d space
class Triangle {
  Pnt3 v0, v1, v2; ///< vertices
};
/// @brief Rectangular prism bounded by points min and max
class Box {
  Pnt3 min, max; ///< bounds
};

} // namespace eos
