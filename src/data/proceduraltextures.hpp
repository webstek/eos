// *********************************************************************************************
/// @file proceduraltextures.hpp
/// @version 0.1
/// @date 2026-11-17
/// @author Kyle Webster
/// @brief Procedural textures
// ****************************
#pragma once

#include "base/transport.hpp"
#include "core/textures.hpp"

#include <algorithm>
#include <cmath>
#include <memory>
#include <stdexcept>
#include <utility>
#include <vector>

namespace eos {

namespace jade {

inline u32 hashCell(i32 x, i32 y, i32 z, u32 seed = 0) {
  u32 h = u32(x) * 0x8da6b343u ^ u32(y) * 0xd8163841u ^ u32(z) * 0xcb1ab31fu ^ seed;
  h ^= h >> 16;
  h *= 0x7feb352du;
  h ^= h >> 15;
  h *= 0x846ca68bu;
  return h ^ (h >> 16);
}

inline R1 randomCell(i32 x, i32 y, i32 z, u32 seed = 0) {
  return (hashCell(x, y, z, seed) >> 8) * (1.f / 16777216.f);
}

inline R1 smooth(R1 t) { return t * t * (3.f - 2.f * t); }

/// @brief Smooth value noise in [0,1], including at negative coordinates.
inline R1 noise(const R3 &p) {
  const i32 x = static_cast<i32>(std::floor(p.x));
  const i32 y = static_cast<i32>(std::floor(p.y));
  const i32 z = static_cast<i32>(std::floor(p.z));
  const R1  u = smooth(p.x - x), v = smooth(p.y - y), w = smooth(p.z - z);
  R1        result = 0;
  for (i32 dx = 0; dx <= 1; ++dx)
    for (i32 dy = 0; dy <= 1; ++dy)
      for (i32 dz = 0; dz <= 1; ++dz)
        result += randomCell(x + dx, y + dy, z + dz) * (dx ? u : 1 - u) * (dy ? v : 1 - v) *
                  (dz ? w : 1 - w);
  return clamp(0, result, 1);
}

inline R1 fbm(R3 p, int octaves) {
  R1 sum = 0, weight = 0, amplitude = 1;
  for (int i = 0; i < octaves; ++i) {
    sum += amplitude * noise(p);
    weight += amplitude;
    p = p * 2;
    amplitude *= 0.5f;
  }
  return clamp(0, sum / weight, 1);
}

/// @brief Distance to the nearest randomly placed feature point, one per lattice cell.
inline R1 worley(const R3 &p) {
  const i32 x    = static_cast<i32>(std::floor(p.x));
  const i32 y    = static_cast<i32>(std::floor(p.y));
  const i32 z    = static_cast<i32>(std::floor(p.z));
  const R3  f    = p - R3(x, y, z);
  R1        best = 3.f;
  for (i32 dx = -2; dx <= 2; ++dx)
    for (i32 dy = -2; dy <= 2; ++dy)
      for (i32 dz = -2; dz <= 2; ++dz) {
        const R3 cell(dx, dy, dz);
        const R3 delta = max(R3(0), max(cell - f, f - (cell + R3(1))));
        if (delta % delta >= best) continue;
        const R3 point = cell + R3(randomCell(x + dx, y + dy, z + dz, 1),
                                  randomCell(x + dx, y + dy, z + dz, 2),
                                  randomCell(x + dx, y + dy, z + dz, 3));
        const R3 d     = point - f;
        best           = min(best, d % d);
      }
  return sqrt(best);
}

struct Pattern {
  R1 vein;
  R1 inclusion;
};

/// @brief Jade pattern at an object-space position measured in meters.
inline Pattern pattern(const R3 &p) {
  const R3 q = p * 40.f;
  const R3 warp =
    2.f * R3(fbm(q, 3), fbm(q + R3(17, 31, 47), 3), fbm(q + R3(59, 71, 83), 3)) - R3(1);
  const R3 warped     = p + 0.015f * warp;
  const R1 cloud      = fbm(warped * 60.f, 4);
  const R1 mottling   = smooth(clamp(0, (cloud - 0.28f) / 0.43f, 1));
  const R1 vein_noise = fbm(warped * 38.f + R3(11, 23, 37), 3);
  const R1 sheets     = 1.f - smooth(clamp(0, (abs(vein_noise - 0.5f) - 0.018f) / 0.045f, 1));
  const R1 crystals   = 1.f - smooth(clamp(0, worley(warped * 110.f) / 0.35f, 1));
  const R1 vein       = 1.f - (1.f - sheets) * (1.f - 0.6f * crystals);
  const R1 inclusion_noise = fbm(warped * 55.f + R3(41, 13, 29), 3);
  const R1 inclusion       = smooth(clamp(0, (inclusion_noise - 0.53f) / 0.13f, 1));
  return {0.35f * mottling + (1.f - 0.35f * mottling) * vein, inclusion * (1.f - vein)};
}

} // namespace jade

/// @brief Jade absorption or scattering on the heterogeneous medium's [0,1]^3 domain.
/// The medium's default domain maps [0,1]^3 to object-space [-1,1]^3 in meters.
class JadeCoefficientTex : public Tex3D<Spectrum> {
public:
  enum class Coefficient { ABSORPTION, SCATTERING };

  explicit JadeCoefficientTex(Coefficient coefficient) : coefficient(coefficient) {}

  Spectrum eval(const R3 &uvw) const override {
    const jade::Pattern pattern = jade::pattern(2.f * uvw - R3(1));
    const R3 a = coefficient == Coefficient::ABSORPTION ? R3(65, 8, 48) : R3(180, 260, 200);
    const R3 b = coefficient == Coefficient::ABSORPTION ? R3(18, 3, 12) : R3(320, 360, 340);
    const R3 dark =
      coefficient == Coefficient::ABSORPTION ? R3(295, 130, 304) : R3(35, 115, 38);
    const R3 base = a + (b - a) * pattern.vein;
    return base + (dark - base) * pattern.inclusion;
  }

private:
  Coefficient coefficient;
};

/// @brief Artistic cloud morphology presets: puffy cumulus, layered stratocumulus, wispy
/// cirrus. Scale the boundary tall for cumulus and wide and shallow for the layered clouds.
enum class CloudType { CUMULUS, STRATOCUMULUS, CIRRUS };

namespace cloud {

inline R1 ramp(R1 x) { return jade::smooth(clamp(0, x, 1)); }

/// @brief Bounded density in [0,1] on [0,1]^3, with y as the vertical axis.
inline R1 density(
  CloudType type, const R3 &uvw, const R3 &offset = R3(0), R1 horizontal_frequency = 1) {
  if (uvw.x <= 0 || uvw.x >= 1 || uvw.y <= 0 || uvw.y >= 1 || uvw.z <= 0 || uvw.z >= 1)
    return 0;

  const R1 edges = ramp(min(uvw.x, 1 - uvw.x) / 0.08f) * ramp(min(uvw.z, 1 - uvw.z) / 0.08f);
  const R3 p = R3(uvw.x * horizontal_frequency, uvw.y, uvw.z * horizontal_frequency) + offset;
  R1       shape, vertical;
  switch (type) {
  case CloudType::CUMULUS: {
    const R3  q(4 * p.x, 2.2f * p.y, 4 * p.z);
    const i32 x      = static_cast<i32>(std::floor(q.x));
    const i32 z      = static_cast<i32>(std::floor(q.z));
    const R1  detail = 0.24f * (jade::fbm(q * 3.f, 3) - 0.5f);
    shape            = 0;
    // Overlapping, irregular lobes give cumulus a rounded silhouette.
    for (i32 dx = -1; dx <= 1; ++dx)
      for (i32 dz = -1; dz <= 1; ++dz)
        for (u32 lobe = 0; lobe < 2; ++lobe) {
          const i32 cx = x + dx, cz = z + dz;
          const u32 seed = 4 * lobe;
          const R3  center(cx + jade::randomCell(cx, 0, cz, seed),
            0.45f + 1.05f * jade::randomCell(cx, 0, cz, seed + 1),
            cz + jade::randomCell(cx, 0, cz, seed + 2));
          const R1  radius = 0.48f + 0.22f * jade::randomCell(cx, 0, cz, seed + 3);
          shape            = max(shape, ramp((radius + detail - (q - center).norm()) / 0.16f));
        }
    vertical = ramp(uvw.y / 0.12f) * ramp((1 - uvw.y) / 0.12f);
    break;
  }
  case CloudType::STRATOCUMULUS: {
    const R1 height = 0.55f + 0.3f * jade::fbm(R3(4 * p.x, 13, 4 * p.z), 3);
    vertical        = ramp(uvw.y / 0.18f) * ramp((height - uvw.y) / 0.18f);
    const R1 mass   = jade::fbm(R3(5 * p.x, 2 * p.y, 5 * p.z), 4);
    shape           = ramp((mass - 0.33f) / 0.27f);
    break;
  }
  case CloudType::CIRRUS: {
    vertical = ramp(uvw.y / 0.3f) * ramp((1 - uvw.y) / 0.3f);
    const R3 q(1.5f * p.x + 2 * p.y, 2 * p.y, 10 * p.z + 1.5f * p.x);
    const R1 mass = jade::fbm(q, 4);
    shape         = ramp((mass - 0.4f) / 0.25f);
    break;
  }
  default:
    throw std::invalid_argument("unknown cloud type");
  }
  return clamp(0, edges * vertical * shape, 1);
}

} // namespace cloud

/// @brief Cloud absorption or scattering coefficient on the medium's [0,1]^3 domain.
/// @details y is up. coefficient is the per-channel maximum, in inverse world-space units;
/// offset varies the noise pattern and horizontal_frequency controls cloud feature size.
/// Use the same type, offset, and frequency for both coefficients.
/// Wrap each texture in TexVol<Spectrum> for HeterogeneousMedium, supplying the sum of the
/// two maximum coefficients as its global majorant. Use SVPT or BPT for heterogeneous media.
class CloudCoefficientTex : public Tex3D<Spectrum> {
  CloudType type;
  Spectrum  coefficient;
  R3        offset;
  R1        horizontal_frequency;

public:
  CloudCoefficientTex(CloudType type, const Spectrum &coefficient, const R3 &offset = R3(0),
    R1 horizontal_frequency = 1)
      : type(type), coefficient(coefficient), offset(offset),
        horizontal_frequency(horizontal_frequency) {
    for (u8 i = 0; i < 3; ++i) {
      if (!std::isfinite(coefficient[i]) || coefficient[i] < 0)
        throw std::invalid_argument("cloud coefficient must be finite and non-negative");
    }
    if (!std::isfinite(horizontal_frequency) || horizontal_frequency <= 0)
      throw std::invalid_argument("cloud horizontal frequency must be finite and positive");
  }

  Spectrum eval(const R3 &uvw) const override {
    return coefficient * cloud::density(type, uvw, offset, horizontal_frequency);
  }
};

/// @brief One tall, detailed cumulus cloud filling its [0,1]^3 domain, with y up.
/// @details half_extent is the boundary's world-space half size; lobes and billows are built in
/// those units so they stay round under non-uniform boundary scaling. The cloud has a flat base
/// and tapering cauliflower turrets. coefficient is the maximum value in inverse world units;
/// supply it as the HeterogeneousMedium global majorant.
class CumulusTex : public Tex3D<Spectrum> {
  struct Lobe {
    R3 center;
    R1 radius;
  };

  Spectrum          coefficient;
  R3                half_extent;
  R3                noise_offset;
  R1                amplitude; ///< billow displacement amplitude, world units
  R1                edge;      ///< density falloff width at the surface, world units
  R1                base;      ///< flat cloud base height in centered world units
  std::vector<Lobe> lobes;

public:
  CumulusTex(const Spectrum &coefficient, const R3 &half_extent, u32 seed = 0)
      : coefficient(coefficient), half_extent(half_extent) {
    for (u8 i = 0; i < 3; ++i) {
      if (!std::isfinite(coefficient[i]) || coefficient[i] < 0)
        throw std::invalid_argument("cloud coefficient must be finite and non-negative");
      if (!std::isfinite(half_extent[i]) || half_extent[i] <= 0)
        throw std::invalid_argument("cumulus half extent must be finite and positive");
    }
    i32  counter = 0;
    auto random  = [&] { return jade::randomCell(counter++, i32(seed), 7, 0x5bd1e995u); };
    noise_offset = R3(100 * random(), 100 * random(), 100 * random());

    const R1 width   = min(half_extent.x, half_extent.z);
    amplitude        = 0.06f * (width + half_extent.y);
    edge             = 0.3f * amplitude;
    const R1 margin  = 0.7f * amplitude + edge;
    base             = -half_extent.y + margin;
    const R1 top     = half_extent.y - margin;
    const R1 reach_x = half_extent.x - margin, reach_z = half_extent.z - margin;
    const R1 max_radius = 0.5f * min(min(reach_x, reach_z), top - base);
    auto     add        = [&](R3 c, R1 r) {
      r   = min(r, max_radius);
      c.x = clamp(-reach_x + r, c.x, reach_x - r);
      c.z = clamp(-reach_z + r, c.z, reach_z - r);
      c.y = min(c.y, top - r);
      lobes.push_back({c, r});
    };

    // Tapering turrets rise from a shared base; the first is the main tower.
    const R1  r0      = 0.42f * min(reach_x, reach_z);
    const u32 turrets = 4 + u32(4 * random());
    for (u32 t = 0; t < turrets; ++t) {
      const R1 angle = TWO_PI * random(), dist = (t == 0 ? 0.15f : 0.55f) * random();
      const R1 rise   = t == 0 ? 0.8f + 0.2 * random() : 0.35f + 0.5f * random();
      const R1 lean_x = 0.25f * (random() - 0.5f), lean_z = 0.25f * (random() - 0.5f);
      R1       r = r0 * (t == 0 ? 1.f : 0.7f + 0.3f * random());
      R3       c(
        std::cos(angle) * dist * reach_x, base + 0.55f * r, std::sin(angle) * dist * reach_z);
      while (true) {
        add(c, r);
        if (lobes.back().center.y + lobes.back().radius >= base + rise * (top - base) ||
            r < 0.15f * r0)
          break;
        const R1 step = 0.55f * r;
        c.y += step;
        c.x += lean_x * step + 0.15f * r * (random() - 0.5f);
        c.z += lean_z * step + 0.15f * r * (random() - 0.5f);
        r *= 0.86f;
      }
    }
    // Low skirt lobes broaden the flat base.
    for (u32 i = 0; i < 4; ++i) {
      const R1 angle = TWO_PI * random(), dist = 0.6f + 0.3f * random();
      const R1 r = r0 * (0.5f + 0.2f * random());
      add(
        R3(std::cos(angle) * dist * reach_x, base + 0.5f * r, std::sin(angle) * dist * reach_z),
        r);
    }
    // Two generations of smaller bulges on upward-facing surfaces give the cauliflower look.
    for (u32 generation = 0; generation < 2; ++generation) {
      const size_t parents = lobes.size();
      const u32    count   = generation == 0 ? 30 : 60;
      for (u32 i = 0; i < count; ++i) {
        const Lobe parent = lobes[min(parents - 1, size_t(random() * parents))];
        Vec3       dir(2 * random() - 1, 2 * random() - 0.4f, 2 * random() - 1);
        if (dir.norm() < 1e-3f) dir = Vec3(0, 1, 0);
        dir            = dir.normalized();
        const R1 scale = generation == 0 ? 0.35f + 0.4f * random() : 0.45f + 0.15f * random();
        add(parent.center + (generation == 0 ? 0.8f : 0.85f) * parent.radius * dir,
          scale * parent.radius);
      }
    }
  }

  Spectrum eval(const R3 &uvw) const override {
    if (uvw.x <= 0 || uvw.x >= 1 || uvw.y <= 0 || uvw.y >= 1 || uvw.z <= 0 || uvw.z >= 1)
      return Spectrum(0);
    const R3 p((2 * uvw.x - 1) * half_extent.x, (2 * uvw.y - 1) * half_extent.y,
      (2 * uvw.z - 1) * half_extent.z);
    const R1 floor = cloud::ramp((p.y - base) / edge);
    if (floor <= 0) return Spectrum(0);

    const R1 reach = 0.7f * amplitude + edge;
    R1       field = -reach;
    for (const Lobe &lobe : lobes) {
      const R3 d     = p - lobe.center;
      const R1 bound = lobe.radius + reach;
      if (d % d >= bound * bound) continue;
      field = max(field, lobe.radius - std::sqrt(d % d));
    }
    if (field <= -reach) return Spectrum(0);

    // Billow noise bulges outward between sharp creases.
    const R3 q = p * (0.5f / amplitude) + noise_offset;
    const R1 billow =
      (std::abs(2 * jade::noise(q) - 1) + 0.5f * std::abs(2 * jade::noise(2.f * q) - 1) +
        0.25f * std::abs(2 * jade::noise(4.f * q) - 1)) /
      1.75f;
    return coefficient * (floor * cloud::ramp((field + amplitude * (billow - 0.3f)) / edge));
  }
};

class SparseCloudTex : public Tex3D<Spectrum> {
  CloudCoefficientTex cloud;
  R3                  offset;
  R1                  threshold;
  R1                  frequency;

public:
  SparseCloudTex(
    CloudType type, const Spectrum &coefficient, const R3 &offset, R1 threshold, R1 frequency)
      : cloud(type, coefficient, offset, frequency), offset(offset), threshold(threshold),
        frequency(frequency) {}

  Spectrum eval(const R3 &uvw) const override {
    const R1 weather =
      jade::fbm(R3(5 * frequency * uvw.x + offset.x, 11, 5 * frequency * uvw.z + offset.z), 3);
    return cloud.eval(uvw) * cloud::ramp((weather - threshold) / 0.07f);
  }
};

class RadialAirTex : public Tex3D<Spectrum> {
  R1       earth_radius, outer_radius;
  Spectrum sea_level;

public:
  RadialAirTex(R1 earth_radius, R1 outer_radius, const Spectrum &sea_level)
      : earth_radius(earth_radius), outer_radius(outer_radius), sea_level(sea_level) {}

  Spectrum eval(const R3 &uvw) const override {
    const R3 p        = (2.f * uvw - R3(1)) * outer_radius;
    const R1 altitude = std::hypot(double(p.x), double(p.y), double(p.z)) - earth_radius;
    return sea_level * std::exp(-std::max(0.f, altitude) / 20.f);
  }
};

class SphericalCloudTex : public Tex3D<Spectrum> {
  std::unique_ptr<Tex3D<Spectrum>> texture;
  R1                               earth_radius, bottom, top;
  R2                               field_x, field_z;

public:
  SphericalCloudTex(std::unique_ptr<Tex3D<Spectrum>> texture, R1 earth_radius, R1 bottom,
    R1 top, const R2 &field_x, const R2 &field_z)
      : texture(std::move(texture)), earth_radius(earth_radius), bottom(bottom), top(top),
        field_x(field_x), field_z(field_z) {}

  Spectrum eval(const R3 &uvw) const override {
    const R3 p        = (2.f * uvw - R3(1)) * (earth_radius + top);
    const R1 altitude = std::hypot(double(p.x), double(p.y), double(p.z)) - earth_radius;
    if (p.y <= 0 || altitude <= bottom || altitude >= top) return Spectrum(0);
    const R1 x = earth_radius * std::atan2(p.x, p.y);
    const R1 z = earth_radius * std::atan2(p.z, p.y);
    return texture->eval({(x - field_x.x) / (field_x.y - field_x.x),
      (altitude - bottom) / (top - bottom), (z - field_z.x) / (field_z.y - field_z.x)});
  }
};

} // namespace eos
