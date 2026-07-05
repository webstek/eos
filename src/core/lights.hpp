// *********************************************************************************************
/// @file lights.hpp
/// @version 0.2
/// @date 2026 July 4
/// @author Kyle Webster
/// @brief Light interface and definitions
// ***************************************
#pragma once

#include "base/numeric.hpp"
#include "base/spatial.hpp"
#include "base/utiltypes.hpp"

namespace eos {

// *********************************************************************************************
/// @section Light-related structs

struct LightLiSample {};
struct LightSampleCtx {};

// *********************************************************************************************
/// @section Light interface and definitions

/// @brief Light interface
class Light {
public:
  virtual ~Light() = default;

  /// @brief samples light's contribution to a point
  virtual Option<LightLiSample> sampleLi(const LightSampleCtx &ctx, const R2 &xi) const = 0;
  /// @brief pdf of the light's sampling routine
  virtual R1                    pdfLi(const LightSampleCtx &ctx, const Vec3 &wi) const = 0;
  /// @brief infinite light's emission along a ray
  /// @warning should only be called from infinite lights
  virtual inline Radiance       Le(const Ray &ray) const = 0;
  /// @brief area light's emission
  /// @warning should only be called from area lights
  virtual inline Radiance       L(const Vec3 &wo, const Nrm3 &n) const = 0;
};

/// @brief Point light
class PointLight : public Light {};
/// @brief Diffuse area light
class AreaLight : public Light {};

} // namespace eos
