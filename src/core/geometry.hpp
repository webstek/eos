// *********************************************************************************************
/// @file geometry.hpp
/// @version 0.2
/// @date 2026 July 6
/// @author Kyle Webster
/// @brief Geometry definitions
// ****************************
#pragma once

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
    return {t, uv, T.forward(p), T.forward(n), T.forward(dpdu), T.forward(dpdv),
        {T.forward(shading.n), T.forward(shading.dpdu), T.forward(shading.dpdv)}};
  }
};

/// @brief Geometry interface
class Geometry : public Intersectable<GeometryIntersection> {};

/// @brief simple geometry composed of a single shape
class ShapeGeometry : public Geometry {
  Shape shape;

  Bounds                       bounds() const { return shape.bounds(); }
  Option<GeometryIntersection> intersect(const Ray &ray, R1 t_min, R1 t_max) const;
  bool                         intersectBool(const Ray &ray, R1 t_min, R1 t_max) const;
};

/// @brief mesh geometry
class MeshGeometry : public Geometry {};

} // namespace eos
