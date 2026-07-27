// *********************************************************************************************
/// @file geometry.hpp
/// @version 0.3
/// @date 2026-07-25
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

  GeometryIntersection(R1 t, R2 uv, Pnt3 p) : t(t), uv(uv), p(p) {}
  GeometryIntersection(
      R1 t, R2 uv, Pnt3 p, Nrm3 n, Vec3 T, Vec3 B, Nrm3 s_n, Vec3 s_T, Vec3 s_B)
      : t(t), uv(uv), p(p), n(n), dpdu(T), dpdv(B) {
    shading.n    = s_n;
    shading.dpdu = s_T;
    shading.dpdv = s_B;
  }

  /// @brief applies a forward transformation to member variables
  GeometryIntersection transformForward(const Transform &T) const {
    return {t, uv, T.forwardPnt(p), T.forwardNrm(n), T.forwardVec(dpdu), T.forwardVec(dpdv),
        T.forwardNrm(shading.n), T.forwardVec(shading.dpdu), T.forwardVec(shading.dpdv)};
  }
};

/// @brief Geometry interface
class Geometry : public Intersectable<GeometryIntersection> {
public:
  virtual ~Geometry() = default;
};

/// @brief simple geometry composed of a single shape
class ShapeGeometry : public Geometry {
  std::unique_ptr<Shape> shape;

public:
  ShapeGeometry(std::unique_ptr<Shape> shape) : shape(std::move(shape)) {}

  inline Bounds bounds() const override { return shape->bounds(); }
  inline bool   intersectBool(const Ray &ray, R1 t_min, R1 t_max) const override {
    return shape->intersectBool(ray, t_min, t_max);
  };
  Option<GeometryIntersection> intersect(const Ray &ray, R1 t_min, R1 t_max) const override;
};

/// @brief mesh geometry
class MeshGeometry : public Geometry {};

} // namespace eos
