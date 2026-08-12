// *********************************************************************************************
/// @file numsamplers.hpp
/// @version 0.5
/// @date 2026-08-12
/// @author Kyle Webster
/// @brief Number sampler interface, implementations, and type alias on compiler flag
// **********************************************************************************
#pragma once

#include "base/numeric.hpp"
#include "base/rng.hpp"

#include <concepts>

namespace eos {

// *********************************************************************************************
/// @section Sampler interface

template <typename S> concept SamplerInterface = requires(S s, u64 seed, u32 idx) {
  { S(seed) } -> std::same_as<S>;
  { s.R1() } -> std::same_as<R1>;
  { s.R2() } -> std::same_as<R2>;
  { s.R4() } -> std::same_as<R4>;
  { s.setSampleIdx(idx) };
};

// *********************************************************************************************
/// @section pure random sampler

/// @brief pure random number sampler base class
class PureRandomSampler {
  PCG32 pcg;

public:
  PureRandomSampler(u64 seed) : pcg(seed) {};
  PureRandomSampler(u64 stream, u64 idx) : pcg(stream, idx) {};

  constexpr void setSampleIdx(u32 idx) {}

  inline R1 R1() { return pcg.flt(); }
  inline R2 R2() { return {pcg.flt(), pcg.flt()}; }
  inline R4 R4() { return {pcg.flt(), pcg.flt(), pcg.flt(), pcg.flt()}; }
};
static_assert(SamplerInterface<PureRandomSampler>, "PureRandomSampler is insufficient");

//**********************************************************************************************
/// @section low discrepancy samplers

/// @brief Halton Sampler
template <u32 n> class HaltonSampler {
  R1                   offset_R1;
  R1                   offset_R2;
  R1                   offset_R4;
  u32                  idx_R1;
  u32                  idx_R2;
  u32                  idx_R4;
  HaltonSequence<n, 2> seq2_R1;
  HaltonSequence<n, 2> seq2_R2;
  HaltonSequence<n, 2> seq2_R4;
  HaltonSequence<n, 3> seq3_R2;
  HaltonSequence<n, 3> seq3_R4;
  HaltonSequence<n, 5> seq5_R4;
  HaltonSequence<n, 7> seq7_R4;
  PCG32                pcg;

public:
  HaltonSampler(u64 seed) : pcg(seed) {
    idx_R1    = 0;
    idx_R2    = 0;
    idx_R4    = 0;
    offset_R1 = pcg.flt();
    offset_R2 = pcg.flt();
    offset_R4 = pcg.flt();
  }

  constexpr void setSampleIdx(u32 idx) { idx_R1 = idx_R2 = idx_R4 = idx; }

  inline eos::R1 R1() {
    eos::R1 x = offset_R1 + seq2_R1[idx_R1];
    if (x >= 1) x -= 1;
    if (++idx_R1 == n) {
      idx_R1    = 0;
      offset_R1 = pcg.flt();
    }
    return x;
  }

  inline eos::R2 R2() {
    eos::R2 x = offset_R2 + eos::R2(seq2_R2[idx_R2], seq3_R2[idx_R2]);
    if (x.x >= 1) x.x -= 1;
    if (x.y >= 1) x.y -= 1;
    if (++idx_R2 == n) {
      idx_R2    = 0;
      offset_R2 = pcg.flt();
    }
    return x;
  }

  inline eos::R4 R4() {
    eos::R4 x =
        offset_R4 + eos::R4(seq2_R4[idx_R4], seq3_R4[idx_R4], seq5_R4[idx_R4], seq7_R4[idx_R4]);
    if (x.x >= 1) x.x -= 1;
    if (x.y >= 1) x.y -= 1;
    if (x.z >= 1) x.z -= 1;
    if (x.w >= 1) x.w -= 1;
    if (++idx_R4 == n) {
      idx_R4    = 0;
      offset_R4 = pcg.flt();
    }
    return x;
  }
};
static_assert(SamplerInterface<HaltonSampler<1024>>, "HaltonR1Sampler is insufficient");

/// @subsection Sobol samplers

/// TODO: High-dimensional Sobol Sampler
// /// @brief Sobol-Owen sampler

/// @brief Padded Sobol-Owen sampler
class PaddedSobolSampler {
  u32 sampler_seed;
  u32 sample_idx;
  u32 dimension;

public:
  PaddedSobolSampler(u64 seed) : sampler_seed(static_cast<u32>(seed)) {}

  inline void setSampleIdx(u32 idx) {
    sample_idx = idx;
    dimension  = 0;
  }

  inline eos::R1 R1() {
    u32 seed = hash32(dimension++, sampler_seed);
    u32 idx  = nestedUniformScramble(sample_idx, seed);
    return draw(0, idx, hash32(seed));
  }

  inline eos::R2 R2() {
    u64 seed = hash(dimension, sampler_seed);
    u32 idx  = nestedUniformScramble(sample_idx, seed);
    dimension += 2;
    return {draw(0, idx, hash32(seed, 0)), draw(1, idx, hash32(seed, 1))};
  }

  inline eos::R4 R4() {
    u32 seed = hash32(dimension, sampler_seed);
    u32 idx  = nestedUniformScramble(sample_idx, seed);
    dimension += 4;
    return {draw(0, idx, hash32(seed, 0)), draw(1, idx, hash32(seed, 1)),
        draw(2, idx, hash32(seed, 2)), draw(3, idx, hash32(seed, 3))};
  }

private:
  inline eos::R1 draw(u32 dim, u32 idx, u32 seed) {
    return toUnitInterval(nestedUniformScramble(sobol(idx, dim), seed));
  }
};
static_assert(SamplerInterface<PaddedSobolSampler>, "PaddedSobolSampler is insufficient");

// *********************************************************************************************
/// @section alias generic sampler on compiler flag

#if defined(EOS_LOW_DISCREPANCY)
using NumSampler = PaddedSobolSampler;

#else // fallback to pure random
using NumSampler = PureRandomSampler;
#endif

} // namespace eos
