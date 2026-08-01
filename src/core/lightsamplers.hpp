// *********************************************************************************************
/// @file lightsamplers.hpp
/// @version 0.2
/// @date 2026-07-31
/// @author Kyle Webster
/// @brief Light sampler definitions
// *********************************
#pragma once

#include "base/numeric.hpp"
#include "base/utils.hpp"
#include "core/lights.hpp"

#include <cassert>
#include <concepts>
#include <memory>
#include <vector>

namespace eos {

// *********************************************************************************************
/// @section light sampling structs

struct LightSample {
  R1            pmf;
  ReqPtr<Light> light;
};

// *********************************************************************************************
/// @section light sampler concept (interface definition)

template <typename T> concept LightSamplerInterface =
    requires(const T &l_sampler, const LightSampleCtx &ctx, ReqPtr<Light> light, R1 U) {
      { l_sampler.lights };
      { l_sampler.sampleLight(ctx, U) } -> std::same_as<Option<LightSample>>;
      { l_sampler.pmfLight(ctx, light) } -> std::same_as<R1>;
    };

// *********************************************************************************************
/// @section light sampler definitions

class UniformLightSampler {
public:
  std::vector<ReqPtr<Light>> lights;

  UniformLightSampler(const std::vector<std::unique_ptr<Light>> &init_lights) {
    if (init_lights.size() == 0) assert(false && "No lights provided to light sampler");
    for (auto &light : init_lights) { lights.push_back(light.get()); }
  }

  inline Option<LightSample> sampleLight(const LightSampleCtx &ctx, R1 U) const {
    u32 idx = static_cast<u32>(lights.size() * U);
    R1  pmf = 1.f / lights.size();
    return {pmf, lights[idx]};
  }
  inline R1 pmfLight(const LightSampleCtx &ctx, ReqPtr<Light> light) const {
    return 1.f / lights.size();
  }
};
static_assert(LightSamplerInterface<UniformLightSampler>,
    "UniformLightSampler does not fulfill LightSamplerInterface");

// *********************************************************************************************
/// @section alias generic sampler on compilation flag

#if defined(EOS_LIGHT_BVH)
/// TODO: light bvh
#else
using LightSampler = UniformLightSampler;
#endif

} // namespace eos
