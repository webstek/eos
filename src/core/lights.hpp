// *********************************************************************************************
/// @file lights.hpp
/// @version 0.3
/// @date 2026-07-26
/// @author Kyle Webster
/// @brief Light interface and definitions
// ***************************************
#pragma once

#include "base/numeric.hpp"
#include "base/spatial.hpp"
#include "base/transport.hpp"
#include "base/utiltypes.hpp"

#include <cassert>

namespace eos {

// *********************************************************************************************
/// @section Light-related structs

/// @brief incoming radiance and direction sample
struct LightLiSample {
  R1       pdf; ///< probability of sampling Li and w_l
  Radiance Li;  ///< radiance coming from direction w_l
  Vec3     w_l; ///< direction to point on light source
  R1       d;   ///< distance to point on light from sample context point
};
/// @brief sample context
struct LightSampleCtx { Pnt3 p; };

// *********************************************************************************************
/// @section Light interface and definitions

/// @brief Light interface
class Light {
public:
  virtual ~Light() = default;

  /// @brief true if the light is an infinite light
  virtual inline bool           isInfiniteLight() const = 0;
  /// @brief samples light's contribution to a point
  virtual Option<LightLiSample> sampleLi(const LightSampleCtx &ctx, const R2 &U) const = 0;
  /// @brief pdf of the light's sampling routine
  virtual R1                    pdfLi(const LightSampleCtx &ctx, const Vec3 &w_l) const = 0;
  /// @brief infinite light's emission along a ray
  /// @warning should only be called from infinite lights
  virtual inline Radiance       Le(const Ray &ray) const = 0;
  /// @brief area light's emission
  /// @warning should only be called from area lights
  virtual inline Radiance       L(const Vec3 &w_o, const Nrm3 &n) const = 0;
};

/// @brief Point light
class PointLight : public Light {
  R3       p;  ///< world-space point
  Radiance Li; ///< emitted radiance

public:
  inline Option<LightLiSample> sampleLi(const LightSampleCtx &ctx, const R2 &U) const override;
  constexpr R1                 pdfLi(const LightSampleCtx &ctx, const Vec3 &w_l) const override;
  constexpr bool               isInfiniteLight() const override { return false; }
  inline Radiance              Le(const Ray &ray) const override {
    assert(false && "Le called from non-infinite-light");
    return Radiance(0);
  }
  inline Radiance L(const Vec3 &w_o, const Nrm3 &n) const override {
    assert(false && "L called from non-area-light");
    return Radiance(0);
  }
};
/// @brief Diffuse area light
class AreaLight : public Light {};

} // namespace eos
