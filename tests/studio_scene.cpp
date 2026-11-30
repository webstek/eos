#include "data/testscenes.hpp"

#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <variant>

int main() {
  using namespace eos;
  const auto scene = studio(0);
  assert(scene->camera && scene->aggregates.size() == 1);
  assert(scene->lights.size() == 2);

  const Instance &ground = scene->instances[0];
  const Instance &key_plane = scene->instances[scene->instances.size() - 2];
  const Instance &fill_plane = scene->instances.back();
  assert(ground.prim->geom.ptr == scene->geometry[3].get());
  assert(dynamic_cast<const MeshGeometry *>(ground.prim->geom.ptr));
  const auto *key = dynamic_cast<const AreaLight *>(scene->lights[0].get());
  const auto *fill = dynamic_cast<const AreaLight *>(scene->lights[1].get());
  assert(key && fill);
  assert(key_plane.prim->geom->invSA(key_plane.transform) < 1.f / 20000);
  assert(key->dirAttenuation(0.9f) < 0.01f * key->dirAttenuation(1));
  assert(fill->dirAttenuation(0.5f) == fill->dirAttenuation(1));
  assert((fill_plane.transform.z.normalized() - R3(0, 0, -1)).norm() < 1e-5f);
  const Pnt3 fill_position = fill->centroid();
  const auto aimed = key->sampleLi(
    LightSampleCtx(Pnt3(fill_position.x, fill_position.y, 0)), R2(0.5f));
  assert(aimed && aimed->Li.nonzero());
  assert((key_plane.transform.z.normalized() + aimed->u_l).norm() < 1e-5f);
  const auto overhead = fill->sampleLi(
    LightSampleCtx(Pnt3(fill_position.x, fill_position.y, 0)), R2(0.5f));
  assert(overhead && (overhead->u_l - R3(0, 0, 1)).norm() < 1e-5f);
  for (const Instance *emitter : {&key_plane, &fill_plane}) {
    for (R1 u : {-1.f, 0.f, 1.f})
      for (R1 v : {-1.f, 0.f, 1.f})
        assert(!scene->camera->sampleWe(
          {emitter->transform.forwardPnt({u, v, 0}), R2(0.5f)}));
  }

  int teapots = 0, spheres = 0, solids[5] = {}, mixtures = 0;
  Bounds arrangement;
  const Material *mixed_material = nullptr;
  const Instance *mixed_sphere = nullptr;
  struct Fingerprint {
    size_t type;
    std::array<R1, 15> values;
  };
  std::vector<Fingerprint> fingerprints;
  for (size_t i = 1; i + 2 < scene->instances.size(); ++i) {
    const Instance &object = scene->instances[i];
    const Bounds bounds = object.bounds();
    arrangement += bounds;
    assert(std::abs(bounds.lb.z - 0.002f) < 1e-4f);
    const Pnt3 center = bounds.centroid();
    const auto floor = ground.intersect({{center.x, center.y, 0.001f}, {0, 0, -1}}, 0, 1);
    assert(floor && std::abs(floor->geom.p.z) < 1e-5f);
    assert(object.media.exterior.medium.ptr == scene->media[0].get());
    const bool is_teapot = object.prim->geom.ptr == scene->geometry[2].get();
    teapots += is_teapot;
    spheres += object.prim->geom.ptr == scene->geometry[1].get();
    for (int solid = 0; solid < 5; ++solid)
      solids[solid] += object.prim->geom.ptr == scene->geometry[solid + 4].get();
    const Bounds local = object.prim->bounds();
    const R3 size = local.ub - local.lb;
    const R1 extent = std::max({size.x, size.y, size.z}) * object.transform.x.norm();
    assert(std::abs(extent - (is_teapot ? 5.f : 1.f)) < 1e-4f);
    const Pnt3 key_local = key_plane.transform.inversePnt(center);
    assert(std::abs(key_local.x) < 1 && std::abs(key_local.y) < 1);
    const auto key_sample = key->sampleLi(
      LightSampleCtx(center), R2(0.5f * (key_local.x + 1), 0.5f * (key_local.y + 1)));
    assert(key_sample && key_sample->Li.nonzero());

    if (dynamic_cast<const MixtureMaterial *>(object.prim->surf->material.ptr)) {
      ++mixtures;
      mixed_material = object.prim->surf->material.ptr;
      mixed_sphere = &object;
    }
    if (i <= 3) {
      assert(is_teapot);
      const auto projection = scene->camera->sampleWe({center, R2(0.5f)});
      assert(projection && projection->uv_film.x > 0.02f && projection->uv_film.x < 0.98f);
      assert(projection->uv_film.y > 0.02f && projection->uv_film.y < 0.98f);
      const Pnt3 eye = scene->camera->sampleRay({R2(0.5f), R2(0.5f)}).ray.o;
      assert((eye - center).norm() < 15);
    }
    Fingerprint fingerprint{};
    for (int k = 0; k < 3; ++k) {
      GeometryIntersection geom{};
      geom.uv = R2(0.02f + 0.11f * k, 0.03f);
      const BxDF bxdf = object.prim->surf->material->bxdf(geom, object.media, 500);
      fingerprint.type = bxdf.index();
      const auto sample = bxdf::sampleDir(
        bxdf, {0, 0, 1}, 0.37f, R2(0.31f, 0.73f), TransportType::RADIANCE);
      assert(sample && std::isfinite(sample->pdf) && sample->pdf > 0);
      for (int channel = 0; channel < 3; ++channel)
        fingerprint.values[5 * k + channel] = sample->weight[channel];
      fingerprint.values[5 * k + 3] = sample->pdf;
      fingerprint.values[5 * k + 4] = sample->w.z;
    }
    for (size_t j = 1; j < i; ++j) {
      const Instance &other = scene->instances[j];
      const Bounds other_bounds = other.bounds();
      assert(bounds.lb.x >= other_bounds.ub.x + 0.049f ||
             bounds.ub.x + 0.049f <= other_bounds.lb.x ||
             bounds.lb.y >= other_bounds.ub.y + 0.049f ||
             bounds.ub.y + 0.049f <= other_bounds.lb.y);
      assert(object.prim->surf->material.ptr != other.prim->surf->material.ptr);
      if (object.prim->geom.ptr == other.prim->geom.ptr) {
        const Fingerprint &prior = fingerprints[j - 1];
        bool different = fingerprint.type != prior.type;
        for (size_t k = 0; k < fingerprint.values.size(); ++k)
          different |= std::abs(fingerprint.values[k] - prior.values[k]) > 1e-6f;
        assert(different);
      }
    }
    fingerprints.push_back(fingerprint);
  }
  assert(teapots == 120 && spheres == 160);
  for (int count : solids) assert(count == 20);
  assert(scene->instances.size() == 383 && mixtures == 60);
  assert(arrangement.lb.x < -40 && arrangement.ub.x > 90);
  assert(arrangement.lb.y < -85 && arrangement.ub.y > 35);
  const Bounds fill_bounds = fill_plane.bounds();
  assert(std::abs(fill_bounds.lb.x - arrangement.lb.x) < 1e-4f);
  assert(std::abs(fill_bounds.ub.x - arrangement.ub.x) < 1e-4f);
  assert(std::abs(fill_bounds.lb.y - arrangement.lb.y) < 1e-4f);
  assert(std::abs(fill_bounds.ub.y - arrangement.ub.y) < 1e-4f);
  assert(fill_bounds.lb.z > arrangement.ub.z);
  assert(fill_bounds.lb.z > key_plane.bounds().ub.z);
  assert(key_plane.bounds().ub.x < arrangement.lb.x);
  for (const auto &medium : scene->media)
    assert(!dynamic_cast<const HeterogeneousMedium *>(medium.get()));
  assert(scene->media[2]->ior(400) > scene->media[2]->ior(700));

  // Both checker regions must produce usable mixtures, including in assertion-enabled builds.
  assert(mixed_material && mixed_sphere);
  for (R2 uv : {R2(0.02f), R2(0.12f, 0.02f)}) {
    GeometryIntersection geom{};
    geom.uv = uv;
    const BxDF bxdf = mixed_material->bxdf(geom, mixed_sphere->media, 0);
    assert(std::holds_alternative<MixtureBxDF>(bxdf));
    const Vec3 direction(0, 0, 1);
    const auto sample = bxdf::sampleDir(
      bxdf, direction, 0.5f, R2(0.5f), TransportType::RADIANCE);
    assert(sample && std::isfinite(sample->pdf) && sample->pdf > 0);
    assert(sample->f.nonzero());
  }
}
