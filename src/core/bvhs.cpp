// *********************************************************************************************
/// @file bvhs.cpp
/// @version 0.1
/// @date 2026-11-07
/// @author Kyle Webster
/// @brief Bounding Volume Hierarchy implementation
// ************************************************

#include "core/bvhs.hpp"

namespace eos {

void BinaryBVH::buildNode(const std::vector<Bounds> &pb, std::vector<u32> &order, u32 begin,
  u32 end, u8 prim_per_leaf) {
  const u32 idx = nodes.size();
  nodes.push_back({});

  // compute bounds of primitives and their centroids
  Bounds bnd, cbnd;
  for (u32 i = begin; i < end; i++) {
    bnd += pb[order[i]];
    cbnd += pb[order[i]].centroid();
  }
  nodes[idx].bnd = bnd;

  // place leaf node if few enough prims
  if (end - begin <= prim_per_leaf) {
    nodes[idx].offset = begin;
    nodes[idx].count  = end - begin;
    return;
  }

  // split ordering according to midpoint
  const Vec3 extent     = cbnd.ub - cbnd.lb;
  const u8   split_axis = extent.maxComp();
  const R1   split      = cbnd.centroid()[split_axis];
  auto       it         = std::partition(order.begin() + begin, order.begin() + end,
    [&](u32 i) { return pb[i].centroid()[split_axis] < split; });
  u32        mid        = u32(it - order.begin());

  if (mid == begin || mid == end) { // fallback equal number split if mid-point fails
    mid = (begin + end) / 2;
    std::nth_element(
      order.begin() + begin, order.begin() + mid, order.begin() + end, [&](u32 a, u32 b) {
        return pb[a].centroid()[split_axis] < pb[b].centroid()[split_axis];
      });
  }

  buildNode(pb, order, begin, mid, prim_per_leaf); // left child = idx+1
  nodes[idx].offset = nodes.size();                // right child index
  nodes[idx].count  = 0;
  buildNode(pb, order, mid, end, prim_per_leaf);
}

std::vector<u32> BinaryBVH::build(const std::vector<Bounds> &prim_bounds, u8 prim_per_leaf) {
  nodes.clear();
  std::vector<u32> order(prim_bounds.size());
  std::iota(order.begin(), order.end(), 0u);
  if (prim_bounds.empty()) return order;

  nodes.reserve(2 * prim_bounds.size() - 1);
  buildNode(prim_bounds, order, 0, prim_bounds.size(), prim_per_leaf);
  return order;
}

} // namespace eos
