// *********************************************************************************************
/// @file meshes.cpp
/// @version 0.1
/// @date 2026-11-05
/// @author Kyle Webster
/// @brief Mesh implementations
// ****************************

#include "core/meshes.hpp"

#include <fstream>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>

namespace eos {

// *********************************************************************************************
/// @section trimesh implementation

/// @brief parsing utilities
namespace {

/// @brief vertex/texcoord index pair for one face corner
struct ObjCorner {
  u32 v  = 0;
  u32 vt = 0; ///< 0 if absent
};

/// @brief resolves a 1-based (or negative/relative) OBJ index to a 0-based index
inline u32 resolveIndex(long idx, size_t n) {
  if (idx > 0 && size_t(idx) <= n) return u32(idx - 1);
  if (idx < 0 && size_t(-idx) <= n) return u32(long(n) + idx);
  throw std::runtime_error("obj: index out of range");
}

/// @brief parses a face corner token: "v", "v/vt", "v//vn" or "v/vt/vn"
inline ObjCorner parseCorner(const std::string &tok, size_t nv, size_t nvt) {
  ObjCorner c;
  size_t    s1 = tok.find('/');
  c.v          = resolveIndex(std::stol(tok.substr(0, s1)), nv);
  if (s1 == std::string::npos) return c;

  size_t      s2 = tok.find('/', s1 + 1);
  std::string vt =
    tok.substr(s1 + 1, s2 == std::string::npos ? std::string::npos : s2 - s1 - 1);
  if (!vt.empty()) c.vt = resolveIndex(std::stol(vt), nvt);
  return c;
}

} // namespace

TriMesh::TriMesh(std::filesystem::path obj) {
  std::ifstream file(obj);
  if (!file) throw std::runtime_error("obj: could not open " + obj.string());

  std::string line;
  u64         lineNo = 0;
  while (std::getline(file, line)) {
    ++lineNo;
    const std::string where = obj.string() + ":" + std::to_string(lineNo);

    std::istringstream ss(line);
    std::string        key;
    if (!(ss >> key) || key[0] == '#') continue; // blank line or comment

    if (key == "v") {
      Pnt3 p;
      ss >> p.x >> p.y >> p.z;
      v.push_back(p);
    } else if (key == "vt") {
      R2 uv;
      ss >> uv.x >> uv.y;
      vt.push_back(uv);
      // } else if (key == "vn") { // vertex normals not supported
    } else if (key == "f") {
      ObjCorner   c[3];
      std::string tok;
      u32         n = 0;
      while (ss >> tok) {
        if (n == 3) throw std::runtime_error("obj: non-triangular face at " + where);
        c[n++] = parseCorner(tok, v.size(), vt.size());
      }
      if (n != 3) throw std::runtime_error("obj: non-triangular face at " + where);
      faces.push_back(Tri{N3(c[0].v, c[1].v, c[2].v), N3(c[0].vt, c[1].vt, c[2].vt)});
    } else if (key == "vn" || key == "o" || key == "g" || key == "s" || key == "usemtl" ||
               key == "mtllib") {
      // ignored keys
    } else {
      throw std::runtime_error("obj: unsupported key at " + where);
    }
    if (ss.fail() && !ss.eof()) throw std::runtime_error("obj: parse error at " + where);
  }

  /// TODO: compute if mesh is closed (e.g. every edge shared by exactly two faces)
  closed = true;

  // BVH building
  // get triangle bounds
  std::vector<Bounds> prim_bounds;
  prim_bounds.reserve(faces.size());
  for (u32 i = 0; i < faces.size(); i++) { prim_bounds.push_back(tri(i).bounds()); }

  const auto order = bvh.build(prim_bounds, 32); // build using bounds

  // reorder faces for bvh-order access
  std::vector<Tri> ordered_faces;
  ordered_faces.reserve(faces.size());
  for (u32 k = 0; k < faces.size(); k++) { ordered_faces[k] = faces[order[k]]; }
  faces = std::move(ordered_faces);
}

R1 TriMesh::invSA(const Transform &T) const {
  R1 area = 0;
  for (const auto &f : faces) {
    const Vec3 e1 = T.forwardVec(v[f.v[1]] - v[f.v[0]]);
    const Vec3 e2 = T.forwardVec(v[f.v[2]] - v[f.v[0]]);
    area += 0.5f * (e1 ^ e2).norm();
  }
  return area > 0 ? 1 / area : 0;
}

// *************************************************************
/// @subsection trimesh intersection routines

bool TriMesh::intersectBool(const Ray &ray, R1 t_min, R1 t_max) const {
  return bool(bvh.traverse(ray, t_min, t_max, true,
    [&](u32 i, R1 &t_closest) { return tri(i).intersectBool(ray, t_min, t_max); }));
}

Option<ShapeIntersection> TriMesh::intersect(const Ray &ray, R1 t_min, R1 t_max) const {
  Option<ShapeIntersection> hit_intr = {};
  bvh.traverse(ray, t_min, t_max, false, [&](u32 i, R1 &t_closest) {
    const auto intr = tri(i).intersect(ray, t_min, t_closest);
    if (!intr) { return false; }
    hit_intr  = intr;
    t_closest = intr->t;
    return true;
  });
  return hit_intr;
}

// *************************************************************
/// @subsection trimesh surface sampling routines
/// TODO: surface sampling

Option<ShapeSample> TriMesh::sampleVisibleSurface(const Pnt3 &p, const R2 &U) const {
  return {};
}

R1 TriMesh::pdfVisibleSurface(const Pnt3 &p, const Vec3 &w) const { return 0; }

SurfaceSample TriMesh::sampleSurface(const R2 &U) const { return {Pnt3(0), Basis::axes}; }

} // namespace eos
