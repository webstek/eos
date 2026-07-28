// *********************************************************************************************
/// @file surfacesampleable.h
/// @version 0.1
/// @date 2026-07-28
/// @author Kyle Webster
/// @brief Surface sampleable interface
// ************************************

#include "base/numeric.hpp"
#include "base/spatial.hpp"
#include "base/utils.hpp"

namespace eos {

/// @brief context for a surface sample
struct SurfaceSampleCtx {
  Pnt3         p; ///< point that the surface sample is from
  Option<Nrm3> n; ///< shading normal at p
};

/// @brief General interface for classes with surfaces that can be sampled
template <typename SampleInfo> struct SurfaceSampleable {
  virtual ~SurfaceSampleable() = default;

  /// @brief samples a point on the shape's visible surface with area measure pdf
  virtual Option<SampleInfo> sampleSurface(const SurfaceSampleCtx &ctx, const R2 &U) const = 0;
  /// @brief area measure pdf of the shape's visible surface sampling routine
  virtual R1                 pdfSurface(const SurfaceSampleCtx &ctx, const R2 &U) const = 0;
};

} // namespace eos
