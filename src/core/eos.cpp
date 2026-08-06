// *********************************************************************************************
/// @file eos.cpp
/// @version 0.11
/// @date 2026-08-06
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

/// @brief scene definition in function rather than file
std::unique_ptr<Scene> cornellBox() {
  std::unique_ptr<Scene> scene = std::make_unique<Scene>();

  Pnt3 from         = {-0.5, -0.499, 0.1};
  Pnt3 to           = {0, -0.025, 0.23};
  R1   film_w       = 0.036;
  R1   aspect_ratio = 16.f / 9.f;
  R1   focal_length = 0.020;
  R1   focus_dist   = (to - from).norm();
  R1   f_stop       = 2.8;
  R2   film_dim     = {film_w, film_w / aspect_ratio};

  // camera
  scene->camera = std::make_unique<PerspectiveCamera>(
      look(from, to), film_dim, focal_length, focus_dist, f_stop);

  scene->media.emplace_back(std::make_unique<VacuumMedium>());
  scene->media.emplace_back(
      std::make_unique<HomogenousMedium>(1.52, MediumProperties(R3(5, 0, 10), 0, 0, {})));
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
  scene->instances.emplace_back( // gray sphere
      &scene->primitives[0], translate(scale({0.1}), {-0.3, 0.0, 0.1}));
  scene->instances.emplace_back( // green sphere
      &scene->primitives[1], translate(scale({0.1}), {0.3, 0.2, 0.1}));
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
  scene->instances.emplace_back( // mirrored sphere
      &scene->primitives[5], translate(scale({0.1}), {0, 0.1, 0.1}));

  // aggregates
  scene->aggregates.emplace_back(std::make_unique<GroupAggregate>(scene->instances));

  // lights
  // scene->lights.emplace_back(std::make_unique<BackgroundLight>(Radiance(0.25)));
  scene->lights.emplace_back(std::make_unique<PointLight>(R3(0.2, -0.25, 0.5), Radiance(1)));

  return scene;
}

} // namespace

void Eos::run() {
  // load scene
  std::unique_ptr<Scene> scene;
  switch (config.scene.mode) {
  case SceneLoadMode::FUNCTION:
    scene = scene_loader.loadScene(cornellBox);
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
