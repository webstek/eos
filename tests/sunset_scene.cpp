#include "data/testscenes.hpp"

#include "core/lights.hpp"
#include "core/phasefunctions.hpp"

#include <algorithm>
#include <cassert>
#include <cmath>
#include <variant>

using namespace eos;

namespace {
bool overlaps(const Bounds &a, const Bounds &b) {
  return a.lb.x < b.ub.x && b.lb.x < a.ub.x && a.lb.y < b.ub.y && b.lb.y < a.ub.y &&
         a.lb.z < b.ub.z && b.lb.z < a.ub.z;
}

bool hitsCloud(const Instance &instance, const Ray &ray, R1 step, int steps) {
  const auto *medium = dynamic_cast<const HeterogeneousMedium *>(instance.media.interior.medium.ptr);
  assert(medium);
  for (int i = 1; i <= steps; ++i) {
    const Pnt3 p = instance.transform.inversePnt(ray(i * step));
    if (std::abs(p.x) < 1 && std::abs(p.y) < 1 && std::abs(p.z) < 1 &&
        medium->sampleProperties(p).sigma_s[0] > 0.5f)
      return true;
  }
  return false;
}
} // namespace

int main() {
  const auto scene = sunset(0);
  constexpr int first_cumulus = 6, cumulus_count = 11;
  assert(scene->camera && scene->aggregates.size() == 1);
  assert(scene->instances.size() == first_cumulus + cumulus_count);
  assert(scene->media.size() == 5 + cumulus_count);
  const Instance &atmosphere = scene->instances[0];
  const Instance &stratocumulus = scene->instances[1];
  const Instance &cirrus = scene->instances[2];
  const Instance &ground = scene->instances[3];
  const Instance &sun_instance = scene->instances[4];
  const Instance &teapot = scene->instances[5];
  const Medium *air = atmosphere.media.interior.medium.ptr;
  const Bounds outer = atmosphere.bounds();

  R1 cumulus_top = 0, cumulus_base = R1_SUP;
  for (size_t i = 1; i < scene->instances.size(); ++i) {
    if (i == 3 || i == 4) continue;
    const Instance &cloud = scene->instances[i];
    const Bounds b = cloud.bounds();
    assert(cloud.media.exterior.medium.ptr == air);
    assert(b.lb.x > outer.lb.x && b.ub.x < outer.ub.x);
    assert(b.lb.y > outer.lb.y && b.ub.y < outer.ub.y);
    assert(b.lb.z > outer.lb.z && b.ub.z < outer.ub.z);
    if (i < first_cumulus - 1) continue;
    cumulus_top = std::max(cumulus_top, b.ub.y);
    cumulus_base = std::min(cumulus_base, b.lb.y);
    for (size_t j = first_cumulus - 1; j < i; ++j)
      assert(!overlaps(b, scene->instances[j].bounds()));
  }
  assert(stratocumulus.bounds().lb.y - cumulus_top > 4);
  assert(cirrus.bounds().lb.y - stratocumulus.bounds().ub.y > 3);

  const Ray ray = scene->camera->sampleRay({R2(0.5f), R2(0.5f)}).ray;
  assert(ground.bounds().ub.y < ray.o.y && ray.o.y < cumulus_base);
  assert(ground.media.interior.medium.ptr == air && ground.media.exterior.medium.ptr == air);

  // The teapot keeps its spout-to-handle axis across the view.
  const Bounds teapot_bounds = teapot.bounds();
  assert(teapot_bounds.ub.x - teapot_bounds.lb.x > teapot_bounds.ub.z - teapot_bounds.lb.z);

  constexpr int N = 24;
  int teapot_rays = 0, ground_rays = 0, cumulus_seen = 0, layer_rays[2] = {};
  bool cumulus_visible[cumulus_count] = {};
  for (int x = 0; x < N; ++x)
    for (int y = 0; y < N; ++y) {
      const Ray view =
        scene->camera->sampleRay({R2((x + 0.5f) / N, (y + 0.5f) / N), R2(0.5f)}).ray;
      if (ground.intersect(view, TOL, R1_SUP)) ++ground_rays;
      if (hitsCloud(teapot, view, 0.05f, 400)) ++teapot_rays;
      for (int layer = 0; layer < 2; ++layer) {
        const auto *medium = dynamic_cast<const HeterogeneousMedium *>(
          scene->instances[layer + 1].media.interior.medium.ptr);
        for (int step = 1; step <= 120; ++step) {
          const Pnt3 p = scene->instances[layer + 1].transform.inversePnt(view(step * 0.5f));
          if (std::abs(p.x) < 1 && std::abs(p.y) < 1 && std::abs(p.z) < 1 &&
              medium->sampleProperties(p).sigma_s[0] > 0.01f) {
            ++layer_rays[layer];
            break;
          }
        }
      }
      for (int c = 0; c < cumulus_count; ++c)
        if (!cumulus_visible[c] &&
            hitsCloud(scene->instances[first_cumulus + c], view, 0.25f, 560))
          cumulus_visible[c] = true;
    }
  for (bool seen : cumulus_visible) cumulus_seen += seen;
  assert(teapot_rays > 0.15f * N * N);
  assert(ground_rays > 0.12f * N * N && ground_rays < 0.45f * N * N);
  assert(cumulus_seen >= 3);
  assert(layer_rays[0] >= 10 && layer_rays[1] >= 10);

  const auto air_sample = air->sampleMajorant({ray, 0, 100}, 2, 0.1f);
  assert(air_sample.intr && air_sample.intr->pf);
  assert(std::holds_alternative<RayleighPF>(air_sample.intr->pf.val));
  assert(std::abs(air_sample.intr->sigma_s[0] - 0.0058f) < 1e-6f);
  assert(std::abs(air_sample.intr->sigma_s[1] - 0.0135f) < 1e-6f);
  assert(std::abs(air_sample.intr->sigma_s[2] - 0.0331f) < 1e-6f);

  const auto *sun = dynamic_cast<const AreaLight *>(scene->lights[1].get());
  assert(sun && sun->dirAttenuation(0.9f) > 0.4f * sun->dirAttenuation(1));
  const Pnt3 sun_position = sun->centroid();
  const Bounds sun_bounds = sun_instance.bounds();
  assert(sun_bounds.lb.y > cumulus_top && sun_bounds.ub.y < stratocumulus.bounds().lb.y);
  assert(sun_instance.media.interior.medium.ptr == air);
  assert(sun_instance.media.exterior.medium.ptr == air);

  // The sun is left of the frame's left edge.
  const Ray left_edge = scene->camera->sampleRay({R2(0, 0.5f), R2(0.5f)}).ray;
  const Ray right_edge = scene->camera->sampleRay({R2(1, 0.5f), R2(0.5f)}).ray;
  auto horizontal = [](Vec3 v) { return Vec3(v.x, 0, v.z).normalized(); };
  const Vec3 view_h = horizontal(ray.u);
  const Vec3 sun_direction = (sun_position - ray.o).normalized();
  assert(horizontal(sun_direction) % (horizontal(right_edge.u) - horizontal(left_edge.u)) < 0);
  assert(horizontal(sun_direction) % view_h < horizontal(left_edge.u) % view_h);

  // A long, low path through the air reddens the sunlight.
  const R1 sun_distance = (sun_position - ray.o).norm();
  assert(sun_distance > 350);
  for (size_t i = 1; i < scene->instances.size(); ++i)
    if (i != 3 && i != 4)
      assert(!scene->instances[i].intersect({ray.o, sun_direction}, TOL, sun_distance));
  const Spectrum sun_transmittance = air->transmittance({ray.o, sun_direction}, sun_distance);
  assert(sun_transmittance[0] > 20 * sun_transmittance[1]);
  assert(sun_transmittance[0] > 1000 * sun_transmittance[2]);

  // Sunlight reaches the visible ground in front of the camera from above the horizon.
  const Ray down = scene->camera->sampleRay({R2(0.5f, 0.02f), R2(0.5f)}).ray;
  const auto ground_hit = ground.intersect(down, TOL, R1_SUP);
  assert(ground_hit);
  const Pnt3 ground_point = ground_hit->geom.p;
  const auto sun_sample = sun->sampleLi(LightSampleCtx(ground_point), {0.5f, 0.5f});
  assert(sun_sample && sun_sample->Li.nonzero());
  const Vec3 to_sun = (sun_position - ground_point).normalized();
  assert(to_sun.y > 0.01f);
  for (size_t i = 1; i < scene->instances.size(); ++i)
    if (i != 3 && i != 4)
      assert(!scene->instances[i].intersect({ground_point, to_sun}, TOL, sun_distance));

  const auto scaffold = trc(0);
  assert(scaffold->camera && !scaffold->instances.empty() && !scaffold->aggregates.empty());
}
