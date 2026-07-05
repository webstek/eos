// *********************************************************************************************
/// @file instances.hpp
/// @version 0.2
/// @date 2026 July 4
/// @author Kyle Webster
/// @brief Instance definitions
// ****************************
#pragma once

#include "base/spatial.hpp"
#include "core/primitive.hpp"
#include "interface/intersectable.h"

namespace eos {

/// @brief Instance of a scene primitive
class Instance : public Intersectable<PrimitiveInteraction> {
  Primitive prim;
  Transform transform;
};

} // namespace eos
