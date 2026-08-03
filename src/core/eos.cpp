// *********************************************************************************************
/// @file eos.cpp
/// @version 0.8
/// @date 2026-08-03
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

#include <filesystem>

/// @brief scene definition in function rather than file
std::unique_ptr<Scene> sceneFunction() {
  std::unique_ptr<Scene> scene = std::make_unique<Scene>();

  Pnt3 from         = {0, -1.7, 0.5};
  Pnt3 to           = {0, 0, 0.2};
  R1   film_w       = 0.036;
  R1   aspect_ratio = 16.f / 9.f;
  R1   focal_length = 0.05;
  R1   focus_dist   = (to - from).norm() - 0.12;
  R1   f_stop       = 8;
  R2   film_dim     = {film_w, film_w / aspect_ratio};

  // camera
  scene->camera = std::make_unique<PerspectiveCamera>(
      look(from, to), film_dim, focal_length, focus_dist, f_stop);

  // scene->media = {};

  // geometry
  scene->geometry.push_back(std::make_unique<ShapeGeometry>(std::make_unique<Sphere>()));
  scene->geometry.push_back(std::make_unique<ShapeGeometry>(std::make_unique<Plane>()));

  // materials
  scene->materials.emplace_back(std::make_unique<Lambertian>(R3(0.5, 0.5, 0.5)));  // gray
  scene->materials.emplace_back(std::make_unique<Lambertian>(R3(0.45, 0.8, 0.2))); // green
  scene->materials.emplace_back(std::make_unique<Lambertian>(R3(0.0, 0.1, 0.75))); // blue
  scene->materials.emplace_back(std::make_unique<Lambertian>(R3(0.9, 0.2, 0.2)));  // red
  scene->materials.emplace_back(std::make_unique<Lambertian>(R3(1.0, 1.0, 1.0)));  // white

  // primitives
  scene->primitives.emplace_back(scene->geometry[0].get(), MediumBoundary(nullptr, nullptr),
      Surface(scene->materials[4].get(), nullptr)); // whiteish sphere
  scene->primitives.emplace_back(scene->geometry[0].get(), MediumBoundary(nullptr, nullptr),
      Surface(scene->materials[1].get(), nullptr)); // green sphere
  scene->primitives.emplace_back(scene->geometry[1].get(), MediumBoundary(nullptr, nullptr),
      Surface(scene->materials[0].get(), nullptr)); // gray plane
  scene->primitives.emplace_back(scene->geometry[1].get(), MediumBoundary(nullptr, nullptr),
      Surface(scene->materials[2].get(), nullptr)); // blue plane
  scene->primitives.emplace_back(scene->geometry[1].get(), MediumBoundary(nullptr, nullptr),
      Surface(scene->materials[3].get(), nullptr)); // red plane

  // instances
  scene->instances.emplace_back( // gray sphere
      &scene->primitives[0], translate(scale({0.1, 0.1, 0.1}), {-0.15, 0, 0.1}));
  scene->instances.emplace_back( // green sphere
      &scene->primitives[1], translate(scale({0.1, 0.1, 0.1}), {0.15, 0, 0.1}));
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

  // aggregates
  scene->aggregates.emplace_back(std::make_unique<GroupAggregate>(
      std::initializer_list<ReqPtr<Instance>>{&scene->instances[0], &scene->instances[1],
          &scene->instances[2], &scene->instances[3], &scene->instances[4],
          &scene->instances[5], &scene->instances[6]}));

  // lights
  scene->lights.emplace_back(std::make_unique<BackgroundLight>(Radiance(0.25)));
  scene->lights.emplace_back(std::make_unique<PointLight>(R3(0, -0.5, 0.7), Radiance(0.75)));

  return scene;
}

} // namespace

void Eos::run() {
  // load scene
  std::unique_ptr<Scene> scene;
  switch (config.scene.mode) {
  case SceneLoadMode::FUNCTION:
    scene = scene_loader.loadScene(sceneFunction);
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
