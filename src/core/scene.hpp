// *********************************************************************************************
/// @file scene.hpp
/// @version 0.1
/// @date 2026 July 6
/// @author Kyle Webster
/// @brief Scene definition
// ************************
#pragma once

#include "core/aggregates.hpp"
#include "core/integrators.hpp"

#include <vector>

namespace eos {

/// @brief Scene: owns scene data and provides integrator initialization
class Scene {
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
  Integrator    createIntegrator() const;
  const Camera &getCamera() const { return camera; }
};

} // namespace eos
