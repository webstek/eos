// *********************************************************************************************
/// @file testscenes.hpp
/// @version 0.4
/// @date 2026-11-16
/// @author Kyle Webster
/// @brief Test scene declarations
// *******************************
#pragma once

#include "core/scene.hpp"

#include <memory>

namespace eos {

/// @brief volumetric caustic: dielectric sphere focusing a tiny light into fog
std::unique_ptr<Scene> volumeCaustic();

/// @brief cornell-style box with reflective/refractive/diffuse spheres and a point light
std::unique_ptr<Scene> sphereTrio();

/// @brief grid of spheres over a ground plane sweeping material parameters, lit by an area
/// light
std::unique_ptr<Scene> materialTest();

/// @brief solid dielectric teapot with a heterogeneous interior under an overhead area light
std::unique_ptr<Scene> teapotMaterialTest();

std::unique_ptr<Scene> bunnyTest();

/// @brief jade carver's bench: carved jade teapot, dusty sun shaft, lamp-lit glass cube caustic
std::unique_ptr<Scene> jadeTeapot();

} // namespace eos
