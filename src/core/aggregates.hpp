// *********************************************************************************************
/// @file aggregates.hpp
/// @version 0.6
/// @date 2026-08-04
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
class Aggregate : public Intersectable<PrimitiveInteraction> {
protected:
  std::vector<ReqPtr<Instance>> instances; ///< list of instances in the aggregate
  Bounds                        bound;     ///< bounds of all instances inside

public:
  virtual ~Aggregate() = default;
  inline Bounds bounds() const override { return bound; }
};

/// @brief flat list of instances
class GroupAggregate : public Aggregate {
public:
  /// @brief construct from a vector of instance references
  GroupAggregate(const std::vector<Instance> &insts) {
    instances.reserve(insts.size());
    for (const auto &inst : insts) {
      instances.emplace_back(inst);
      bound += inst.bounds();
    }
  }
  GroupAggregate(std::initializer_list<ReqPtr<Instance>> insts) {
    instances.reserve(insts.size());
    for (auto inst : insts) {
      instances.emplace_back(inst);
      bound += inst->bounds();
    }
  }

  bool                         intersectBool(const Ray &ray, R1 t_min, R1 t_max) const override;
  Option<PrimitiveInteraction> intersect(const Ray &ray, R1 t_min, R1 t_max) const override;
};

/// @brief spatial tree of instances
class BVHAggregate : public Aggregate {};

} // namespace eos
