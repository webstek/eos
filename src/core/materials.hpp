// *********************************************************************************************
/// @file materials.hpp
/// @version 0.7
/// @date 2026-08-14
/// @author Kyle Webster
/// @brief Material interface and definitions
// ******************************************
#pragma once

#include "base/numeric.hpp"
#include "base/transport.hpp"
#include "base/utils.hpp"
#include "core/bxdfs.hpp"
#include "core/media.hpp"

#include <memory>

namespace eos {

// *********************************************************************************************
/// @section material interface

/// @brief Material interface
class Material {
public:
  virtual ~Material() = default; ///< virtual dtor

  virtual BxDF bxdf(const GeometryIntersection &geom,
    const MediumBoundary                       &media) const = 0; ///< create a bxdf at uv
};

// *********************************************************************************************
/// @section material definitions

/// @brief diffuse material
class Lambertian : public Material {
  Attenuation k_d;

public:
  Lambertian(const Attenuation &k) : k_d(k) {}

  inline BxDF bxdf(
    const GeometryIntersection &geom, const MediumBoundary &media) const override {
    return LambertianBRDF(k_d);
  }
};

/// @brief delta reflection material
class DeltaReflection : public Material {
  Attenuation k_r;

public:
  DeltaReflection(const Attenuation &k) : k_r(k) {}

  inline BxDF bxdf(
    const GeometryIntersection &geom, const MediumBoundary &media) const override {
    return DeltaBRDF(k_r);
  }
};

/// @brief delta dielectric material
class DeltaDielectric : public Material {
public:
  inline BxDF bxdf(
    const GeometryIntersection &geom, const MediumBoundary &media) const override {
    R1 ior_i = geom.exiting ? media.interior->ior : media.exterior->ior;
    R1 ior_t = geom.exiting ? media.exterior->ior : media.interior->ior;
    return DeltaDielectricBSDF(ior_i, ior_t);
  }
};

/// TODO: fresnel dielectric, microfacet, etc.

} // namespace eos
