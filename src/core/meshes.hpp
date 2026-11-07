// *********************************************************************************************
/// @file meshes.hpp
/// @version 0.1
/// @date 2026-11-05
/// @author Kyle Webster
/// @brief Mesh interface and definitions
// **************************************
#pragma once

#include "base/numeric.hpp"
#include "base/spatial.hpp"
#include "base/transform.hpp"
#include "core/bvhs.hpp"
#include "core/shapes.hpp"
#include "interface/intersectable.h"
#include "interface/surfacesampleable.h"

#include <filesystem>
#include <vector>

namespace eos {

// *********************************************************************************************
/// @section Mesh-related structs

/// @brief trianglular element of a mesh
struct Tri {
  N3 v;  ///< indices into vertex array
  N3 vt; ///< indices into texture coordinate array
};

// *********************************************************************************************
/// @section Mesh interface and definitions

/// @brief geometry composed of smaller elements
class Mesh : public Intersectable<ShapeIntersection>, public SurfaceSampleable<ShapeSample> {
public:
  bool closed;

  virtual ~Mesh() = default;

  virtual R1 invSA(const Transform &T) const = 0;
};

// *********************************************************************************************
/// @subsection mesh definitions

class TriMesh : public Mesh {
  std::vector<Pnt3> v;     ///< vertices
  std::vector<R2>   vt;    ///< texture coordinates
  std::vector<Tri>  faces; ///< faces
  BinaryBVH         bvh;   ///< bounding volume hierarchy

  Triangle tri(u64 i) const {
    const auto &f = faces[i];
    return {v[f.v[0]], v[f.v[1]], v[f.v[2]], vt[f.vt[0]], vt[f.vt[1]], vt[f.vt[2]]};
  }

public:
  TriMesh(std::filesystem::path obj); ///< load trimesh from .obj file

  inline u64 Nf() const { return faces.size(); } ///< number of triangles

  R1 invSA(const Transform &T) const override;

  inline Bounds             bounds() const override { return bvh.bounds(); }
  bool                      intersectBool(const Ray &ray, R1 t_min, R1 t_max) const override;
  Option<ShapeIntersection> intersect(const Ray &ray, R1 t_min, R1 t_max) const override;

  Option<ShapeSample> sampleVisibleSurface(const Pnt3 &p, const R2 &U) const override;
  R1                  pdfVisibleSurface(const Pnt3 &p, const Vec3 &w) const override;
  SurfaceSample       sampleSurface(const R2 &U) const override;
};

} // namespace eos
