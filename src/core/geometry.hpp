// *********************************************************************************************
/// @file geometry.hpp
/// @version 0.2
/// @date 2026 July 6
/// @author Kyle Webster
/// @brief Geometry definitions
// ****************************
#pragma once

#include "core/shapes.hpp"
#include "interface/intersectable.h"

namespace eos {

/// @brief Information at geometry intersection
struct GeometryIntersection {
  R1   t;    ///< distance along ray to p
  R2   uv;   ///< parametric coordinates of p
  Pnt3 p;    ///< point of interaction
  Nrm3 n;    ///< geometric normal at p
  Vec3 dpdu; ///< tangent vector at p
  Vec3 dpdv; ///< bitangent vector at p
  struct {
    Nrm3 n;
    Vec3 dpdu, dpdv;
  } shading; ///< shading basis

  /// @brief applies a forward transformation to member variables
  GeometryIntersection transformForward(const Transform &T) const {
    return {t, uv, T.forwardPnt(p), T.forwardNrm(n), T.forwardVec(dpdu), T.forwardVec(dpdv),
        {T.forwardNrm(shading.n), T.forwardVec(shading.dpdu), T.forwardVec(shading.dpdv)}};
  }
};

/// @brief Geometry interface
class Geometry : public Intersectable<GeometryIntersection> {};

/// @brief simple geometry composed of a single shape
class ShapeGeometry : public Geometry {
  std::unique_ptr<Shape> shape;

public:
  ShapeGeometry(std::unique_ptr<Shape> shape) : shape(std::move(shape)) {}

  inline Bounds                bounds() const override { return shape->bounds(); }
  Option<GeometryIntersection> intersect(const Ray &ray, R1 t_min, R1 t_max) const override;
  bool                         intersectBool(const Ray &ray, R1 t_min, R1 t_max) const override;
};

/// @brief mesh geometry
class MeshGeometry : public Geometry {};

} // namespace eos
