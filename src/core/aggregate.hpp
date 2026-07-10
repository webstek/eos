// *********************************************************************************************
/// @file aggregate.hpp
/// @version 0.3
/// @date 2026 July 6
/// @author Kyle Webster
/// @brief Aggregates definitions
// ******************************
#pragma once

#include "base/utiltypes.hpp"
#include "src/core/instance.hpp"
#include "core/primitive.hpp"
#include "interface/intersectable.h"

#include <vector>

namespace eos {

/// @brief Aggregate: a collection of instances
class Aggregate : public Intersectable<PrimitiveInteraction> {
protected:
  std::vector<ReqPtr<Instance>> instances; ///< list of instances in the aggregate
};

/// @brief flat list of instances
class GroupAggregate : public Aggregate {};

/// @brief spatial tree of instances
class BVHAggregate : public Aggregate {};

} // namespace eos
