// *********************************************************************************************
/// @file aggregates.cpp
/// @version 0.3
/// @date 2026-11-06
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

Option<PrimitiveInteraction> GroupAggregate::intersect(
  const Ray &ray, R1 t_min, R1 t_max) const {
  if (t_max < t_min) { return {}; }
  R1       t_hit = t_max; // tracks closest hit
  const R3 inv_u = R1(1) / ray.u;

  Option<PrimitiveInteraction> p_intr = {};
  for (auto inst : instances) {
    if (!inst->bounds().intersect(ray, inv_u, t_min, t_max)) { continue; }
    const auto inst_intr = inst->intersect(ray, t_min, t_hit);
    if (!inst_intr) continue;                 // misses instance
    if (inst_intr->geom.t >= t_hit) continue; // another instance is closer
    p_intr = inst_intr;                       // set new instance hit
    t_hit  = inst_intr->geom.t;               // update closest hit
  }
  return p_intr;
}

} // namespace eos
