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

/// @brief volumetric caustic: strongly dispersive dielectric teapot in homogeneous fog
std::unique_ptr<Scene> volumeCaustic(R1 time);

/// @brief cornell-style box with reflective/refractive/diffuse spheres and a point light
std::unique_ptr<Scene> sphereTrio(R1 time);

/// @brief grid of spheres over a ground plane sweeping material parameters, lit by an area
/// light
std::unique_ptr<Scene> materialTest(R1 time);

/// @brief teapot with a procedural jade interior under an overhead area light
std::unique_ptr<Scene> objMaterialTest(R1 time);

/// @brief objMaterialTest with a teapot-shaped NanoVDB cloud; time = turntable fraction
std::unique_ptr<Scene> objMaterialCloudTeapot(R1 time);

/// @brief gray material studies: time 0 = dragon, 1 = xyzrgb dragon, 2 = armadillo
std::unique_ptr<Scene> objMaterialSeries(R1 time);

/// @brief jade carver's bench: carved jade teapot, dusty sun shaft, lamp-lit glass cube caustic
std::unique_ptr<Scene> jadeTeapot(R1 time);

std::unique_ptr<Scene> darkmoon(R1 time);

/// @brief cornell box with a gold teapot under a cosine lobe area light; time = focus power
std::unique_ptr<Scene> goldTeapotBox(R1 time);

/// @brief Veach, Ajar interior scene recreated with project teapot meshes
std::unique_ptr<Scene> veachAjar(R1 time);

} // namespace eos
