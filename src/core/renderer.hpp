// *********************************************************************************************
/// @file renderer.hpp
/// @version 0.2
/// @date 2026 July 19
/// @author Kyle Webster
/// @brief Renderer definition
// ***************************
#pragma once

#include "base/parallelism.hpp"
#include "base/utiltypes.hpp"
#include "core/film.hpp"
#include "core/scene.hpp"

namespace eos {

/// @brief renderer interface
class Renderer {
public:
  virtual void render(ReqPtr<Scene> scene, Film &film) = 0;
};

/// @brief single threaded renderer
class SequentialRenderer : public Renderer {
public:
  void render(ReqPtr<Scene> scene, Film &film);
};

/// @brief multi threaded renderer
class MultithreadedRenderer : public Renderer {
public:
  void render(ReqPtr<Scene> scene, Film &film);
};

/// @brief message passing renderer
class MessagePassingRenderer : public Renderer {
public:
  void render(ReqPtr<Scene> scene, Film &film);
};

/// @brief creates a derived renderer from parallelism config
struct RendererLoader {
  std::unique_ptr<Renderer> load(const ParallelismConfig &pcfg) {
    switch (pcfg.mode) {
    case ParallelismMode::SEQUENTIAL:
      return std::make_unique<SequentialRenderer>();
    case ParallelismMode::MULTITHREADED:
      return std::make_unique<MultithreadedRenderer>();
    case ParallelismMode::MESSAGEPASSING:
      return std::make_unique<MessagePassingRenderer>();
    }
  }
};

} // namespace eos
