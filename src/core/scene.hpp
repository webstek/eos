// *********************************************************************************************
/// @file scene.hpp
/// @version 0.2
/// @date 2026 July 10
/// @author Kyle Webster
/// @brief Scene definition
// ************************
#pragma once

#include "core/aggregate.hpp"
#include "core/cameras.hpp"
#include "core/integrators.hpp"

#include <vector>

namespace eos {

/// @brief scene loading mode
enum SceneLoadMode { FUNCTION, FILE };

/// @brief scene loading config
struct SceneConfig {
  SceneLoadMode mode; ///< scene loading mode
  std::string   path; ///< path to scene to load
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
  std::unique_ptr<Scene> loadScene(std::string path) const {}
};

/// @brief owns scene data and provides integrator initialization
struct Scene {
  Camera camera; ///< camera model

  std::vector<Aggregate> aggregates; ///< collections of instances
  std::vector<Instance>  instances;  ///< transformed primitive
  std::vector<Primitive> primitives; ///< Geometry + medium boundary + [surface]
  std::vector<Geometry>  geometry;   ///< shapes | meshes
  std::vector<Medium>    media;      ///< medium properties
  std::vector<Material>  materials;  ///< surface properties
  std::vector<Light>     lights;     ///< light sources
  /// TODO: consider separation of area/infinite lights from ideal lights

public:
  Integrator     createIntegrator() const;
  ReqPtr<Camera> getCamera() const { return &camera; }
};

} // namespace eos
