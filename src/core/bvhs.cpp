// *********************************************************************************************
/// @file bvhs.cpp
/// @version 0.2
/// @date 2026-11-18
/// @author Kyle Webster
/// @brief Bounding Volume Hierarchy implementation
// ************************************************

#include "core/bvhs.hpp"

namespace eos {

void BinaryBVH::buildNode(u32 idx, const std::vector<Bounds> &pb, std::vector<u32> &order,
  u32 begin, u32 end, u16 max_prims_per_leaf) {

  // compute bounds of primitives and their centroids
  Bounds bnd, cbnd;
  for (u32 i = begin; i < end; i++) {
    bnd += pb[order[i]];
    cbnd += pb[order[i]].centroid();
  }
  nodes[idx].bnd = bnd;

  // SAH splitting - look for lowest splitting cost
  static u8 SLICES = 64;
  R1        sah    = R1_SUP;
  u8        split_axis;
  R1        split;
  for (u8 ax = 0; ax < 3; ax++) {     // for each axis
    for (u8 i = 1; i < SLICES; i++) { // check each slice for a lower sah
      const R1 slice = cbnd.lb[ax] + (cbnd.ub[ax] - cbnd.lb[ax]) * R1(i) / R1(SLICES);

      // compute areas and counts for this slicing
      u32    n_l = 0;
      u32    n_r = 0;
      Bounds bnd_l, bnd_r;
      for (u32 i = begin; i < end; i++) {
        const R1 c = pb[order[i]].centroid()[ax];
        if (c < slice) { // centroid is left of slicing
          bnd_l += pb[order[i]];
          n_l++;
        } else { // centroid is right of slicing
          bnd_r += pb[order[i]];
          n_r++;
        }
      }
      if (n_l == 0 || n_r == 0) { continue; }
      const R1 area_l = bnd_l.SA();
      const R1 area_r = bnd_r.SA();

      // update sah
      const R1 split_sah = area_l * n_l + area_r * n_r;
      if (split_sah < sah) { // update best SAH info
        sah        = split_sah;
        split_axis = ax;
        split      = slice;
      }
    }
  }

  // evaluate if SAH should split or place leaf node
  const R1  split_eff_N = 0.5 + sah / bnd.SA(); // approximates bnd and prim cost as the same
  const u32 N           = end - begin;
  if (split_eff_N >= static_cast<R1>(N) && N <= max_prims_per_leaf) { // make leaf node
    nodes[idx].offset = begin;
    nodes[idx].count  = N;
    return;
  }

  u32 mid;
  if (sah == R1_SUP) { // no valid SAH split, fallback equal number split
    split_axis = (cbnd.ub - cbnd.lb).maxComp();
    mid        = (begin + end) / 2;
    std::nth_element(
      order.begin() + begin, order.begin() + mid, order.begin() + end, [&](u32 a, u32 b) {
        return pb[a].centroid()[split_axis] < pb[b].centroid()[split_axis];
      });
  } else { // split according to SAH-determined axis and position
    auto it = std::partition(order.begin() + begin, order.begin() + end,
      [&](u32 i) { return pb[i].centroid()[split_axis] < split; });
    mid     = u32(it - order.begin());
  }

  // reserve space for children side-by-side in memroy
  const u32 left  = nodes.size();
  const u32 right = left + 1;
  nodes.resize(nodes.size() + 2);

  // set current node values
  nodes[idx].offset = left; // left child index
  nodes[idx].count  = 0;    // interior node indicator

  buildNode(left, pb, order, begin, mid, max_prims_per_leaf); // build left child
  buildNode(right, pb, order, mid, end, max_prims_per_leaf);  // build right child
}

std::vector<u32> BinaryBVH::build(
  const std::vector<Bounds> &prim_bounds, u16 max_prims_per_leaf) {
  nodes.clear();
  std::vector<u32> order(prim_bounds.size());
  std::iota(order.begin(), order.end(), 0u);
  if (prim_bounds.empty()) return order;

  nodes.reserve(2 * prim_bounds.size());
  nodes.push_back({}); // add empty node for cache alignment
  nodes.push_back({}); // add root node (empty for now)
  buildNode(root(), prim_bounds, order, 0, prim_bounds.size(), max_prims_per_leaf);
  return order;
}

} // namespace eos
