// *********************************************************************************************
/// @file eos.cpp
/// @version 0.4
/// @date 2026-07-26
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

  scene->camera = std::make_unique<PerspectiveCamera>(
      rotate({1, 0, 0}, -PI_2), 0.05, R2(0.036, 0.024), 1.8);
  // scene->media     = {};
  scene->geometry.push_back(std::make_unique<ShapeGeometry>(std::make_unique<Sphere>()));
  scene->materials.emplace_back(std::make_unique<Lambertian>());

  scene->primitives.emplace_back(scene->geometry[0].get(), MediumBoundary(nullptr, nullptr),
      Surface(scene->materials[0].get(), nullptr));
  scene->instances.emplace_back(&scene->primitives[0], Transform::I());
  scene->aggregates.emplace_back(std::make_unique<GroupAggregate>(
      std::initializer_list<ReqPtr<Instance>>{&scene->instances[0]}));
  scene->lights = {std::make_unique<PointLight>(Pnt3(0, -1, 3), Radiance(5))};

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
