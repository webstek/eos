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

#include <cmath>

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
  R1 result = 0;
  for (i32 dx = 0; dx <= 1; ++dx)
    for (i32 dy = 0; dy <= 1; ++dy)
      for (i32 dz = 0; dz <= 1; ++dz)
        result += randomCell(x + dx, y + dy, z + dz) * (dx ? u : 1 - u) *
                  (dy ? v : 1 - v) * (dz ? w : 1 - w);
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
  const i32 x = static_cast<i32>(std::floor(p.x));
  const i32 y = static_cast<i32>(std::floor(p.y));
  const i32 z = static_cast<i32>(std::floor(p.z));
  const R3  f = p - R3(x, y, z);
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
        const R3 d = point - f;
        best = min(best, d % d);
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
  const R3 warp = 2.f * R3(fbm(q, 3), fbm(q + R3(17, 31, 47), 3),
                           fbm(q + R3(59, 71, 83), 3)) - R3(1);
  const R3 warped = p + 0.015f * warp;
  const R1 cloud = fbm(warped * 60.f, 4);
  const R1 mottling = smooth(clamp(0, (cloud - 0.28f) / 0.43f, 1));
  const R1 vein_noise = fbm(warped * 38.f + R3(11, 23, 37), 3);
  const R1 sheets = 1.f - smooth(clamp(0, (abs(vein_noise - 0.5f) - 0.018f) / 0.045f, 1));
  const R1 crystals = 1.f - smooth(clamp(0, worley(warped * 110.f) / 0.35f, 1));
  const R1 vein = 1.f - (1.f - sheets) * (1.f - 0.6f * crystals);
  const R1 inclusion_noise = fbm(warped * 55.f + R3(41, 13, 29), 3);
  const R1 inclusion = smooth(clamp(0, (inclusion_noise - 0.53f) / 0.13f, 1));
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

} // namespace eos
