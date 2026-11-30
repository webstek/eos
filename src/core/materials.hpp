// *********************************************************************************************
/// @file materials.hpp
/// @version 0.11
/// @date 2026-11-19
/// @author Kyle Webster
/// @brief Material interface and definitions
// ******************************************
#pragma once

#include "base/numeric.hpp"
#include "base/transport.hpp"
#include "base/utils.hpp"
#include "core/bxdfs.hpp"
#include "core/geometry.hpp"
#include "core/media.hpp"
#include "core/textures.hpp"

#include <memory>
#include <stdexcept>
#include <type_traits>

namespace eos {

// *********************************************************************************************
/// @section material interface

/// @brief Material interface
class Material {
public:
  virtual ~Material() = default; ///< virtual dtor

  /// @brief creates a bxdf for scattering geometry geom and medium boundary media
  /// @param lambda wavelength data - set to 0 if not to be used
  virtual BxDF bxdf(
    const GeometryIntersection &geom, const MediumBoundary &media, R1 lambda) const = 0;
};

// *********************************************************************************************
/// @section material definitions

/// @brief diffuse material
class Lambertian : public Material {
  std::unique_ptr<Tex2D<Attenuation>> k_d;

public:
  Lambertian(std::unique_ptr<Tex2D<Attenuation>> _k_d) : k_d(std::move(_k_d)) {}

  inline BxDF bxdf(
    const GeometryIntersection &geom, const MediumBoundary &media, R1 lambda) const override {
    return LambertianBRDF(k_d->eval(geom.uv));
  }
};

/// @brief delta reflection material
class DeltaReflection : public Material {
  std::unique_ptr<Tex2D<Attenuation>> k_r;

public:
  DeltaReflection(std::unique_ptr<Tex2D<Attenuation>> _k_r) : k_r(std::move(_k_r)) {}

  inline BxDF bxdf(
    const GeometryIntersection &geom, const MediumBoundary &media, R1 lambda) const override {
    return DeltaBRDF(k_r->eval(geom.uv));
  }
};

/// @brief delta dielectric material
class DeltaDielectric : public Material {
public:
  inline BxDF bxdf(
    const GeometryIntersection &geom, const MediumBoundary &media, R1 lambda) const override {
    R1 ior_i = geom.exiting ? media.interior.ior(lambda) : media.exterior.ior(lambda);
    R1 ior_t = geom.exiting ? media.exterior.ior(lambda) : media.interior.ior(lambda);
    return DeltaDielectricBSDF(ior_i, ior_t);
  }
};

/// @brief Smith shadowing-masking Trowbridge-Reitz/GGX NDF microfacet dielectric
class Dielectric : public Material {
  std::unique_ptr<Tex2D<R2>> alpha; // tangent/bitangent roughness

public:
  Dielectric(std::unique_ptr<Tex2D<R2>> _alpha) : alpha(std::move(_alpha)) {}

  inline BxDF bxdf(
    const GeometryIntersection &geom, const MediumBoundary &media, R1 lambda) const override {
    return DielectricBSDF(alpha->eval(geom.uv), media.exterior.ior(lambda),
      media.interior.ior(lambda), geom.exiting);
  }
};

/// @brief Smith shadowing-masking Trobridge-Reitz/GGX NDF microfacet conductor material
class Conductor : public Material {
  std::unique_ptr<Tex2D<R2>>          alpha; // tangent/bitangent roughness
  std::unique_ptr<Tex2D<Attenuation>> k_r;   // base color
  std::unique_ptr<Tex2D<Attenuation>> tint;  // edge-tint

public:
  Conductor(std::unique_ptr<Tex2D<R2>> _alpha, std::unique_ptr<Tex2D<Attenuation>> _k_r,
    std::unique_ptr<Tex2D<Attenuation>> _tint)
      : alpha(std::move(_alpha)), k_r(std::move(_k_r)), tint(std::move(_tint)) {}

  inline BxDF bxdf(
    const GeometryIntersection &geom, const MediumBoundary &media, R1 lambda) const override {
    return ConductorBRDF(alpha->eval(geom.uv), k_r->eval(geom.uv), tint->eval(geom.uv),
      media.exterior.ior(lambda));
  }
};

/// @brief Blinn shading-based cosine lobe dielectric coated diffuse
class CoatedDiffuse : public Material {
  std::unique_ptr<Tex2D<Attenuation>> k_d;      ///< diffuse albeda
  std::unique_ptr<Tex2D<R1>>          n;        ///< cosine exponent (glossiness)
  std::unique_ptr<Tex2D<R1>>          coat_ior; ///< coating ior

public:
  CoatedDiffuse(std::unique_ptr<Tex2D<Attenuation>> _k_d, std::unique_ptr<Tex2D<R1>> _n,
    std::unique_ptr<Tex2D<R1>> _coat_ior)
      : k_d(std::move(_k_d)), n(std::move(_n)), coat_ior(std::move(_coat_ior)) {}

  inline BxDF bxdf(
    const GeometryIntersection &geom, const MediumBoundary &media, R1 lambda) const override {
    return CoatedDiffuseBRDF(k_d->eval(geom.uv), n->eval(geom.uv),
      coat_ior->eval(geom.uv) / media.exterior.ior(lambda));
  }
};

/// @brief mixture material
class MixtureMaterial : public Material {
  static constexpr u8 MAX_MATS = MixtureBxDF::MAX_BXDFS;

  u8                         count;
  OptPtr<Material>           materials[MAX_MATS];
  std::unique_ptr<Tex2D<R1>> weights[MAX_MATS];

public:
  MixtureMaterial(std::initializer_list<OptPtr<Material>> _materials,
    std::initializer_list<std::unique_ptr<Tex2D<R1>>>     _weights) {
    u8 i = 0;
    for (const auto &m : _materials) {
      if (i >= MAX_MATS) { assert(false && "too many materials to form a mixture"); }
      materials[i++] = m;
    }

    count = i;
    i = 0;
    assert(_weights.size() == count && "one weight texture is required per material");
    for (const auto &w : _weights) {
      weights[i++] = std::move(const_cast<std::unique_ptr<Tex2D<R1>> &>(w));
    }
    count = i;
  }

  inline BxDF bxdf(
    const GeometryIntersection &geom, const MediumBoundary &media, R1 lambda) const override {
    std::array<SingleBxDF, MAX_MATS> bxdfs{};
    std::array<R1, MAX_MATS>         bxdf_weights;
    R1                               weight_total = 0;
    for (u8 i = 0; i < count; i++) {
      bxdfs[i] = std::visit(
        [](const auto &b) -> SingleBxDF {
          if constexpr (std::is_same_v<std::decay_t<decltype(b)>, MixtureBxDF>) {
            throw std::invalid_argument("nested mixture materials are not supported");
          } else {
            return b;
          }
        },
        materials[i]->bxdf(geom, media, lambda));
      bxdf_weights[i] = weights[i]->eval(geom.uv);
      weight_total += bxdf_weights[i];
    }

    if (weight_total > 0) { // normalize weights
      for (u8 i = 0; i < count; i++) { bxdf_weights[i] /= weight_total; }
    }

    const R1 ior_i = geom.exiting ? media.interior.ior(lambda) : media.exterior.ior(lambda);
    const R1 ior_t = geom.exiting ? media.exterior.ior(lambda) : media.interior.ior(lambda);
    return MixtureBxDF(bxdfs, bxdf_weights, count, ior_i, ior_t);
  }
};

} // namespace eos
