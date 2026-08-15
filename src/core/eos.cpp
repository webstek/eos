// *********************************************************************************************
/// @file eos.cpp
/// @version 0.15
/// @date 2026-08-15
/// @author Kyle Webster
/// @brief Eos class implementation
// ********************************

#include "core/eos.hpp"

namespace eos {

namespace {

/// @section scene function includes
#include "core/aggregates.hpp"
#include "core/cameras.hpp"
#include "core/lights.hpp"
#include "core/materials.hpp"
#include "core/media.hpp"

#include <filesystem>

// *********************************************************************************************
/// @brief volume scattering test scene
std::unique_ptr<Scene> volumeTest() {
  std::unique_ptr<Scene> scene = std::make_unique<Scene>();

  // camera
  Pnt3 from         = {-0.45, -0.45, 0.1};
  Pnt3 to           = {0, -0.025, 0.23};
  R1   film_w       = 0.036;
  R1   aspect_ratio = 16.f / 9.f;
  R1   focal_length = 0.020;
  R1   focus_dist   = (to - from).norm();
  R1   f_stop       = 2.8;
  R2   film_dim     = {film_w, film_w / aspect_ratio};
  scene->camera     = std::make_unique<PerspectiveCamera>(
    look(from, to), film_dim, focal_length, focus_dist, f_stop);

  // media
  scene->media.emplace_back(std::make_unique<VacuumMedium>());
  Medium &vacuum = *scene->media[0].get();
  scene->media.emplace_back(std::make_unique<NonScatteringMedium>(1.52, R3(5, 0, 10), 0));
  Medium &green = *scene->media[1].get();
  scene->media.emplace_back(
    std::make_unique<HomogenousMedium>(1, R3(0.784, 0.769, 0.753), 3, 0, IsotropicPF()));
  Medium &fog = *scene->media[2].get();
  scene->media.emplace_back(
    std::make_unique<NonScatteringMedium>(1, 10, 30 * R3(0.4, 0.6, 0.9)));
  Medium &vol_light = *scene->media[3].get();

  // geometry
  scene->geometry.push_back(std::make_unique<ShapeGeometry>(std::make_unique<Sphere>()));
  Geometry *sphere = scene->geometry[0].get();
  scene->geometry.push_back(std::make_unique<ShapeGeometry>(std::make_unique<Cube>()));
  Geometry *cube = scene->geometry[1].get();

  // primitives
  scene->primitives.emplace_back(cube, MediumBoundary(fog, vacuum));
  scene->primitives.emplace_back(sphere, MediumBoundary(green, fog));
  scene->primitives.emplace_back(sphere, MediumBoundary(vol_light, fog));

  // instances
  scene->instances.emplace_back( // fog
    &scene->primitives[0], translate(scale({0.4}), {0, 0, 0}));
  scene->instances.emplace_back( // green sphere
    &scene->primitives[1], translate(scale({0.1}), {0, 0.1, 0.1}));
  scene->instances.emplace_back( // vol_light
    &scene->primitives[2], translate(scale({0.1}), {0.3, 0.2, 0.1}));

  // aggregates
  scene->aggregates.emplace_back(std::make_unique<GroupAggregate>(scene->instances));

  // lights
  scene->lights.emplace_back(std::make_unique<BackgroundLight>(5, 0.4));
  scene->lights.emplace_back(std::make_unique<PointLight>(R3(0.2, -0.25, 0.5), Radiance(2)));

  return scene;
}

// *********************************************************************************************
std::unique_ptr<Scene> cornellBox() {
  std::unique_ptr<Scene> scene = std::make_unique<Scene>();

  Pnt3 from         = {-0.45, -0.45, 0.1};
  Pnt3 to           = {0, -0.025, 0.23};
  R1   film_w       = 0.036;
  R1   aspect_ratio = 16.f / 9.f;
  R1   focal_length = 0.020;
  R1   focus_dist   = (to - from).norm();
  R1   f_stop       = 8;
  R2   film_dim     = {film_w, film_w / aspect_ratio};

  // camera
  scene->camera = std::make_unique<PerspectiveCamera>(
    look(from, to), film_dim, focal_length, focus_dist, f_stop);

  // media
  scene->media.emplace_back(std::make_unique<VacuumMedium>());
  scene->media.emplace_back(std::make_unique<NonScatteringMedium>(1.52, R3(5, 0, 10), 0));
  Medium &vacuum = *scene->media[0].get();
  Medium &glass  = *scene->media[1].get();

  // geometry
  scene->geometry.push_back(std::make_unique<ShapeGeometry>(std::make_unique<Sphere>()));
  scene->geometry.push_back(std::make_unique<ShapeGeometry>(std::make_unique<Plane>()));

  // materials
  const R3 white = 1.0;
  // const R3 black = 0.0;
  scene->materials.emplace_back(std::make_unique<Lambertian>(R3(0.5, 0.5, 0.5)));  // gray
  scene->materials.emplace_back(std::make_unique<Lambertian>(R3(0.45, 0.8, 0.2))); // green
  scene->materials.emplace_back(std::make_unique<Lambertian>(R3(0.0, 0.1, 0.75))); // blue
  scene->materials.emplace_back(std::make_unique<Lambertian>(R3(0.9, 0.2, 0.2)));  // red
  scene->materials.emplace_back(std::make_unique<DeltaReflection>(white));         // mirror
  scene->materials.emplace_back(std::make_unique<DeltaDielectric>());              // dielectric

  // primitives
  scene->primitives.emplace_back(scene->geometry[0].get(), MediumBoundary(vacuum, vacuum),
    Surface(scene->materials[4].get(), nullptr)); // mirror sphere
  scene->primitives.emplace_back(scene->geometry[0].get(), MediumBoundary(vacuum, vacuum),
    Surface(scene->materials[1].get(), nullptr)); // green sphere
  scene->primitives.emplace_back(scene->geometry[1].get(), MediumBoundary(vacuum, vacuum),
    Surface(scene->materials[0].get(), nullptr)); // gray plane
  scene->primitives.emplace_back(scene->geometry[1].get(), MediumBoundary(vacuum, vacuum),
    Surface(scene->materials[2].get(), nullptr)); // blue plane
  scene->primitives.emplace_back(scene->geometry[1].get(), MediumBoundary(vacuum, vacuum),
    Surface(scene->materials[3].get(), nullptr)); // red plane
  scene->primitives.emplace_back(scene->geometry[0].get(), MediumBoundary(glass, vacuum),
    Surface(scene->materials[5].get(), nullptr)); // glass sphere

  // instances
  scene->instances.emplace_back( // mirror sphere
    &scene->primitives[0], translate(scale({0.1}), {-0.3, 0.0, 0.105}));
  scene->instances.emplace_back( // green sphere
    &scene->primitives[1], translate(scale({0.1}), {0.3, 0.2, 0.105}));
  scene->instances.emplace_back( // bottom plane
    &scene->primitives[2], translate(scale({0.5, 0.5, 1}), {0, 0, 0}));
  scene->instances.emplace_back( // left wall
    &scene->primitives[3],
    translate(rotate(scale({0.5, 0.5, 1}), {0, 1, 0}, PI_2), {-0.5, 0, 0.5}));
  scene->instances.emplace_back( // right wall
    &scene->primitives[4],
    translate(rotate(scale({0.5, 0.5, 1}), {0, 1, 0}, PI_2), {0.5, 0, 0.5}));
  scene->instances.emplace_back( // back wall
    &scene->primitives[2],
    translate(rotate(scale({0.5, 0.5, 1}), {1, 0, 0}, PI_2), {0, 0.5, 0.5}));
  scene->instances.emplace_back( // top plane
    &scene->primitives[2], translate(rotate(scale({0.5, 0.5, 1}), {1, 0, 0}, 0), {0, 0, 1}));
  scene->instances.emplace_back( // front plane
    &scene->primitives[2],
    translate(rotate(scale({0.5, 0.5, 1}), {1, 0, 0}, PI_2), {0, -0.5, 0.5}));
  scene->instances.emplace_back( // glass sphere
    &scene->primitives[5], translate(scale({0.1}), {0, 0.1, 0.1}));

  // aggregates
  scene->aggregates.emplace_back(std::make_unique<GroupAggregate>(scene->instances));

  // lights
  // scene->lights.emplace_back(std::make_unique<BackgroundLight>(Radiance(0.25)));
  scene->lights.emplace_back(std::make_unique<PointLight>(R3(0.2, -0.25, 0.5), Radiance(2)));

  return scene;
}

// *********************************************************************************************
/// @brief traditional cornell box: two prisms, absorbing glass sphere, interior fog
std::unique_ptr<Scene> cornellScene() {
  std::unique_ptr<Scene> scene = std::make_unique<Scene>();

  // straight-on view down +y with a longer focal length
  Pnt3 from         = {0, -1.8, 0.4};
  Pnt3 to           = {0, 0.45, 0.5};
  R1   film_w       = 0.036;
  R1   aspect_ratio = 16.f / 9;
  R1   focal_length = 0.036;
  R1   focus_dist   = (to - from).norm();
  R1   f_stop       = 0.8;
  R2   film_dim     = {film_w, film_w / aspect_ratio};

  // camera
  scene->camera = std::make_unique<PerspectiveCamera>(
    look(from, to), film_dim, focal_length, focus_dist, f_stop);

  // media
  scene->media.emplace_back(std::make_unique<VacuumMedium>());
  scene->media.emplace_back(
    std::make_unique<NonScatteringMedium>(1.52, R3(6, 4, 0.5), 0)); // bluish absorbing glass
  scene->media.emplace_back(
    std::make_unique<HomogenousMedium>(1, 0.2, 0.5, 0, IsotropicPF())); // interior fog
  Medium &vacuum = *scene->media[0].get();
  Medium &glass  = *scene->media[1].get();
  Medium &fog    = *scene->media[2].get();

  // geometry
  scene->geometry.push_back(std::make_unique<ShapeGeometry>(std::make_unique<Sphere>()));
  scene->geometry.push_back(std::make_unique<ShapeGeometry>(std::make_unique<Plane>()));
  scene->geometry.push_back(std::make_unique<ShapeGeometry>(std::make_unique<Cube>()));

  // materials
  const R3 white = 1.0;
  scene->materials.emplace_back(std::make_unique<Lambertian>(R3(0.73, 0.73, 0.73))); // white
  scene->materials.emplace_back(std::make_unique<Lambertian>(R3(0.65, 0.05, 0.05))); // red
  scene->materials.emplace_back(std::make_unique<Lambertian>(R3(0.12, 0.45, 0.15))); // green
  scene->materials.emplace_back(std::make_unique<DeltaReflection>(white));           // mirror
  scene->materials.emplace_back(std::make_unique<DeltaDielectric>());                // glass

  // primitives
  scene->primitives.emplace_back(scene->geometry[1].get(), MediumBoundary(vacuum, vacuum),
    Surface(scene->materials[0].get(), nullptr)); // white wall
  scene->primitives.emplace_back(scene->geometry[1].get(), MediumBoundary(vacuum, vacuum),
    Surface(scene->materials[1].get(), nullptr)); // red wall
  scene->primitives.emplace_back(scene->geometry[1].get(), MediumBoundary(vacuum, vacuum),
    Surface(scene->materials[2].get(), nullptr)); // green wall
  scene->primitives.emplace_back(scene->geometry[2].get(), MediumBoundary(vacuum, vacuum),
    Surface(scene->materials[0].get(), nullptr)); // diffuse prism
  scene->primitives.emplace_back(scene->geometry[2].get(), MediumBoundary(glass, vacuum),
    Surface(scene->materials[4].get(), nullptr)); // glass prism
  scene->primitives.emplace_back(scene->geometry[0].get(), MediumBoundary(vacuum, vacuum),
    Surface(scene->materials[3].get(), nullptr)); // mirror sphere
  scene->primitives.emplace_back(scene->geometry[2].get(), MediumBoundary(fog, vacuum)); // fog

  // box dimensions: half-width (x), half-length (y), height (z)
  const R1 wx = 0.7f;
  const R1 wy = 2.0f;
  const R1 wz = 1.20f;

  // y-offset of the prisms and sphere from the y-axis
  const R1 yoff = 0.9f;

  // instances
  scene->instances.emplace_back( // bottom plane
    &scene->primitives[0], translate(scale({wx, wy, 1}), {0, 0, 0}));
  scene->instances.emplace_back( // top plane
    &scene->primitives[0], translate(rotate(scale({wx, wy, 1}), {1, 0, 0}, 0), {0, 0, wz}));
  scene->instances.emplace_back( // back wall
    &scene->primitives[0],
    translate(rotate(scale({wx, wz / 2, 1}), {1, 0, 0}, PI_2), {0, wy, wz / 2}));
  scene->instances.emplace_back( // front wall (behind camera)
    &scene->primitives[0],
    translate(rotate(scale({wx, wz / 2, 1}), {1, 0, 0}, PI_2), {0, -wy, wz / 2}));
  scene->instances.emplace_back( // left wall (red)
    &scene->primitives[1],
    translate(rotate(scale({wz / 2, wy, 1}), {0, 1, 0}, PI_2), {-wx, 0, wz / 2}));
  scene->instances.emplace_back( // right wall (green)
    &scene->primitives[2],
    translate(rotate(scale({wz / 2, wy, 1}), {0, 1, 0}, PI_2), {wx, 0, wz / 2}));
  scene->instances.emplace_back( // diffuse prism (tall)
    &scene->primitives[3],
    translate(rotate(scale({0.16, 0.16, 0.4}), {0, 0, 1}, 0.4), {-0.26, 0.22f + yoff, 0.4}));
  scene->instances.emplace_back( // glass prism (short)
    &scene->primitives[4], translate(rotate(scale({0.11, 0.11, 0.11}), {0, 0, 1}, -PI / 6),
                             {-0.1, -0.45f + yoff, 0.112}));
  scene->instances.emplace_back( // mirror sphere
    &scene->primitives[5], translate(scale({0.24}), {0.26, -0.08f + yoff, 0.24}));
  // scene->instances.emplace_back( // interior fog
  //   &scene->primitives[6],
  //   translate(scale({wx + 0.05f, wy + 0.05f, wz / 2 + 0.05f}), {0, 0, wz / 2}));

  // aggregates
  scene->aggregates.emplace_back(std::make_unique<GroupAggregate>(scene->instances));

  // lights
  scene->lights.emplace_back(
    std::make_unique<PointLight>(R3(0, 0.3f + yoff, wz - 0.16f), Radiance(2)));

  return scene;
}

} // namespace

void Eos::run() {
  // load scene
  std::unique_ptr<Scene> scene;
  switch (config.scene.mode) {
  case SceneLoadMode::FUNCTION:
    scene = scene_loader.loadScene(cornellScene);
    break;
  case SceneLoadMode::FILE:
    scene = scene_loader.loadScene(config.scene.path);
    break;
  }

  // render!
  const auto     integrator = config.integrator.instantiate(scene.get());
  const Renderer renderer   = {&film, scene.get(), integrator.get()};
  renderer.render();

  // post-process and write
  const auto p = config.film.path;
  film.write(p);
  film.postProcess();
  film.write(p.parent_path() / (p.stem().string() + "-post.png"));
}

} // namespace eos
