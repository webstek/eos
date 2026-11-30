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

/// @brief Working scene scaffold for teapot and material experiments
std::unique_ptr<Scene> trc(R1 time);

/// @brief White studio with assorted teapots, Platonic solids, and material-study spheres
std::unique_ptr<Scene> studio(R1 time);

/// @brief Sunset with Rayleigh atmosphere and procedural cloud layers
std::unique_ptr<Scene> sunset(R1 time);

/// @brief Disney WDAS cloud under a directional sun and constant sky
std::unique_ptr<Scene> wdasCloud(R1 time);

/// @brief volumetric caustic: strongly dispersive dielectric teapot in homogeneous fog
std::unique_ptr<Scene> volumeCaustic(R1 time);

/// @brief cornell-style box with reflective/refractive/diffuse spheres and a point light
std::unique_ptr<Scene> sphereTrio(R1 time);

/// @brief grid of spheres over a ground plane sweeping material parameters, lit by an area
/// light
std::unique_ptr<Scene> materialTest(R1 time);

/// @brief Alias for objMaterialCloudTeapot
std::unique_ptr<Scene> objMaterialTest(R1 time);

/// @brief Four teapots under one area light; time 0..1 dollies from 1/3 to 7/8 frame width
std::unique_ptr<Scene> materialSeries(R1 time);

/// @brief Material studies; time is the camera's turntable fraction (one turn per unit)
std::unique_ptr<Scene> objMaterialCloudTeapot(R1 time);
std::unique_ptr<Scene> objMaterialJadeTeapot(R1 time);
/// @brief Faceted DTeapot.obj with a crystal interior; time is the camera's turntable fraction
std::unique_ptr<Scene> objMaterialCrystalTeapot(R1 time);
/// @brief Milled metal teapot; time is the camera's turntable fraction
std::unique_ptr<Scene> objMaterialMilledTeapot(R1 time);
std::unique_ptr<Scene> objMaterialDragon(R1 time);
std::unique_ptr<Scene> objMaterialXyzrgbDragon(R1 time);
std::unique_ptr<Scene> objMaterialArmadillo(R1 time);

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
