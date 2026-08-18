// *********************************************************************************************
/// @file testscenes.hpp
/// @version 0.1
/// @date 2026-08-17
/// @author Kyle Webster
/// @brief Test scene declarations
// *******************************
#pragma once

#include "core/scene.hpp"

#include <memory>

namespace eos {

/// @brief volume scattering test scene
std::unique_ptr<Scene> volumeTest();

/// @brief cornell box with spheres and planes
std::unique_ptr<Scene> cornellBox();

/// @brief traditional cornell box: two prisms, absorbing glass sphere, interior fog
std::unique_ptr<Scene> cornellFog();

/// @brief volumetric caustic: dielectric sphere focusing a tiny light into fog
std::unique_ptr<Scene> volumeCaustic();

} // namespace eos
