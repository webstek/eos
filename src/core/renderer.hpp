// *********************************************************************************************
/// @file renderer.hpp
/// @version 0.1
/// @date 2026 July 9
/// @author Kyle Webster
/// @brief Renderer definition
// ***************************
#pragma once

namespace eos {

class Renderer {
public:
  void render(ReqPtr<Scene> scene, Film &film);
};

} // namespace eos
