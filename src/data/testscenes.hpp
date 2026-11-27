// *********************************************************************************************
/// @file testscenes.hpp
/// @version 0.5
/// @date 2026-11-18
/// @author Kyle Webster
/// @brief Test scene declarations
// *******************************
#pragma once

#include "core/scene.hpp"

#include <memory>

namespace eos {

/// @brief Disney WDAS cloud under a directional sun and constant sky
std::unique_ptr<Scene> wdasCloud(R1 time);

/// @brief volumetric caustic: dielectric sphere focusing a tiny light into fog
std::unique_ptr<Scene> volumeCaustic(R1 time);

/// @brief cornell-style box with reflective/refractive/diffuse spheres and a point light
std::unique_ptr<Scene> sphereTrio(R1 time);

/// @brief grid of spheres over a ground plane sweeping material parameters, lit by an area
/// light
std::unique_ptr<Scene> materialTest(R1 time);

/// @brief solid dielectric teapot with a heterogeneous interior under an overhead area light
std::unique_ptr<Scene> objMaterialTest(R1 time);

/// @brief jade carver's bench: carved jade teapot, dusty sun shaft, lamp-lit glass cube caustic
std::unique_ptr<Scene> jadeTeapot(R1 time);

std::unique_ptr<Scene> darkmoon(R1 time);

} // namespace eos
