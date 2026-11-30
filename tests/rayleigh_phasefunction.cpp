#include "core/phasefunctions.hpp"

#include <cassert>
#include <cmath>

int main() {
  using namespace eos;
  const Vec3 axis = Vec3(1, -2, 3).normalized();
  const Vec3 perpendicular = orthoBasis(axis).e0;
  const PhaseFunction phase = RayleighPF();

  assert(std::abs(pf::phi(phase, axis, axis) - 1.5f * INV_4PI) < 1e-6f);
  assert(std::abs(pf::phi(phase, axis, -axis) - 1.5f * INV_4PI) < 1e-6f);
  assert(std::abs(pf::phi(phase, axis, perpendicular) - 0.75f * INV_4PI) < 1e-6f);
  const auto base = orthoBasis(axis);
  const auto azimuth0 = pf::sampleDir(phase, axis, {0.5f, 0.f});
  const auto azimuth90 = pf::sampleDir(phase, axis, {0.5f, 0.25f});
  assert(azimuth0 && azimuth90);
  assert((azimuth0->u - base.e0).norm() < 1e-6f);
  assert((azimuth90->u - base.e1).norm() < 1e-6f);

  const int count = 20000;
  double integral = 0, mean_cos = 0, mean_cos2 = 0;
  for (int i = 0; i < count; ++i) {
    const R1 c = -1.f + 2.f * (i + 0.5f) / count;
    integral += rayleigh(c) * (4.0 * PI / count);

    const R1 u = (i + 0.5f) / count;
    const auto sample = pf::sampleDir(phase, axis, {u, ((i * 7919) % count + 0.5f) / count});
    assert(sample);
    const R1 cos_theta = sample->u % axis;
    const R1 cdf = (cos_theta * cos_theta * cos_theta + 3 * cos_theta + 4) / 8;
    assert(std::abs(cdf - u) < 1e-6f);
    assert(std::abs(sample->u.norm() - 1) < 1e-6f);
    assert(std::abs(sample->pdf - pf::pdfDir(phase, sample->u, axis)) < 1e-6f);
    assert(std::abs(sample->phi - pf::phi(phase, sample->u, axis)) < 1e-6f);
    assert(sample->weight == 1);
    mean_cos += cos_theta / count;
    mean_cos2 += cos_theta * cos_theta / count;
  }
  assert(std::abs(integral - 1) < 1e-6);
  assert(std::abs(mean_cos) < 1e-6);
  assert(std::abs(mean_cos2 - 0.4) < 1e-6);
  assert(std::abs(sampleRayleighCos(0) + 1) < 1e-6f);
  assert(std::abs(sampleRayleighCos(0.5f)) < 1e-6f);
  assert(std::abs(sampleRayleighCos(1) - 1) < 1e-6f);
}
