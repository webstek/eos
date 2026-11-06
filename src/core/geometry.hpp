// *********************************************************************************************
/// @file geometry.hpp
/// @version 0.10
/// @date 2026-11-05
/// @author Kyle Webster
/// @brief Geometry definitions
// ****************************
#pragma once

#include "base/transform.hpp"
#include "core/meshes.hpp"
#include "core/shapes.hpp"
#include "interface/intersectable.h"
#include "interface/surfacesampleable.h"

#include <memory>

namespace eos {

// *********************************************************************************************
/// @section geometry related structs

/// @brief information at geometry intersection
struct GeometryIntersection {
  R1   t;        ///< distance along ray to p
  R2   uv;       ///< parametric coordinates of p
  Pnt3 p;        ///< point of interaction
  Nrm3 n;        ///< geometric normal at p
  Vec3 dpdu;     ///< tangent vector at p
  Vec3 dpdv;     ///< bitangent vector at p
  bool exiting;  ///< true if ray originates from the geometry's interior
  bool backface; ///< true if intersection is with front-face

  inline Nrm3  N(const Vec3 &u) const { return n % u < 0 ? -n : n; } ///< normal pointing to u
  inline Vec3  toLocal(const Vec3 &u) const { return {dpdu % u, dpdv % u, n % u}; }
  inline Vec3  toWorld(const Vec3 &w) const { return dpdu * w.x + dpdv * w.y + n * w.z; }
  inline Basis basis() const { return Basis(dpdu, dpdv, n); }

  /// @brief applies a forward transformation to member variables
  inline GeometryIntersection transformForward(const Transform &T) const {
    return {t, uv, T.forwardPnt(p), T.forwardNrm(n).normalized(),
      T.forwardVec(dpdu).normalized(), T.forwardVec(dpdv).normalized(), exiting, backface};
  }
};

/// @brief information from visible surface (geometry) sample
struct GeometrySample {
  R1   pdf;    ///< area-measure pdf
  R1   cosine; ///< cosine of angle between n and direction from p to ctx.p
  Pnt3 p;      ///< sampled point
  Nrm3 n;      ///< normal at p

  GeometrySample(const ShapeSample &ss) : pdf(ss.pdf), cosine(ss.cosine), p(ss.p), n(ss.n) {}
};

// *********************************************************************************************
/// @section geometry interface and definitions

/// @brief Geometry interface
class Geometry : public Intersectable<GeometryIntersection>,
                 public SurfaceSampleable<GeometrySample> {
public:
  bool closed; ///< true if geometry is closed and has an interior

  virtual ~Geometry() = default;

  /// @brief returns one over the surface area of a transformed version of the geometry
  virtual R1 invSA(const Transform &T) const = 0;
};

/// @brief simple geometry composed of a single shape
class ShapeGeometry : public Geometry {
  std::unique_ptr<Shape> shape;

public:
  ShapeGeometry(std::unique_ptr<Shape> _shape) : shape(std::move(_shape)) {
    closed = shape->closed;
  }

  inline R1 invSA(const Transform &T) const override { return shape->invSA(T); }

  inline Option<GeometrySample> sampleVisibleSurface(
    const Pnt3 &p, const R2 &U) const override {
    const auto ss = shape->sampleVisibleSurface(p, U);
    if (!ss) { return {}; }
    return GeometrySample(ss.val);
  }
  inline R1 pdfVisibleSurface(const Pnt3 &p, const Vec3 &w) const override {
    return shape->pdfVisibleSurface(p, w);
  }
  inline SurfaceSample sampleSurface(const R2 &U) const override {
    return shape->sampleSurface(U);
  }

  inline Bounds bounds() const override { return shape->bounds(); }
  inline bool   intersectBool(const Ray &ray, R1 t_min, R1 t_max) const override {
    return shape->intersectBool(ray, t_min, t_max);
  };
  Option<GeometryIntersection> intersect(const Ray &ray, R1 t_min, R1 t_max) const override;
};

/// @brief mesh geometry
class MeshGeometry : public Geometry {
  std::unique_ptr<Mesh> mesh;

public:
  MeshGeometry(std::unique_ptr<Mesh> _mesh) : mesh(std::move(_mesh)) { closed = mesh->closed; }

  inline R1 invSA(const Transform &T) const override { return mesh->invSA(T); }

  inline Option<GeometrySample> sampleVisibleSurface(
    const Pnt3 &p, const R2 &U) const override {
    const auto mesh_sample = mesh->sampleVisibleSurface(p, U);
    if (!mesh_sample) { return {}; }
    return GeometrySample(mesh_sample.val);
  }

  inline R1 pdfVisibleSurface(const Pnt3 &p, const Vec3 &w) const override {
    return mesh->pdfVisibleSurface(p, w);
  }

  inline SurfaceSample sampleSurface(const R2 &U) const override {
    return mesh->sampleSurface(U);
  }

  inline Bounds bounds() const override { return mesh->bounds(); }
  inline bool   intersectBool(const Ray &ray, R1 t_min, R1 t_max) const override {
    return mesh->intersectBool(ray, t_min, t_max);
  }
  Option<GeometryIntersection> intersect(const Ray &ray, R1 t_min, R1 t_max) const override;
};

} // namespace eos
