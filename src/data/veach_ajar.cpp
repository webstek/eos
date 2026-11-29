// *********************************************************************************************
/// @file veach_ajar.cpp
/// @brief Veach, Ajar scene recreated from the uploaded Mitsuba scene
// *********************************************************************************************

#include "data/testscenes.hpp"

#include "core/aggregates.hpp"
#include "core/cameras.hpp"
#include "core/lights.hpp"
#include "core/materials.hpp"
#include "core/media.hpp"
#include "core/textures.hpp"

#include <cmath>
#include <filesystem>
#include <memory>
#include <type_traits>

namespace eos {

namespace {

template <typename T = Attenuation>
std::unique_ptr<Tex2D<T>> constTex(const std::type_identity_t<T> &value) {
  return std::make_unique<ConstTex<T>>(value);
}

class FloorChecker final : public Tex2D<Attenuation> {
public:
  Attenuation eval(const R2 &uv) const override {
    const auto x = static_cast<i32>(std::floor(uv.x * 20));
    const auto y = static_cast<i32>(std::floor(uv.y * 80));
    return (x + y) % 2 == 0 ? R3(0.82f) : R3(0.12f);
  }
};

} // namespace

std::unique_ptr<Scene> veachAjar(R1 /*time*/) {
  auto scene = std::make_unique<Scene>();

  const Pnt3 from = {3.51362f, 1.57982f, -2.39587f};
  const Pnt3 to   = {-1.35f, 1.25f, -3.2f};
  const R1   film_w = 0.036f;
  const R1   fov    = 57.f * PI / 180.f;
  const R2   film_dim = {film_w, film_w * 3.f / 4.f};
  const R1   focal_length = 0.5f * film_w / tan(0.5f * fov);
  scene->camera = std::make_unique<PerspectiveCamera>(
    look(from, to, {0, 1, 0}), film_dim, focal_length, (to - from).norm());

  scene->media.emplace_back(std::make_unique<VacuumMedium>());
  scene->media.emplace_back(std::make_unique<NonScatteringMedium>(1.5f, 0, 0, 0));
  Medium &vacuum = *scene->media[0];
  Medium &glass  = *scene->media[1];

  scene->geometry.emplace_back(std::make_unique<MeshGeometry>(
    std::make_unique<TriMesh>("./assets/meshes/teapot_solid_res48.obj")));
  scene->geometry.emplace_back(std::make_unique<MeshGeometry>(
    std::make_unique<TriMesh>("./assets/meshes/veach_ajar_picture.obj")));
  scene->geometry.emplace_back(std::make_unique<MeshGeometry>(
    std::make_unique<TriMesh>("./assets/meshes/veach_ajar_picture_frame.obj")));
  scene->geometry.emplace_back(std::make_unique<MeshGeometry>(
    std::make_unique<TriMesh>("./assets/meshes/veach_ajar_floor.obj")));
  scene->geometry.emplace_back(std::make_unique<MeshGeometry>(
    std::make_unique<TriMesh>("./assets/meshes/veach_ajar_door_handle.obj")));
  scene->geometry.emplace_back(std::make_unique<MeshGeometry>(
    std::make_unique<TriMesh>("./assets/meshes/veach_ajar_hinge_1.obj")));
  scene->geometry.emplace_back(std::make_unique<MeshGeometry>(
    std::make_unique<TriMesh>("./assets/meshes/veach_ajar_hinge_2.obj")));
  scene->geometry.emplace_back(std::make_unique<MeshGeometry>(
    std::make_unique<TriMesh>("./assets/meshes/veach_ajar_hinge_3.obj")));
  scene->geometry.emplace_back(std::make_unique<MeshGeometry>(
    std::make_unique<TriMesh>("./assets/meshes/veach_ajar_door.obj")));
  scene->geometry.emplace_back(std::make_unique<MeshGeometry>(
    std::make_unique<TriMesh>("./assets/meshes/veach_ajar_door_frame.obj")));
  scene->geometry.emplace_back(std::make_unique<MeshGeometry>(
    std::make_unique<TriMesh>("./assets/meshes/veach_ajar_table_leg_1.obj")));
  scene->geometry.emplace_back(std::make_unique<MeshGeometry>(
    std::make_unique<TriMesh>("./assets/meshes/veach_ajar_table_leg_2.obj")));
  scene->geometry.emplace_back(std::make_unique<MeshGeometry>(
    std::make_unique<TriMesh>("./assets/meshes/veach_ajar_table_leg_3.obj")));
  scene->geometry.emplace_back(std::make_unique<MeshGeometry>(
    std::make_unique<TriMesh>("./assets/meshes/veach_ajar_table_leg_4.obj")));
  scene->geometry.emplace_back(std::make_unique<MeshGeometry>(
    std::make_unique<TriMesh>("./assets/meshes/veach_ajar_table.obj")));
  scene->geometry.emplace_back(std::make_unique<MeshGeometry>(
    std::make_unique<TriMesh>("./assets/meshes/veach_ajar_room.obj")));
  scene->geometry.emplace_back(std::make_unique<ShapeGeometry>(std::make_unique<Plane>()));

  scene->materials.emplace_back(std::make_unique<CoatedDiffuse>(constTex(R3(0.78f, 0.76f,
    0.71f)), constTex<R1>(55.f), constTex<R1>(1.5f))); // porcelain
  scene->materials.emplace_back(std::make_unique<DeltaDielectric>()); // glass
  scene->materials.emplace_back(std::make_unique<Lambertian>(
    std::make_unique<LUT2D<Attenuation, LUTMode::LERP_TILE, R3>>(
      "./assets/textures/veach_ajar_landscape.png")));
  scene->materials.emplace_back(std::make_unique<Lambertian>(
    constTex(R3(0.258824f, 0.207843f, 0.145098f)))); // picture frame
  scene->materials.emplace_back(std::make_unique<Conductor>(constTex<R2>(R2(0.1f)),
    std::make_unique<FloorChecker>(), constTex(R3(0.998f, 0.981f, 0.751f)))); // checker floor
  scene->materials.emplace_back(std::make_unique<Conductor>(constTex<R2>(R2(0.25f)),
    constTex(R3(1)), constTex(R3(0.998f, 0.981f, 0.751f)))); // brass hardware
  scene->materials.emplace_back(std::make_unique<Lambertian>(
    std::make_unique<LUT2D<Attenuation, LUTMode::LERP_TILE, R3>>(
      "./assets/textures/veach_ajar_door_wood.png")));
  scene->materials.emplace_back(std::make_unique<Lambertian>(
    constTex(R3(0.247059f, 0.168627f, 0.090196f)))); // door frame
  scene->materials.emplace_back(std::make_unique<CoatedDiffuse>(constTex(R3(0.8f)),
    constTex<R1>(45.f), constTex<R1>(1.5f))); // painted surfaces
  scene->materials.emplace_back(std::make_unique<Lambertian>(
    std::make_unique<LUT2D<Attenuation, LUTMode::LERP_TILE, R3>>(
      "./assets/textures/veach_ajar_table_wood.png")));
  scene->materials.emplace_back(std::make_unique<Lambertian>(constTex(R3(0)))); // light

  scene->lights.emplace_back(std::make_unique<AreaLight>(Radiance(R3(1000)), true));
  auto *light = static_cast<AreaLight *>(scene->lights.back().get());

  const auto addPrimitive = [&](u32 geometry, u32 material, AreaLight *emission = nullptr) {
    scene->primitives.emplace_back(scene->geometry[geometry].get(),
      Surface(scene->materials[material].get(), emission));
    return static_cast<u32>(scene->primitives.size() - 1);
  };

  const u32 ceramic_teapot = addPrimitive(0, 0);
  const u32 glass_teapot   = addPrimitive(0, 1);
  const u32 picture        = addPrimitive(1, 2);
  const u32 picture_frame  = addPrimitive(2, 3);
  const u32 floor          = addPrimitive(3, 4);
  const u32 handle         = addPrimitive(4, 5);
  const u32 hinge_1        = addPrimitive(5, 5);
  const u32 hinge_2        = addPrimitive(6, 5);
  const u32 hinge_3        = addPrimitive(7, 5);
  const u32 door           = addPrimitive(8, 6);
  const u32 door_frame     = addPrimitive(9, 7);
  const u32 leg_1          = addPrimitive(10, 8);
  const u32 leg_2          = addPrimitive(11, 8);
  const u32 leg_3          = addPrimitive(12, 8);
  const u32 leg_4          = addPrimitive(13, 8);
  const u32 table          = addPrimitive(14, 9);
  const u32 room           = addPrimitive(15, 8);
  const u32 light_panel    = addPrimitive(16, 10, light);

  const auto addInstance = [&](u32 primitive, const Transform &transform, Medium &interior) {
    scene->instances.emplace_back(scene->primitives[primitive], transform, interior, vacuum,
      Transform::I());
  };

  addInstance(floor, translate(scale({1.8f, 1, 1}), {2.3f, 0, 0}), vacuum);
  addInstance(room, translate(scale({1.8f, 1, 1}), {2.3f, 0, 0}), vacuum);
  addInstance(table, Transform::I(), vacuum);
  addInstance(leg_1, Transform::I(), vacuum);
  addInstance(leg_2, Transform::I(), vacuum);
  addInstance(leg_3, Transform::I(), vacuum);
  addInstance(leg_4, Transform::I(), vacuum);
  addInstance(door, Transform::I(), vacuum);
  addInstance(door_frame, Transform::I(), vacuum);
  addInstance(handle, Transform::I(), vacuum);
  addInstance(hinge_1, Transform::I(), vacuum);
  addInstance(hinge_2, Transform::I(), vacuum);
  addInstance(hinge_3, Transform::I(), vacuum);
  addInstance(picture_frame, Transform::I(), vacuum);
  addInstance(picture, translate(scale({1.8f, 1, 1}), {2.3f, 0, 0}), vacuum);

  const Transform teapot_z_up = rotate(scale({0.18f}), {1, 0, 0}, -PI_2);
  addInstance(ceramic_teapot, translate(teapot_z_up, {-1.95645f, 0.648205f, -1.77687f}),
    vacuum);
  addInstance(ceramic_teapot, translate(rotate(teapot_z_up, {0, 1, 0}, PI), {
    -1.95645f, 0.648205f, -2.67687f}), vacuum);
  addInstance(glass_teapot, translate(rotate(teapot_z_up, {0, 1, 0}, PI / 2), {
    -1.95645f, 0.648205f, -3.57687f}), glass);

  addInstance(light_panel,
    translate(rotate(scale({0.365f, 0.965f, 1}), {1, 0, 0}, PI_2),
      {-4.4391f, 1.50656f, -4.44377f}),
    vacuum);

  scene->aggregates.emplace_back(std::make_unique<GroupAggregate>(scene->instances));
  return scene;
}

} // namespace eos
