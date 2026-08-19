// *********************************************************************************************
/// @file surfacesampleable.h
/// @version 0.2
/// @date 2026-08-19
/// @author Kyle Webster
/// @brief Surface sampleable interface
// ************************************
#pragma once

#include "base/numeric.hpp"
#include "base/spatial.hpp"
#include "base/utils.hpp"

namespace eos {

/// @brief General interface for classes with surfaces that can be sampled
template <typename SampleInfo> struct SurfaceSampleable {
  virtual ~SurfaceSampleable() = default;

  /// @brief samples a point on the shape's visible surface with area measure pdf
  virtual Option<SampleInfo> sampleVisibleSurface(const Pnt3 &p, const R2 &U) const = 0;
  /// @brief area measure pdf of the shape's visible surface sampling routine
  /// @warning assumes ray {p,w} intersects the sampleable surface
  virtual R1                 pdfVisibleSurface(const Pnt3 &p, const Vec3 &w) const = 0;
};

} // namespace eos
