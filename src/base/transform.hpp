// *********************************************************************************************
/// @file transform.hpp
/// @version 0.1
/// @date 2026 June 25
/// @author Kyle Webster
/// @brief Transformation matrix
// *****************************
#pragma once

#include "base/vec.hpp"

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
  Vec3f x, y, z, p;
  Vec3f u, v, w, q;
};
// ** end Transform ****************************************************************************

} // namespace eos
