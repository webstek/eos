// *********************************************************************************************
/// @file testscenes.hpp
/// @version 0.3
/// @date 2026-10-03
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

/// @brief volumeCaustic with a dielectric teapot mesh in place of the glass sphere
std::unique_ptr<Scene> teapotCaustic();

/// @brief cornell-style box with reflective/refractive/diffuse spheres and a point light
std::unique_ptr<Scene> sphereTrio();

/// @brief sphereTrio with a red diffuse teapot mesh in place of the large mirror sphere
std::unique_ptr<Scene> teapot();

/// @brief sphereTrio lit indirectly through a glass ceiling window by an area light above it
std::unique_ptr<Scene> indirectLighting();

/// @brief grid of spheres over a ground plane sweeping material parameters, lit by an area light
std::unique_ptr<Scene> materialTest();

} // namespace eos
