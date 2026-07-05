// *********************************************************************************************
/// @file aggregates.hpp
/// @version 0.2
/// @date 2026 July 4
/// @author Kyle Webster
/// @brief Aggregates definitions
// ******************************
#pragma once

#include "core/instances.hpp"
#include "core/primitives.hpp"
#include "interface/intersectable.h"

namespace eos {

/// @brief Aggregate: a collection of instances
class Aggregate : public Intersectable<PrimitiveInteraction> {};

/// @brief flat list of instances
class GroupAggregate : public Aggregate {};
/// @brief spatial tree of instances
class BVHAggregate : public Aggregate {};

} // namespace eos
