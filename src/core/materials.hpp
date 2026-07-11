// *********************************************************************************************
/// @file materials.hpp
/// @version 0.2
/// @date 2026 July 11
/// @author Kyle Webster
/// @brief Material interface and definitions
// ******************************************
#pragma once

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
