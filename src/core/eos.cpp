// *********************************************************************************************
/// @file eos.cpp
/// @version 0.7
/// @date 2026-08-01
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
  Pnt3 to           = {0, 0, 0.15};
  R1   film_w       = 0.036;
  R1   aspect_ratio = 16.f / 9.f;
  R1   focal_length = 0.05;
  R1   focus_dist   = (to - from).norm() - 0.12;
  R1   f_stop       = 1;
  R2   film_dim     = {film_w, film_w / aspect_ratio};
  scene->camera     = std::make_unique<PerspectiveCamera>(
      look(from, to), film_dim, focal_length, focus_dist, f_stop);
  // scene->media     = {};
  scene->geometry.push_back(std::make_unique<ShapeGeometry>(std::make_unique<Sphere>()));
  scene->geometry.push_back(std::make_unique<ShapeGeometry>(std::make_unique<Plane>()));
  scene->materials.emplace_back(std::make_unique<Lambertian>(R3(0.45, 0.8, 0.2)));
  scene->materials.emplace_back(std::make_unique<Lambertian>(R3(0.5, 0.5, 0.5)));

  scene->primitives.emplace_back(scene->geometry[0].get(), MediumBoundary(nullptr, nullptr),
      Surface(scene->materials[0].get(), nullptr));
  scene->primitives.emplace_back(scene->geometry[1].get(), MediumBoundary(nullptr, nullptr),
      Surface(scene->materials[1].get(), nullptr));
  scene->instances.emplace_back(
      &scene->primitives[0], translate(scale({0.15, 0.15, 0.15}), {0, 0, 0.15}));
  scene->instances.emplace_back(
      &scene->primitives[1], translate(scale({0.25, 0.25, 1}), {0, 0, 0}));
  scene->aggregates.emplace_back(std::make_unique<GroupAggregate>(
      std::initializer_list<ReqPtr<Instance>>{&scene->instances[0], &scene->instances[1]}));
  scene->lights.emplace_back(std::make_unique<BackgroundLight>(Radiance(0.25)));
  scene->lights.emplace_back(std::make_unique<PointLight>(R3(0.2, -0.2, 1), Radiance(1)));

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
