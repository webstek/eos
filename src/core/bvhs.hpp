// *********************************************************************************************
/// @file bvhs.hpp
/// @version 0.2
/// @date 2026-11-18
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
    u32    offset; ///< index of left child (right=left+1) or offset of primitives
    u16    count;  ///< number of primitives in the node, 0 for interior node
    bool   leaf() const { return count > 0; }
  };
  std::vector<Node> nodes; ///< vector of BVH nodes

  struct StackEntry {
    u32 idx;    ///< index of node in nodes
    R1  t_near; ///< nearest possible intersection in node
  };
  static constexpr u8 STACK_SIZE = 32; ///< traversal stack size, may need higher...

  constexpr u32 root() const { return 1; } ///< index of the root node

  void buildNode(u32 idx, const std::vector<Bounds> &pb, std::vector<u32> &order, u32 begin,
    u32 end, u16 prim_per_leaf);

public:
  Bounds bounds() const { return nodes[root()].bnd; }

  /// @brief build the bvh over the given primitive bounds
  std::vector<u32> build(const std::vector<Bounds> &prim_bounds, u16 max_prims_per_leaf = 256);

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

    // intersect root node
    auto t_hit = nodes[root()].bnd.intersect(ray, inv_u, t_min, t);
    if (!t_hit) { return {}; } // no root hit

    // init stack, push root
    u8         sp = 0;
    StackEntry stack[STACK_SIZE]; ///< traversal stack
    stack[sp++] = {root(), t_max};

    while (sp > 0) {
      const u32 idx    = stack[--sp].idx;
      const R1  t_node = stack[sp].t_near;
      if (t_node > t) { continue; } // closer hit already found

      // check for hits in leaf node - nodes on stack have intersected bnds
      const Node *n = &nodes[idx];
      if (n->leaf()) { // leaf node, call leaf function for each prim
        for (u32 i = n->offset; i < n->offset + n->count; i++) {
          if (leaf(i, t)) {
            hit = true;
            if (first_hit) return t; // early exit
          }
        }
        continue; // done with leaf node
      }

      // intersect child nodes bounding boxes, traverse closer one first
      const u32   left    = n->offset;
      const u32   right   = left + 1;
      const Node *child_l = &nodes[left];
      const Node *child_r = &nodes[right];

      auto t_l = child_l->bnd.intersect(ray, inv_u, t_min, t);
      auto t_r = child_r->bnd.intersect(ray, inv_u, t_min, t);

      if (!t_l && !t_r) { // ray misses both children
        continue;
      } else if (!t_l) { // hits right child only
        stack[sp++] = {right, t_r.val};
      } else if (!t_r) { // hits left child only
        stack[sp++] = {left, t_l.val};
      } else if (t_l.val > t_r.val) { // left child is further, put right child on top of stack
        stack[sp++] = {left, t_l.val};
        stack[sp++] = {right, t_r.val};
      } else { // left child is closer or equidistant, put it on top of stack
        stack[sp++] = {right, t_r.val};
        stack[sp++] = {left, t_l.val};
      }
    }
    return hit ? t : Option<R1>({});
  }
};

/// TODO: BVH interface, wide bvh

} // namespace eos
