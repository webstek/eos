// *********************************************************************************************
/// @file integrators.cpp
/// @version 0.1
/// @date 2026-06-24
/// @author Kyle Webster
/// @brief Integrator implementations
// **********************************

#include "integrators.hpp"

namespace eos {

std::unique_ptr<Integrator> IntegratorConfig::instantiate(ReqPtr<Scene> scene) const {
  switch (type) {
  case DIRECT_ILLUM:
    return std::make_unique<DIIntegrator>(scene);
  case IMPORTANCE_SURF:
    throw;
  case IMPORTANCE_VOL:
    throw;
  }
}

Radiance DIIntegrator::Li(const Ray &ray) const { return Radiance(0); }

} // namespace eos
