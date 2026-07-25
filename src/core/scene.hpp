// *********************************************************************************************
/// @file scene.hpp
/// @version 0.3
/// @date 2026-07-25
/// @author Kyle Webster
/// @brief Scene definition
// ************************
#pragma once

#include "core/aggregates.hpp"
#include "core/cameras.hpp"

#include <vector>

namespace eos {

/// @brief scene loading mode
enum SceneLoadMode { FUNCTION, FILE };

/// @brief scene loading config
struct SceneConfig {
  SceneLoadMode mode; ///< scene loading mode
  std::string   path; ///< path to scene to load
};

/// @brief owns scene data and provides integrator initialization
struct Scene {
  std::unique_ptr<Camera> camera; ///< camera model

  std::vector<std::unique_ptr<Aggregate>> aggregates; ///< collections of instances
  std::vector<Instance>                   instances;  ///< transformed primitive
  std::vector<Primitive>                  primitives; ///< geometry+medium boundary+[surface]
  std::vector<std::unique_ptr<Geometry>>  geometry;   ///< shapes | meshes
  std::vector<std::unique_ptr<Medium>>    media;      ///< medium properties
  std::vector<std::unique_ptr<Material>>  materials;  ///< surface properties
  std::vector<std::unique_ptr<Light>>     lights;     ///< light sources
  /// TODO: consider separation of area/infinite lights from ideal lights

public:
  ReqPtr<Camera> getCamera() const { return camera.get(); }
};

/// @brief loads a scene from a source
class SceneLoader {
public:
  /// @brief loads a scene from function
  /// @tparam SceneFunc function signature: std::unique_ptr<Scene> Func() {}
  /// @param scene scene function to call
  /// @return pointer to scene class
  template <typename SceneFunc> std::unique_ptr<Scene> loadScene(SceneFunc scene) const {
    return scene();
  }
  std::unique_ptr<Scene> loadScene(std::string path) const { return std::make_unique<Scene>(); }
};

} // namespace eos
