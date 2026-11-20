// *********************************************************************************************
/// @file aggregates.hpp
/// @version 0.8
/// @date 2026-11-19
/// @author Kyle Webster
/// @brief Aggregate definitions
// *****************************
#pragma once

#include "base/utils.hpp"
#include "core/instance.hpp"
#include "core/primitive.hpp"
#include "interface/intersectable.h"

#include <initializer_list>
#include <vector>

namespace eos {

/// @brief Aggregate: a collection of instances
class Aggregate : public Intersectable<InstanceInteraction> {
protected:
  std::vector<ReqPtr<Instance>> instances; ///< list of instances in the aggregate
  Bounds                        bound;     ///< bounds of all instances inside

public:
  virtual ~Aggregate() = default;
  inline Bounds bounds() const override { return bound; }

  Aggregate(const std::vector<Instance> &insts) {
    instances.reserve(insts.size());
    for (const auto &inst : insts) {
      instances.emplace_back(inst);
      bound += inst.bounds();
    }
  }
  Aggregate(const std::vector<ReqPtr<Instance>> inst_ptrs) {
    instances = std::move(inst_ptrs);
    for (const auto inst_ptr : instances) { bound += inst_ptr->bounds(); }
  }

  /// @brief intersection augmented with wavelength data for interaction
  virtual Option<InstanceInteraction> intersectSpectral(
    R1 lambda, const Ray &ray, R1 t_min, R1 t_max) const = 0;
};

/// @brief flat list of instances
class GroupAggregate : public Aggregate {
public:
  /// @brief construct from a vector of instance references
  GroupAggregate(const std::vector<Instance> &insts) : Aggregate(insts) {}
  GroupAggregate(std::initializer_list<ReqPtr<Instance>> insts) : Aggregate(insts) {}

  bool                        intersectBool(const Ray &ray, R1 t_min, R1 t_max) const override;
  Option<InstanceInteraction> intersect(const Ray &ray, R1 t_min, R1 t_max) const override;
  Option<InstanceInteraction> intersectSpectral(
    R1 lambda, const Ray &ray, R1 t_min, R1 t_max) const override;
};

/// @brief spatial tree of instances
class BVHAggregate : public Aggregate {
  BinaryBVH bvh;

public:
  BVHAggregate(const std::vector<Instance> &insts) : Aggregate(insts) {
    // bvh build and reordering
    std::vector<Bounds> inst_bounds;
    for (u32 i = 0; i < instances.size(); i++) {
      inst_bounds.push_back(instances[i]->bounds());
    }
    const auto                    order = bvh.build(inst_bounds, 4);
    std::vector<ReqPtr<Instance>> ordered_insts;
    ordered_insts.reserve(instances.size());
    for (u32 i = 0; i < instances.size(); i++) { ordered_insts[i] = instances[order[i]]; }
    instances = std::move(ordered_insts);
  }

  bool                        intersectBool(const Ray &ray, R1 t_min, R1 t_max) const override;
  Option<InstanceInteraction> intersect(const Ray &ray, R1 t_min, R1 t_max) const override;
  Option<InstanceInteraction> intersectSpectral(
    R1 lambda, const Ray &ray, R1 t_min, R1 t_max) const override;
};

} // namespace eos
