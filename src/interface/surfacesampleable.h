// *********************************************************************************************
/// @file surfacesampleable.h
/// @version 0.3
/// @date 2026-09-15
/// @author Kyle Webster
/// @brief Surface sampleable interface
// ************************************
#pragma once

#include "base/numeric.hpp"
#include "base/spatial.hpp"
#include "base/utils.hpp"

namespace eos {

/// @brief surface sample information
struct SurfaceSample {
  Pnt3  p;     ///< sampled point
  Basis basis; ///< z-normal basis at p
};

/// @brief General interface for classes with surfaces that can be sampled
template <typename SampleInfo> struct SurfaceSampleable {
  virtual ~SurfaceSampleable() = default;

  /// @brief samples a point on the shape's visible surface with area measure pdf
  virtual Option<SampleInfo> sampleVisibleSurface(const Pnt3 &p, const R2 &U) const = 0;
  /// @brief area measure pdf of the shape's visible surface sampling routine
  /// @warning assumes ray {p,w} intersects the sampleable surface
  virtual R1                 pdfVisibleSurface(const Pnt3 &p, const Vec3 &w) const = 0;

  /// @brief samples a point on the shape's surface with uniform area pdf
  virtual SurfaceSample sampleSurface(const R2 &U) const = 0;
};

} // namespace eos
