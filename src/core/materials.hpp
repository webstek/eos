// *********************************************************************************************
/// @file materials.hpp
/// @version 0.4
/// @date 2026-07-30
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

/// @brief Material interface
class Material {
public:
  virtual ~Material() = default; ///< virtual dtor

  virtual BxDF bxdf(const R2 &uv) const = 0; ///< create a bxdf at uv
};

/// @brief diffuse material
class Lambertian : public Material {
  Attenuation k_d;

public:
  Lambertian(const Attenuation &k_d) : k_d(k_d) {}

  inline BxDF bxdf(const R2 &uv) const override { return LambertianBRDF(k_d); }
};

/// @brief specular only
class Specular : public Material {};

/// @brief microfacet material
class Microfacet : public Material {};

} // namespace eos
