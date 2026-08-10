// *********************************************************************************************
/// @file numsamplers.hpp
/// @version 0.4
/// @date 2026-08-10
/// @author Kyle Webster
/// @brief Number sampler interface, implementations, and type alias on compiler flag
// **********************************************************************************
#pragma once

#include "base/numeric.hpp"
#include "base/rng.hpp"

#include <concepts>

namespace eos {

/// @section sampler interfaces
template <typename S> concept R1SamplerInterface = requires(S s, u64 seed) {
  { S(seed) } -> std::same_as<S>;
  { s.R1() } -> std::same_as<R1>;
};
template <typename S> concept R2SamplerInterface = requires(S s, u64 seed) {
  { S(seed) } -> std::same_as<S>;
  { s.R2() } -> std::same_as<R2>;
};
template <typename S> concept R3SamplerInterface = requires(S s, u64 seed) {
  { S(seed) } -> std::same_as<S>;
  { s.R3() } -> std::same_as<R3>;
};
template <typename S> concept R4SamplerInterface = requires(S s, u64 seed) {
  { S(seed) } -> std::same_as<S>;
  { s.R4() } -> std::same_as<R4>;
};

// *********************************************************************************************
/// @section pure random samplers

/// @brief pure random number sampler base class
class PureRandomSampler {
protected:
  PCG32 pcg;

public:
  PureRandomSampler(u64 seed) : pcg(seed) {};
  PureRandomSampler(u64 stream, u64 idx) : pcg(stream, idx) {};
};

/// @brief 1d pure random sample
struct PureRandomR1 : private PureRandomSampler {
  using PureRandomSampler::PureRandomSampler;
  inline eos::R1 R1() { return pcg.flt(); }
};
static_assert(
    R1SamplerInterface<PureRandomR1>, "PureRandomR1 does not fulfill R1SamplerInterface");

/// @brief 2d pure random sample
struct PureRandomR2 : private PureRandomSampler {
  using PureRandomSampler::PureRandomSampler;
  inline eos::R2 R2() { return {pcg.flt(), pcg.flt()}; }
};
static_assert(
    R2SamplerInterface<PureRandomR2>, "PureRandomR2 does not fulfill R2SamplerInterface");

/// @brief 3d pure random sample
struct PureRandomR3 : private PureRandomSampler {
  using PureRandomSampler::PureRandomSampler;
  inline eos::R3 R3() { return {pcg.flt(), pcg.flt(), pcg.flt()}; }
};
static_assert(
    R3SamplerInterface<PureRandomR3>, "PureRandomR3 does not fulfill R3SamplerInterface");

/// @brief 4d pure random sample
struct PureRandomR4 : private PureRandomSampler {
  using PureRandomSampler::PureRandomSampler;
  inline eos::R4 R4() { return {pcg.flt(), pcg.flt(), pcg.flt(), pcg.flt()}; }
};
static_assert(
    R4SamplerInterface<PureRandomR4>, "PureRandomR4 does not fulfill R4SamplerInterface");

//**********************************************************************************************
/// @section low discrepancy samplers

/// TODO: replace wrapping with Owen digit scrambling to allow for recursive reuse without
/// correlation

/// @brief 1d halton sampler
template <u32 n> struct HaltonR1Sampler {
  R1                   offset;
  u32                  idx;
  HaltonSequence<n, 2> seq;
  PCG32                pcg;

  HaltonR1Sampler(u64 seed) : pcg(seed) {
    offset = pcg.flt();
    idx    = 0;
  }
  inline eos::R1 R1() {
    eos::R1 x = offset + seq[idx];
    if (x >= 1) x -= 1;
    if (++idx == n) {
      idx    = 0;
      offset = pcg.flt();
    }
    return x;
  }
};
static_assert(R1SamplerInterface<HaltonR1Sampler<1024>>,
    "HaltonR1Sampler does not fulfill R1SamplerInterface");

/// @brief 2d halton sampler
template <u32 n> struct HaltonR2Sampler {
  R2                   offset;
  N2                   idx;
  HaltonSequence<n, 2> seq_x;
  HaltonSequence<n, 3> seq_y;
  PCG32                pcg;

  HaltonR2Sampler(u64 seed) : pcg(seed) {
    offset = {pcg.flt(), pcg.flt()};
    idx    = 0;
  }
  inline eos::R2 R2() {
    eos::R2 x = offset + eos::R2(seq_x[idx.x], seq_y[idx.y]);
    if (x.x >= 1) x.x -= 1;
    if (x.y >= 1) x.y -= 1;
    if (++idx.x == n) {
      idx.x    = 0;
      offset.x = pcg.flt();
    }
    if (++idx.y == n) {
      idx.y    = 0;
      offset.y = pcg.flt();
    }
    return x;
  }
};
static_assert(R2SamplerInterface<HaltonR2Sampler<1024>>,
    "HaltonR2Sampler does not fulfill R2SamplerInterface");

/// @brief 3d halton sampler
template <u32 n> struct HaltonR3Sampler {
  R3                   offset;
  N3                   idx;
  HaltonSequence<n, 2> seq_x;
  HaltonSequence<n, 3> seq_y;
  HaltonSequence<n, 5> seq_z;
  PCG32                pcg;

  HaltonR3Sampler(u64 seed) : pcg(seed) {
    offset = {pcg.flt(), pcg.flt(), pcg.flt()};
    idx    = 0;
  }
  inline eos::R3 R3() {
    eos::R3 x = offset + eos::R3(seq_x[idx.x], seq_y[idx.y], seq_z[idx.z]);
    if (x.x >= 1) x.x -= 1;
    if (x.y >= 1) x.y -= 1;
    if (x.z >= 1) x.z -= 1;
    if (++idx.x == n) {
      idx.x    = 0;
      offset.x = pcg.flt();
    }
    if (++idx.y == n) {
      idx.y    = 0;
      offset.y = pcg.flt();
    }
    if (++idx.z == n) {
      idx.z    = 0;
      offset.z = pcg.flt();
    }
    return x;
  }
};
static_assert(R3SamplerInterface<HaltonR3Sampler<1024>>,
    "HaltonR3Sampler does not fulfill R3SamplerInterface");

/// @brief 4d halton sampler
template <u32 n> struct HaltonR4Sampler {
  R4                   offset;
  N4                   idx;
  HaltonSequence<n, 2> seq_x;
  HaltonSequence<n, 3> seq_y;
  HaltonSequence<n, 5> seq_z;
  HaltonSequence<n, 7> seq_w;
  PCG32                pcg;

  HaltonR4Sampler(u64 seed) : pcg(seed) {
    offset = {pcg.flt(), pcg.flt(), pcg.flt(), pcg.flt()};
    idx    = 0;
  }
  inline eos::R4 R4() {
    eos::R4 x = offset + eos::R4(seq_x[idx.x], seq_y[idx.y], seq_z[idx.z], seq_w[idx.w]);
    if (x.x >= 1) x.x -= 1;
    if (x.y >= 1) x.y -= 1;
    if (x.z >= 1) x.z -= 1;
    if (x.w >= 1) x.w -= 1;
    if (++idx.x == n) {
      idx.x    = 0;
      offset.x = pcg.flt();
    }
    if (++idx.y == n) {
      idx.y    = 0;
      offset.y = pcg.flt();
    }
    if (++idx.z == n) {
      idx.z    = 0;
      offset.z = pcg.flt();
    }
    if (++idx.w == n) {
      idx.w    = 0;
      offset.w = pcg.flt();
    }
    return x;
  }
};
static_assert(R4SamplerInterface<HaltonR4Sampler<1024>>,
    "HaltonR4Sampler does not fulfill R4SamplerInterface");

// *********************************************************************************************
/// @section alias generic sampler on compiler flag

#if defined(EOS_LOW_DISCREPANCY)
using R1Sampler = HaltonR1Sampler<1024>;
using R2Sampler = HaltonR2Sampler<1024>;
using R3Sampler = HaltonR3Sampler<1024>;
using R4Sampler = HaltonR4Sampler<1024>;

#else // fallback to pure random
using R1Sampler = PureRandomR1;
using R2Sampler = PureRandomR2;
using R3Sampler = PureRandomR3;
using R4Sampler = PureRandomR4;
#endif

} // namespace eos
