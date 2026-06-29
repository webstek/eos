// *********************************************************************************************
/// @file Primitive.hpp
/// @version 0.1
/// @date 2026 June 29
/// @author Kyle Webster
/// @brief Primitive definitions
// *****************************
#pragma once

namespace eos {

/// @brief scene primitive
class Primitive;
class ShapePrimitive : public Primitive;
class AggregatePrimitive : public Primitive;

} // namespace eos