// *********************************************************************************************
/// @file transform.hpp
/// @version 0.2
/// @date 2026 July 4
/// @author Kyle Webster
/// @brief Transformation matrix
// *****************************
#pragma once

#include "base/numeric.hpp"

namespace eos {

/// @brief 3x4 transformation matrix representing 4x4 with final row [0 0 0 1]
/// @details
/// The layout is as follows:
///   T    = [ | | | | ;
///            x y z p ;
//             | | | | ;
///            0 0 0 1 ]
///   Tinv = [ - u - | ;
///            - v - q ;
///            - w - | ;
///            0 0 0 1 ]
struct Transform {
  R3 x, y, z, p;
  R3 u, v, w, q;
};

} // namespace eos
