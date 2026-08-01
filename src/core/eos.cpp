// *********************************************************************************************
/// @file eos.cpp
/// @version 0.6
/// @date 2026-07-31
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

  R1 film_w       = 0.036;
  R1 aspect_ratio = 3.f / 2.f;
  R1 focal_length = 0.05;
  R1 focus_dist   = 4;
  R1 f_stop       = 16;
  R2 film_dim     = {film_w, film_w / aspect_ratio};
  scene->camera   = std::make_unique<PerspectiveCamera>(
      Transform::I(), film_dim, focal_length, focus_dist, f_stop);
  // scene->media     = {};
  scene->geometry.push_back(std::make_unique<ShapeGeometry>(std::make_unique<Sphere>()));
  scene->materials.emplace_back(std::make_unique<Lambertian>(R3(0.45, 0.8, 0.2)));

  scene->primitives.emplace_back(scene->geometry[0].get(), MediumBoundary(nullptr, nullptr),
      Surface(scene->materials[0].get(), nullptr));
  scene->instances.emplace_back(&scene->primitives[0], translate({0, 0, -10}));
  scene->aggregates.emplace_back(std::make_unique<GroupAggregate>(
      std::initializer_list<ReqPtr<Instance>>{&scene->instances[0]}));
  scene->lights.emplace_back(std::make_unique<BackgroundLight>(Radiance(5)));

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
