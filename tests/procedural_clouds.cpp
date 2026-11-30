#include "core/media.hpp"
#include "data/proceduraltextures.hpp"

#include <algorithm>
#include <cassert>
#include <cmath>
#include <memory>
#include <stdexcept>

int main() {
  using namespace eos;
  const CloudType types[] = {CloudType::CUMULUS, CloudType::STRATOCUMULUS, CloudType::CIRRUS};
  const Spectrum sigma_a = R3(0.01f, 0.02f, 0.03f);
  const Spectrum sigma_s = R3(0.2f, 0.3f, 0.4f);
  const R3 offset(1.2f, -0.3f, 2.1f);
  double difference[3] = {};

  for (const CloudType type : types) {
    CloudCoefficientTex absorption(type, sigma_a, offset);
    CloudCoefficientTex scattering(type, sigma_s, offset);
    HeterogeneousMedium medium(1, 0,
      std::make_unique<TexVol<Spectrum>>(std::make_unique<CloudCoefficientTex>(absorption)),
      std::make_unique<TexVol<Spectrum>>(std::make_unique<CloudCoefficientTex>(scattering)),
      HenyeyGreensteinPF(0.85f), sigma_a + sigma_s);
    R1 minimum = 1, maximum = 0;
    for (int x = 0; x <= 20; ++x)
      for (int y = 0; y <= 20; ++y)
        for (int z = 0; z <= 20; ++z) {
          const R3 p(x / 20.f, y / 20.f, z / 20.f);
          const R1 d = cloud::density(type, p, offset);
          assert(std::isfinite(d) && d >= 0 && d <= 1);
          assert(d == cloud::density(type, p, offset));
          if (x == 0 || x == 20 || y == 0 || y == 20 || z == 0 || z == 20)
            assert(d == 0);
          minimum = min(minimum, d);
          maximum = max(maximum, d);
          const MediumInteraction properties = medium.sampleProperties(2.f * p - R3(1));
          for (u8 i = 0; i < 3; ++i) {
            assert(std::abs(properties.sigma_a[i] - sigma_a[i] * d) < 1e-6f);
            assert(std::abs(properties.sigma_s[i] - sigma_s[i] * d) < 1e-6f);
            assert(properties.sigma_t()[i] <= (sigma_a + sigma_s)[i] + 1e-6f);
          }
          if (type == CloudType::CUMULUS) {
            difference[0] += std::abs(d - cloud::density(CloudType::STRATOCUMULUS, p, offset));
            difference[1] += std::abs(d - cloud::density(CloudType::CIRRUS, p, offset));
          } else if (type == CloudType::STRATOCUMULUS) {
            difference[2] += std::abs(d - cloud::density(CloudType::CIRRUS, p, offset));
          }
        }
    assert(minimum == 0 && maximum > 0.3f);
    assert(cloud::density(type, R3(-0.1f, 0.5f, 0.5f), offset) == 0);
    assert(cloud::density(type, R3(1.1f, 0.5f, 0.5f), offset) == 0);
    const Ray ray = {{0, 0, 0}, {1, 0, 0}};
    const auto sample = medium.sampleMajorant({ray, 0, 0.1f}, 0, 0.5f);
    for (u8 i = 0; i < 3; ++i)
      assert(sample.sigma_maj[i] == (sigma_a + sigma_s)[i]);
  }
  for (double d : difference) assert(d > 100);
  assert(cloud::density(CloudType::CUMULUS, R3(0.5f), R3(0)) !=
         cloud::density(CloudType::CUMULUS, R3(0.5f), offset));

  const CloudCoefficientTex fine_cloud(CloudType::CUMULUS, Spectrum(1), offset, 6);
  const CloudCoefficientTex coarse_cloud(CloudType::CUMULUS, Spectrum(1), offset);
  double fine_variation = 0, coarse_variation = 0;
  for (int x = 10; x < 90; ++x)
    for (int z = 10; z < 90; ++z) {
      const R3 p(x / 100.f, 0.4f, z / 100.f);
      const R3 next = p + R3(0.005f, 0, 0);
      fine_variation += std::abs(fine_cloud.eval(p)[0] - fine_cloud.eval(next)[0]);
      coarse_variation += std::abs(coarse_cloud.eval(p)[0] - coarse_cloud.eval(next)[0]);
    }
  assert(fine_variation > 2 * coarse_variation);
  assert(fine_cloud.eval(R3(0, 0.5f, 0.5f))[0] == 0);

  R1 low_top = 1, high_top = 0;
  for (int x = 1; x < 32; ++x)
    for (int z = 1; z < 32; ++z) {
      R1 top = 0;
      for (int y = 1; y < 32; ++y)
        if (cloud::density(CloudType::CUMULUS, R3(x / 32.f, y / 32.f, z / 32.f),
              R3(0), 3) > 0.3f)
          top = y / 32.f;
      if (top > 0) {
        low_top = min(low_top, top);
        high_top = max(high_top, top);
      }
    }
  assert(low_top < 0.4f && high_top > 0.75f);

  double along = 0, across = 0;
  for (int x = 1; x < 9; ++x)
    for (int z = 1; z < 9; ++z) {
      const R3 p(x / 10.f, 0.5f, z / 10.f);
      const R1 d = cloud::density(CloudType::CIRRUS, p, offset);
      along += std::abs(d - cloud::density(CloudType::CIRRUS, p + R3(0.01f, 0, 0), offset));
      across += std::abs(d - cloud::density(CloudType::CIRRUS, p + R3(0, 0, 0.01f), offset));
    }
  assert(across > 1.3 * along);

  bool rejected = false;
  try {
    CloudCoefficientTex invalid(CloudType::CUMULUS, R3(-1, 0, 0));
  } catch (const std::invalid_argument &) {
    rejected = true;
  }
  assert(rejected);

  rejected = false;
  try {
    CloudCoefficientTex invalid(CloudType::CUMULUS, Spectrum(1), R3(0), 0);
  } catch (const std::invalid_argument &) {
    rejected = true;
  }
  assert(rejected);

  rejected = false;
  try {
    HeterogeneousMedium invalid(1, 0,
      std::make_unique<TexVol<Spectrum>>(std::make_unique<CloudCoefficientTex>(
        CloudType::CUMULUS, sigma_a)),
      std::make_unique<TexVol<Spectrum>>(std::make_unique<CloudCoefficientTex>(
        CloudType::CUMULUS, sigma_s)),
      IsotropicPF(), Spectrum(-1));
  } catch (const std::invalid_argument &) {
    rejected = true;
  }
  assert(rejected);

  // Single cumulus clouds: flat base, tall turrets, empty boundary, and seed variation.
  const R3 half_extent(2.5f, 1.6f, 2.5f);
  const R1 base_uvw = 0.06f * (2.5f + 1.6f) / (2 * half_extent.y);
  R1       seed_difference = 0;
  for (u32 seed = 0; seed < 4; ++seed) {
    const CumulusTex cumulus(Spectrum(1), half_extent, seed);
    const CumulusTex other(Spectrum(1), half_extent, seed + 10);
    R1 top = 0, base_coverage = 0;
    for (int x = 0; x < 32; ++x)
      for (int z = 0; z < 32; ++z) {
        const R1 u = (x + 0.5f) / 32, w = (z + 0.5f) / 32;
        assert(cumulus.eval(R3(u, 0.5f * base_uvw, w))[0] == 0);
        assert(cumulus.eval(R3(0.005f, (x + 0.5f) / 32, w))[0] < 1e-3f);
        assert(cumulus.eval(R3(u, 0.995f, w))[0] < 1e-3f);
        base_coverage += cumulus.eval(R3(u, base_uvw + 0.05f, w))[0] > 0.5f ? 1.f / 1024 : 0;
        for (int y = 0; y < 32; ++y) {
          const R3 p(u, (y + 0.5f) / 32, w);
          const R1 d = cumulus.eval(p)[0];
          assert(d >= 0 && d <= 1);
          if (d > 0.5f) top = std::max(top, p.y);
          seed_difference += std::abs(d - other.eval(p)[0]);
        }
      }
    assert(base_coverage > 0.1f);
    assert(top > 0.8f);
  }
  assert(seed_difference > 1000);

  rejected = false;
  try {
    CumulusTex invalid(Spectrum(1), R3(1, 0, 1));
  } catch (const std::invalid_argument &) {
    rejected = true;
  }
  assert(rejected);
}
