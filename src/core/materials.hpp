// *********************************************************************************************
/// @file materials.hpp
/// @version 0.5
/// @date 2026-08-04
/// @author Kyle Webster
/// @brief Material interface and definitions
// ******************************************
#pragma once

#include "base/numeric.hpp"
#include "base/transport.hpp"
#include "base/utils.hpp"
#include "core/bxdfs.hpp"

#include <memory>

namespace eos {

// *********************************************************************************************
/// @section material interface

/// @brief Material interface
class Material {
public:
  virtual ~Material() = default; ///< virtual dtor

  virtual BxDF bxdf(const R2 &uv) const = 0; ///< create a bxdf at uv
};

// *********************************************************************************************
/// @section material definitions

/// @brief diffuse material
class Lambertian : public Material {
  Attenuation k_d;

public:
  Lambertian(const Attenuation &k) : k_d(k) {}

  inline BxDF bxdf(const R2 &uv) const override { return LambertianBRDF(k_d); }
};

/// @brief labertian transmission material
class LambertianTransmission : public Material {
  Attenuation k_t;

public:
  LambertianTransmission(const Attenuation &k) : k_t(k) {}

  inline BxDF bxdf(const R2 &uv) const override { return LambertianBTDF(k_t); }
};

/// @brief delta reflection material
class DeltaReflection : public Material {
  Attenuation k_r;

public:
  DeltaReflection(const Attenuation &k) : k_r(k) {}

  inline BxDF bxdf(const R2 &uv) const override { return DeltaBRDF(k_r); }
};

/// TODO: fresnel dielectric, microfacet, etc.

} // namespace eos
