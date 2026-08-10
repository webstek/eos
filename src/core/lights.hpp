// *********************************************************************************************
/// @file lights.hpp
/// @version 0.6
/// @date 2026-08-10
/// @author Kyle Webster
/// @brief Light interface and definitions
// ***************************************
#pragma once

#include "base/numeric.hpp"
#include "base/sampling.hpp"
#include "base/spatial.hpp"
#include "base/transport.hpp"
#include "base/utils.hpp"

#include <cassert>

namespace eos {

// *********************************************************************************************
/// @section light Li sampling structs

/// @brief incoming radiance and direction sample
struct LightLiSample {
  R1       pdf; ///< probability of sampling Li and w_l
  Radiance Li;  ///< radiance coming from direction w_l
  Vec3     w_l; ///< direction to point on light source
  R1       d;   ///< distance to point on light from sample context point
};

/// @brief sample context
struct LightSampleCtx { Pnt3 p; };

/// @brief Light interface
class Light {
public:
  bool infinite;
  bool delta;

  virtual ~Light() = default;

  /// @brief samples light's contribution to a point
  virtual Option<LightLiSample> sampleLi(const LightSampleCtx &ctx, const R2 &U) const = 0;
  /// @brief pdf of the light's sampling routine
  virtual R1                    pdfLi(const LightSampleCtx &ctx, const Vec3 &w_l) const = 0;
  /// @brief infinite light's emission along a ray
  /// @warning should only be called from infinite lights
  virtual inline Radiance       Le(const Ray &ray) const = 0;
  /// @brief area light's emission
  /// @warning should only be called from area lights
  virtual inline Radiance       L() const = 0;
};

// *********************************************************************************************
/// @section non-infinite lights

/// @brief Point light
class PointLight : public Light {
  R3       p;   ///< world-space point
  Radiance L_e; ///< emitted radiance

public:
  PointLight(const Pnt3 &p, const Radiance &L) : p(p), L_e(L) {
    infinite = false;
    delta    = true;
  }

  Option<LightLiSample> sampleLi(const LightSampleCtx &ctx, const R2 &U) const override;
  inline R1 pdfLi(const LightSampleCtx &ctx, const Vec3 &w_l) const override { return 0; };
  inline Radiance Le(const Ray &ray) const override {
    assert(false && "Le called from non-infinite-light");
    return 0;
  }
  inline Radiance L() const override {
    assert(false && "L called from non-area-light");
    return 0;
  }
};

/// @brief Diffuse area light
class AreaLight : public Light {
  Radiance L_e;

public:
  AreaLight(const Radiance &L) : L_e(L) {
    infinite = false;
    delta    = false;
  }

  Option<LightLiSample> sampleLi(const LightSampleCtx &ctx, const R2 &U) const override {
    return {};
  }
  inline R1       pdfLi(const LightSampleCtx &ctx, const Vec3 &w_l) const override { return 0; }
  inline Radiance Le(const Ray &ray) const override {
    assert(false && "Le called from non-infinite light");
  }
  inline Radiance L() const override { return L_e; }
};

// *********************************************************************************************
/// @section infinite lights

/// @brief background light
class BackgroundLight : public Light {
  Radiance L_e;

public:
  BackgroundLight(const Radiance &L) : L_e(L) {
    infinite = true;
    delta    = false;
  }

  Option<LightLiSample> sampleLi(const LightSampleCtx &ctx, const R2 &U) const override;
  inline R1 pdfLi(const LightSampleCtx &ctx, const Vec3 &w_l) const override { return INV_4PI; }

  inline Radiance Le(const Ray &ray) const override { return L_e; }
  inline Radiance L() const override {
    assert(false && "L called from non-area-light");
    return 0;
  }
};

/// @brief directional light
class DirectionLight : public Light {
  Vec3     w_l;
  Radiance L_e;

public:
  DirectionLight(const Vec3 &_l, const Radiance &_L_e) : w_l(-_l.normalized()), L_e(_L_e) {
    infinite = true;
    delta    = true;
  }

  inline Option<LightLiSample> sampleLi(const LightSampleCtx &ctx, const R2 &U) const override {
    return {1, L_e, w_l, R1_SUP};
  }
  inline R1 pdfLi(const LightSampleCtx &ctx, const Vec3 &w_l) const override { return 0; }

  inline Radiance Le(const Ray &ray) const override { return 0; }
  inline Radiance L() const override {
    assert(false && "L called from non-area-light");
    return 0;
  }
};

} // namespace eos
