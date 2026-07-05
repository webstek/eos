// *********************************************************************************************
/// @file geometry.hpp
/// @version 0.1
/// @date 2026 July 2
/// @author Kyle Webster
/// @brief Geometry definitions
// ****************************
#pragma once

namespace eos {

/// @brief Information at geometry intersection
struct GeometryIntersection {
  R1   t;    ///< distance along ray to p
  Pnt3 p;    ///< point of interaction
  Nrm3 n;    ///< geometric normal at p
  R2   uv;   ///< parametric coordinates of p
  Vec3 dpdu; ///< tangent vector at p
  Vec3 dpdv; ///< bitangent vector at p
  struct {
    Nrm3 n;
    Vec3 dpdu, dpdv;
  } shading; ///< shading basis
};

/// @brief Geometry interface
class Geometry : public Intersectable<GeometryIntersection> {};

/// @brief simple geometry composed of a single shape
class ShapeGeometry : public Geometry {};
/// @brief mesh geometry
class MeshGeometry : public Geometry {};

} // namespace eos
