// *********************************************************************************************
/// @file media.hpp
/// @version 0.2
/// @date 2026 July 6
/// @author Kyle Webster
/// @brief Medium interface and definitions
// ****************************************
#pragma once

#include "base/utiltypes.hpp"

namespace eos {

/// @brief medium interface
class Medium {};

/// @brief spatially uniform medium
class HomogenousMedium {};

/// @brief boundary between media
struct MediumBoundary {
  OptPtr<Medium> interior; ///< medium inside the boundary, vacuum if nullptr
  OptPtr<Medium> exterior; ///< medium outside the boundary, vacuum if nullptr
};

} // namespace eos
