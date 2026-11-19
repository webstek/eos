// *********************************************************************************************
/// @file scene.hpp
/// @version 0.5
/// @date 2026-11-18
/// @author Kyle Webster
/// @brief Scene definition
// ************************
#pragma once

#include "base/numeric.hpp"
#include "core/aggregates.hpp"
#include "core/cameras.hpp"
#include "core/geometry.hpp"
#include "core/instance.hpp"
#include "core/lights.hpp"
#include "core/materials.hpp"
#include "core/media.hpp"
#include "core/primitive.hpp"

#include <vector>

namespace eos {

/// @brief scene loading mode
enum SceneLoadMode { FUNCTION, FILE };

/// @brief scene loading config
struct SceneConfig {
  SceneLoadMode mode;     ///< scene loading mode
  std::string   path;     ///< path to scene to load
  R1            time = 0; ///< animation time for scene functions
};

/// @brief owns scene data
struct Scene {
  std::unique_ptr<Camera>                 camera;     ///< camera model
  std::vector<std::unique_ptr<Aggregate>> aggregates; ///< collections of instances
  std::vector<Instance>                  instances; ///< transformed primitive + medium boundary
  std::vector<Primitive>                 primitives; ///< geometry + [surface]
  std::vector<std::unique_ptr<Geometry>> geometry;   ///< shapes | meshes
  std::vector<std::unique_ptr<Medium>>   media;      ///< medium properties
  std::vector<std::unique_ptr<Material>> materials;  ///< surface properties
  std::vector<std::unique_ptr<Light>>    lights;     ///< light sources

  bool rebuild_on_reload = true; ///< whether scene reloading requires BVH rebuilding

  ReqPtr<Camera> getCamera() const { return camera.get(); }
};

/// @brief loads a scene from a source
class SceneLoader {
public:
  /// @brief loads a scene from function
  /// @tparam SceneFunc function signature: std::unique_ptr<Scene> Func(R1 time)
  /// @param scene scene function to call
  /// @param time animation time passed to the scene function
  /// @return pointer to scene class
  template <typename SceneFunc>
  std::unique_ptr<Scene> loadScene(SceneFunc scene, R1 time) const {
    return scene(time);
  }
  std::unique_ptr<Scene> loadScene(std::string path, R1 time) const {
    return std::make_unique<Scene>();
  }
};

} // namespace eos
