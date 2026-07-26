// *********************************************************************************************
/// @file intersectable.h
/// @version 0.5
/// @date 2026-07-26
/// @author Kyle Webster
/// @brief Intersection interface
// ******************************
#pragma once

#include "base/numeric.hpp"
#include "base/spatial.hpp"
#include "base/utiltypes.hpp"

namespace eos {

/// @brief General interface for intersectable classes
template <typename HitInfo> struct Intersectable {
  virtual ~Intersectable() = default;

  /// @brief bounds of the intersectable
  virtual Bounds bounds() const = 0;
  /// @brief true if ray intersects at any point
  virtual bool   intersectBool(const Ray &ray, R1 t_min = R1_EPS, R1 t_max = R1_SUP) const = 0;
  /// @brief closest intersection returned in HitInfo type
  virtual Option<HitInfo> intersect(
      const Ray &ray, R1 t_min = R1_EPS, R1 t_max = R1_SUP) const = 0;
};

} // namespace eos
