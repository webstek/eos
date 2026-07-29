// *********************************************************************************************
/// @file materials.hpp
/// @version 0.3
/// @date 2026-07-28
/// @author Kyle Webster
/// @brief Material interface and definitions
// ******************************************
#pragma once

#include "core/bxdfs.hpp"

namespace eos {

/// @brief Material interface
class Material {};

/// @brief diffuse material
class Lambertian : public Material {};

/// @brief specular only
class Specular : public Material {};

/// @brief microfacet material
class Microfacet : public Material {};

} // namespace eos
