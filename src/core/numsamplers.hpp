// *********************************************************************************************
/// @file numsamplers.hpp
/// @version 0.3
/// @date 2026-07-31
/// @author Kyle Webster
/// @brief Number sampler interface, implementations, and type alias on compiler flag
// **********************************************************************************
#pragma once

#include "base/numeric.hpp"
#include "base/rng.hpp"

#include <concepts>

namespace eos {

/// @section sampler interfaces
template <typename S> concept R1SamplerInterface = requires(S s) {
  { s.R1() } -> std::same_as<R1>;
};
template <typename S> concept R2SamplerInterface = requires(S s) {
  { s.R2() } -> std::same_as<R2>;
};
template <typename S> concept R4SamplerInterface = requires(S s) {
  { s.R4() } -> std::same_as<R4>;
};

// *********************************************************************************************
/// @section pure random samplers

/// @brief pure random number sampler base class
class PureRandom {
protected:
  PCG32 pcg;

public:
  PureRandom(u64 seed) : pcg(seed) {};
};

/// @brief 1d pure random sample
struct PureR1 : private PureRandom {
  using PureRandom::PureRandom;
  inline eos::R1 R1() { return pcg.flt(); }
};
static_assert(R1SamplerInterface<PureR1>, "PureR1 does not fulfill R1SamplerInterface");

/// @brief 2d pure random sample
struct PureR2 : private PureRandom {
  using PureRandom::PureRandom;
  inline eos::R2 R2() { return {pcg.flt(), pcg.flt()}; }
};
static_assert(R2SamplerInterface<PureR2>, "PureR2 does not fulfill R2SamplerInterface");

/// @brief 4d pure random sample
struct PureR4 : private PureRandom {
  using PureRandom::PureRandom;
  inline eos::R4 R4() { return {pcg.flt(), pcg.flt(), pcg.flt(), pcg.flt()}; }
};
static_assert(R2SamplerInterface<PureR2>, "PureR2 does not fulfill R2SamplerInterface");

// *********************************************************************************************
/// @section alias generic sampler on compiler flag

#if defined(EOS_LOW_DISCREPANCY)
/// TODO: Halton/Sobol sequences

#else // fallback to pure random
using R1Sampler = PureR1;
using R2Sampler = PureR2;
using R4Sampler = PureR4;
#endif

} // namespace eos
