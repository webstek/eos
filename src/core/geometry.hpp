// *********************************************************************************************
/// @file geometry.hpp
/// @version 0.5
/// @date 2026-08-04
/// @author Kyle Webster
/// @brief Geometry definitions
// ****************************
#pragma once

#include "base/transform.hpp"
#include "core/shapes.hpp"
#include "interface/intersectable.h"

#include <memory>

namespace eos {

/// @brief Information at geometry intersection
struct GeometryIntersection {
  R1   t;       ///< distance along ray to p
  R2   uv;      ///< parametric coordinates of p
  Pnt3 p;       ///< point of interaction
  Nrm3 n;       ///< geometric normal at p
  Vec3 dpdu;    ///< tangent vector at p
  Vec3 dpdv;    ///< bitangent vector at p
  bool exiting; ///< true if ray originates from the geometry's interior

  inline Nrm3 N(const Vec3 &w) const { return n % w < 0 ? -n : n; } ///< normal pointing to w
  inline Vec3 toLocal(const Vec3 &u) const { return {dpdu % u, dpdv % u, n % u}; }
  inline Vec3 toWorld(const Vec3 &w) const { return dpdu * w.x + dpdv * w.y + n * w.z; }

  /// @brief applies a forward transformation to member variables
  inline GeometryIntersection transformForward(const Transform &T) const {
    return {t, uv, T.forwardPnt(p), T.forwardNrm(n).normalized(),
        T.forwardVec(dpdu).normalized(), T.forwardVec(dpdv).normalized(), exiting};
  }
};

/// @brief Geometry interface
class Geometry : public Intersectable<GeometryIntersection> {
public:
  bool closed; ///< true if geometry is closed and has an interior

  virtual ~Geometry() = default;
};

/// @brief simple geometry composed of a single shape
class ShapeGeometry : public Geometry {
  std::unique_ptr<Shape> shape;

public:
  ShapeGeometry(std::unique_ptr<Shape> _shape) : shape(std::move(_shape)) {
    closed = shape->closed;
  }

  inline Bounds bounds() const override { return shape->bounds(); }
  inline bool   intersectBool(const Ray &ray, R1 t_min, R1 t_max) const override {
    return shape->intersectBool(ray, t_min, t_max);
  };
  Option<GeometryIntersection> intersect(const Ray &ray, R1 t_min, R1 t_max) const override;
};

/// @brief mesh geometry
class MeshGeometry : public Geometry {};

} // namespace eos
