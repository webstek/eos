#include "data/proceduraltextures.hpp"

#include <cassert>
#include <cmath>

int main() {
  using namespace eos;
  JadeCoefficientTex absorption(JadeCoefficientTex::Coefficient::ABSORPTION);
  JadeCoefficientTex scattering(JadeCoefficientTex::Coefficient::SCATTERING);
  R1 low_vein = 1, high_vein = 0, high_inclusion = 0;
  R1 min_green_absorption = R1_SUP, max_green_absorption = 0;
  bool found_inclusion = false, found_base = false;
  for (int x = -12; x <= 12; ++x) {
    for (int y = -8; y <= 8; ++y) {
      for (int z = -4; z <= 4; ++z) {
        const R3 p(x * 0.005f, y * 0.005f, z * 0.005f);
        const R3 uvw = (p + R3(1)) * 0.5f;
        const R3 recovered_p = 2.f * uvw - R3(1);
        const auto pattern = jade::pattern(recovered_p);
        assert(pattern.vein >= 0 && pattern.vein <= 1);
        assert(pattern.inclusion >= 0 && pattern.inclusion <= 1);
        assert(pattern.vein == jade::pattern(recovered_p).vein);
        low_vein = min(low_vein, pattern.vein);
        high_vein = max(high_vein, pattern.vein);
        high_inclusion = max(high_inclusion, pattern.inclusion);
        const R3 a = absorption.eval(uvw);
        const R3 s = scattering.eval(uvw);
        min_green_absorption = min(min_green_absorption, a.y);
        max_green_absorption = max(max_green_absorption, a.y);
        assert(a.x >= 0 && a.y >= 0 && a.z >= 0);
        assert(s.x >= 0 && s.y >= 0 && s.z >= 0);
        assert(s.x + a.x <= 338.01f && s.y + a.y <= 363.01f && s.z + a.z <= 352.01f);
        assert(1.5f * (s.x + a.x) >= 338.f);
        assert(1.5f * (s.y + a.y) >= 363.f);
        assert(1.5f * (s.z + a.z) >= 352.f);
        const R3 albedo = s / (s + a);
        if (pattern.inclusion > 0.95f) {
          found_inclusion = true;
          assert(albedo.y > 0.38f && albedo.y > 2.5f * albedo.x);
          assert(albedo.y > 2.5f * albedo.z);
        }
        if (pattern.inclusion < 0.05f && pattern.vein < 0.2f) {
          found_base = true;
          assert(albedo.y > albedo.x && albedo.y > albedo.z);
        }
        const R3 base_a = R3(65, 8, 48) + (R3(18, 3, 12) - R3(65, 8, 48)) * pattern.vein;
        const R3 base_s = R3(180, 260, 200) + (R3(320, 360, 340) - R3(180, 260, 200)) * pattern.vein;
        assert((a - (base_a + (R3(295, 130, 304) - base_a) * pattern.inclusion)).norm() < 0.02f);
        assert((s - (base_s + (R3(35, 115, 38) - base_s) * pattern.inclusion)).norm() < 0.02f);
      }
    }
  }
  assert(high_vein - low_vein > 0.8f);
  assert(high_inclusion > 0.9f);
  assert(found_inclusion && found_base);
  assert(min_green_absorption < 4.f && max_green_absorption > 120.f);
  assert(std::abs(jade::noise(R3(-0.00001f, 0.23f, -0.5f)) -
                  jade::noise(R3(0.00001f, 0.23f, -0.5f))) < 0.001f);

  for (int i = -10; i <= 10; ++i) {
    const R3 p(i * 0.37f, i * 0.61f + 0.3f, i * 0.19f - 0.4f);
    const int x = static_cast<int>(std::floor(p.x));
    const int y = static_cast<int>(std::floor(p.y));
    const int z = static_cast<int>(std::floor(p.z));
    R1 nearest = R1_SUP;
    for (int dx = -3; dx <= 3; ++dx)
      for (int dy = -3; dy <= 3; ++dy)
        for (int dz = -3; dz <= 3; ++dz) {
          const int cx = x + dx, cy = y + dy, cz = z + dz;
          const R3 feature = R3(cx, cy, cz) +
            R3(jade::randomCell(cx, cy, cz, 1), jade::randomCell(cx, cy, cz, 2),
              jade::randomCell(cx, cy, cz, 3));
          nearest = min(nearest, (feature - p).norm());
        }
    assert(std::abs(jade::worley(p) - nearest) < 0.00001f);
  }
}
