#include "data/testscenes.hpp"

#include <algorithm>
#include <cassert>
#include <cmath>
#include <stdexcept>

using namespace eos;

namespace {
using SceneFunction = std::unique_ptr<Scene> (*)(R1);

Ray centerRay(SceneFunction make_scene, R1 time) {
  const auto scene = make_scene(time);
  return scene->camera->sampleRay({R2(0.5f), R2(0.5f)}).ray;
}

void checkOrbit(SceneFunction make_scene, R1 scale) {
  const Ray start = centerRay(make_scene, 0);
  const Ray quarter = centerRay(make_scene, 0.25f);
  const Ray loop = centerRay(make_scene, 1);
  const Ray negative = centerRay(make_scene, -0.75f);
  const Pnt3 target = scale * Pnt3(0, 0, 2.1f);
  const Vec3 offset = start.o - target;
  const Pnt3 expected = target + Vec3(-offset.y, offset.x, offset.z);
  assert((quarter.o - expected).norm() < 0.0001f);
  assert((quarter.u - (target - quarter.o).normalized()).norm() < 0.00001f);
  assert((loop.o - start.o).norm() < 0.00001f);
  assert((loop.u - start.u).norm() < 0.00001f);
  assert((negative.o - quarter.o).norm() < 0.0001f);
}
} // namespace

int main() {
  const auto jade = objMaterialJadeTeapot(0);
  const auto reference = objMaterialSeries(0);
  constexpr R1 scale = 0.02f;

  for (const R2 uv : {R2(0, 0), R2(0.5f, 0.5f), R2(1, 1)}) {
    const CameraSampleCtx ctx = {uv, R2(0.5f)};
    const Ray a = jade->camera->sampleRay(ctx).ray;
    const Ray b = reference->camera->sampleRay(ctx).ray;
    assert((a.o - scale * b.o).norm() < 0.00001f);
    assert((a.u - b.u).norm() < 0.00001f);
  }

  const Bounds jade_pedestal = jade->instances[0].bounds();
  const Bounds reference_pedestal = reference->instances[0].bounds();
  assert((jade_pedestal.lb - scale * reference_pedestal.lb).norm() < 0.00001f);
  assert((jade_pedestal.ub - scale * reference_pedestal.ub).norm() < 0.00001f);

  checkOrbit(objMaterialJadeTeapot, scale);
  for (SceneFunction scene : {objMaterialCloudTeapot, objMaterialCrystalTeapot,
         objMaterialDragon, objMaterialXyzrgbDragon, objMaterialArmadillo})
    checkOrbit(scene, 1);

  const auto cloud = objMaterialCloudTeapot(0);
  const auto cloud_alias = objMaterialTest(0);
  assert(cloud->instances.back().media.interior.medium->scatters);
  assert(cloud_alias->instances.back().media.interior.medium->scatters);
  const auto crystal = objMaterialCrystalTeapot(0);
  assert(std::abs(crystal->instances.back().media.interior.ior(0) - 2.38f) < 0.00001f);
  assert(jade->instances.back().media.interior.medium->scatters);

  const MeshGeometry crystal_mesh(std::make_unique<TriMesh>("./assets/meshes/DTeapot.obj"));
  const Bounds mesh_bounds = crystal_mesh.bounds();
  const Bounds actual_mesh_bounds = crystal->geometry[0]->bounds();
  assert((actual_mesh_bounds.lb - mesh_bounds.lb).norm() < 0.00001f);
  assert((actual_mesh_bounds.ub - mesh_bounds.ub).norm() < 0.00001f);
  const Bounds crystal_bounds = crystal->instances.back().bounds();
  const R3 crystal_size = crystal_bounds.ub - crystal_bounds.lb;
  const R3 jade_size = (jade->instances.back().bounds().ub - jade->instances.back().bounds().lb) /
                       scale;
  const R3 cloud_size = cloud->instances.back().bounds().ub - cloud->instances.back().bounds().lb;
  const R1 crystal_width = std::max({crystal_size.x, crystal_size.y, crystal_size.z});
  const R1 jade_width = std::max({jade_size.x, jade_size.y, jade_size.z});
  const R1 cloud_width = std::max({cloud_size.x, cloud_size.y, cloud_size.z});
  assert(std::abs(crystal_width - jade_width) < 0.0001f);
  assert(std::abs(crystal_width - cloud_width) < 0.6f);
  assert(std::abs(crystal_bounds.lb.z - crystal->instances[0].bounds().ub.z - 0.005f) < 0.0001f);
  assert(crystal_size.x > crystal_size.y && crystal_size.x > crystal_size.z);

  for (int i = 0; i < 3; ++i) {
    const SceneFunction functions[] = {
      objMaterialDragon, objMaterialXyzrgbDragon, objMaterialArmadillo};
    const auto selected = objMaterialSeries(static_cast<R1>(i));
    const auto named = functions[i](0);
    const Bounds a = selected->instances.back().bounds();
    const Bounds b = named->instances.back().bounds();
    assert((a.lb - b.lb).norm() < 0.00001f);
    assert((a.ub - b.ub).norm() < 0.00001f);
  }
  bool rejected = false;
  try {
    objMaterialSeries(0.5f);
  } catch (const std::invalid_argument &) {
    rejected = true;
  }
  assert(rejected);
}
