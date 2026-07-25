// *********************************************************************************************
/// @file sampling.hpp
/// @version 0.3
/// @date 2026-07-25
/// @author Kyle Webster
/// @brief Sampling routines
// *************************
#pragma once

#include "base/numeric.hpp"

namespace eos {

/// @brief samples the unit disk's area uniformly
/// @param U uniform random variable U ~ Unif[0,1) x Unif[0,1)
/// @return (x,y) coordinate of sample
/// @details
/// f(x,y)dxdy = f(r,p)drdp -> f(r,p) -> r/pi
/// f(r) = 2r, f(p) = 1/2pi -> F(r) = r^2, F(p) = p/2pi
/// r ~ sqrt(u), phi ~ 2pi*u
inline R2 sampleDiskUniform(R2 U) {
  const R1 phi = TWO_PI * U.x;
  const R1 r   = sqrt(U.y);
  return {r * cos(phi), r * sin(phi)};
}

} // namespace eos
