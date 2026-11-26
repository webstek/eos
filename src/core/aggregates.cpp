// *********************************************************************************************
/// @file aggregates.cpp
/// @version 0.5
/// @date 2026-11-19
/// @author Kyle Webster
/// @brief Aggregate implementations
// *********************************

#include "core/aggregates.hpp"

namespace eos {

// *********************************************************************************************
/// @section group aggregate implementations

bool GroupAggregate::intersectBool(const Ray &ray, R1 t_min, R1 t_max) const {
  const R3 inv_u = R1(1) / ray.u;
  for (auto inst : instances) {
    if (!inst->bounds().intersect(ray, inv_u, t_min, t_max)) { continue; }
    if (inst->intersectBool(ray, t_min, t_max)) return true;
  }
  return false;
}

Option<InstanceInteraction> GroupAggregate::intersect(
  const Ray &ray, R1 t_min, R1 t_max) const {
  if (t_max < t_min) { return {}; }
  R1       t_hit = t_max; // tracks closest hit
  const R3 inv_u = R1(1) / ray.u;

  Option<InstanceInteraction> intr = {};
  for (auto inst : instances) {
    if (!inst->bounds().intersect(ray, inv_u, t_min, t_max)) { continue; }
    const auto inst_intr = inst->intersect(ray, t_min, t_hit);
    if (!inst_intr) continue;                 // misses instance
    if (inst_intr->geom.t >= t_hit) continue; // another instance is closer
    intr  = inst_intr;                        // set new instance hit
    t_hit = inst_intr->geom.t;                // update closest hit
  }
  return intr;
}

Option<InstanceInteraction> GroupAggregate::intersectSpectral(
  R1 lambda, const Ray &ray, R1 t_min, R1 t_max) const {
  if (t_max < t_min) { return {}; }
  R1       t_hit = t_max; // tracks closest hit
  const R3 inv_u = R1(1) / ray.u;

  Option<InstanceInteraction> intr = {};
  for (auto inst : instances) {
    if (!inst->bounds().intersect(ray, inv_u, t_min, t_max)) { continue; }
    const auto inst_intr = inst->intersect(lambda, ray, t_min, t_hit);
    if (!inst_intr) continue;                 // misses instance
    if (inst_intr->geom.t >= t_hit) continue; // another instance is closer
    intr  = inst_intr;                        // set new instance hit
    t_hit = inst_intr->geom.t;                // update closest hit
  }
  return intr;
}

// *********************************************************************************************
/// @brief BVH aggregate implementations

bool BVHAggregate::intersectBool(const Ray &ray, R1 t_min, R1 t_max) const {
  return bool(bvh.traverse(ray, t_min, t_max, true,
    [&](u32 i, R1 &t_closest) { return instances[i]->intersectBool(ray, t_min, t_max); }));
}

Option<InstanceInteraction> BVHAggregate::intersect(const Ray &ray, R1 t_min, R1 t_max) const {
  if (t_max < t_min) { return {}; }
  Option<InstanceInteraction> intr = {};
  bvh.traverse(ray, t_min, t_max, false, [&](u32 i, R1 &t_closest) {
    const auto inst_intr = instances[i]->intersect(ray, t_min, t_closest);
    if (!inst_intr) { return false; }
    if (inst_intr->geom.t >= t_closest) { return false; }
    intr      = inst_intr;
    t_closest = inst_intr->geom.t;
    return true;
  });
  return intr;
}

Option<InstanceInteraction> BVHAggregate::intersectSpectral(
  R1 lambda, const Ray &ray, R1 t_min, R1 t_max) const {
  if (t_max < t_min) { return {}; }
  Option<InstanceInteraction> intr = {};
  bvh.traverse(ray, t_min, t_max, false, [&](u32 i, R1 &t_closest) {
    const auto inst_intr = instances[i]->intersect(lambda, ray, t_min, t_closest);
    if (!inst_intr) { return false; }
    if (inst_intr->geom.t >= t_closest) { return false; }
    intr      = inst_intr;
    t_closest = inst_intr->geom.t;
    return true;
  });
  return intr;
}

} // namespace eos
