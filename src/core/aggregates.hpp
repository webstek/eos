// *********************************************************************************************
/// @file aggregates.hpp
/// @version 0.4
/// @date 2026-07-25
/// @author Kyle Webster
/// @brief Aggregates definitions
// ******************************
#pragma once

#include "base/utiltypes.hpp"
#include "core/instance.hpp"
#include "core/primitive.hpp"
#include "interface/intersectable.h"

#include <initializer_list>
#include <vector>

namespace eos {

/// @brief Aggregate: a collection of instances
class Aggregate : public Intersectable<PrimitiveInteraction> {
public:
  virtual ~Aggregate() = default;

protected:
  std::vector<ReqPtr<Instance>> instances; ///< list of instances in the aggregate
};

/// @brief flat list of instances
class GroupAggregate : public Aggregate {
public:
  /// @brief construct from an initializer list of instance pointers
  GroupAggregate(std::initializer_list<ReqPtr<Instance>> insts) {
    instances.reserve(insts.size());
    for (auto inst : insts) instances.emplace_back(inst);
  }

  /// TODO: implementations
  Bounds bounds() const override { return {{0}, {0}}; }
  bool   intersectBool(const Ray &ray, R1 t_min, R1 t_max) const override { return false; }
  Option<PrimitiveInteraction> intersect(const Ray &ray, R1 t_min, R1 t_max) const override {
    return {};
  }
};

/// @brief spatial tree of instances
class BVHAggregate : public Aggregate {};

} // namespace eos
