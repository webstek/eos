// *********************************************************************************************
/// @file eos.cpp
/// @version 0.2
/// @date 2026 July 19
/// @author Kyle Webster
/// @brief Eos class implementation
// ********************************

#include "core/eos.hpp"

namespace eos {

namespace {

/// @section scene function includes
#include "core/aggregate.hpp"
#include "core/cameras.hpp"
#include "core/lights.hpp"

/// @brief scene definition in function rather than file
/// TODO: use scene function as to-do list for implementation
std::unique_ptr<Scene> sceneFunction() {
  std::unique_ptr<Scene> scene = std::make_unique<Scene>();

  scene->camera    = Camera();
  scene->media     = {};
  scene->geometry  = {ShapeGeometry(std::make_unique<Sphere>())};
  scene->materials = {Lambertian()};

  scene->primitives = {Primitive(scene->geometry.data(), MediumBoundary(nullptr, nullptr),
      Surface(scene->materials.data(), nullptr))};
  scene->instances  = {Instance(scene->primitives.data(), Transform::I())};

  scene->lights = {PointLight()};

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
  auto renderer = renderer_loader.load(config.parallel);
  renderer->render(scene.get(), film);

  // post-process and write
  film.write(config.image.path);
}

} // namespace eos
