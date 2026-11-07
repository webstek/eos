// *********************************************************************************************
/// @file bvhs.hpp
/// @version 0.1
/// @date 2026-11-07
/// @author Kyle Webster
/// @brief Bounding Volume Hierarchy definitions
// *********************************************
#pragma once

#include "base/numeric.hpp"
#include "base/spatial.hpp"
#include "base/utils.hpp"

#include <algorithm>
#include <numeric>
#include <vector>

namespace eos {

class BinaryBVH {
  struct Node {
    Bounds bnd;    ///< bounds of all prims inside node
    u32    offset; ///< index of second child or offset of primitives
    u8     count;  ///< number of primitives in the node, 0 for interior node
    bool   leaf() const { return count > 0; }
  };
  std::vector<Node> nodes; ///< vector of BVH nodes

  constexpr u32 root() const { return 0; } ///< index of the root node

  void buildNode(const std::vector<Bounds> &pb, std::vector<u32> &order, u32 begin, u32 end,
    u8 prim_per_leaf);

public:
  Bounds bounds() const { return nodes[root()].bnd; }

  /// @brief build the bvh over the given primitive bounds
  std::vector<u32> build(const std::vector<Bounds> &prim_bounds, u8 prim_per_leaf = 4);

  /// TODO: improve traversal code
  /// @brief BVH traversal, calls the leaf function for each prim in a leaf node
  /// @tparam LeafFunction [&](u32 i, R1 &t) {...} sets t if traversal ray intersects prim.
  /// @param ray ray to intersect with the BVH
  /// @param t_min minimum intersection distance
  /// @param t_max maximum intersection distance
  /// @param first_hit if true, exits on the first hit
  /// @param leaf lambda function called for each prim in a leaf node
  template <typename LeafFunction>
  inline Option<R1> traverse(
    const Ray &ray, R1 t_min, R1 t_max, bool first_hit, LeafFunction &&leaf) const {
    if (nodes.empty()) { return {}; } // BVH empty return no hit

    // prep for traversal
    R1       t     = t_max;
    bool     hit   = false;
    const R3 inv_u = R1(1) / ray.u;

    // init stack
    static constexpr u8 STACK_SIZE = 64;
    u8                  sp         = 0;
    u32                 stack[STACK_SIZE]; // stack of const pointers to nodes
    stack[sp++] = root();                  // push root node

    while (sp > 0) {
      const u32   idx = stack[--sp];
      const Node *n   = &nodes[idx];
      if (!n->bnd.intersect(ray, inv_u, t_min, t)) { continue; } // ray misses node
      if (n->leaf()) { // leaf node, call leaf function for each prim
        for (u32 i = n->offset; i < n->offset + n->count; i++) {
          if (leaf(i, t)) {
            hit = true;
            if (first_hit) return t; // early exit
          }
        }
      } else { // interior node, push children
        stack[sp++] = idx + 1;
        stack[sp++] = n->offset;
      }
    }
    return hit ? t : Option<R1>({});
  }
};

/// TODO: BVH interface, wide bvh

} // namespace eos
