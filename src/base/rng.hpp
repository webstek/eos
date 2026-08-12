// *********************************************************************************************
/// @file rng.hpp
/// @version 0.6
/// @date 2026-08-12
/// @author Kyle Webster
/// @brief Random number generation
// ********************************
#pragma once

#include "base/numeric.hpp"
#include "base/simd.hpp"
#include "base/sobolmatrices.hpp"
#include "base/utils.hpp"

#include <array>

namespace eos {

// *********************************************************************************************
/// @section utility functions

/// @brief Hashes x by mixing its bits
/// @details
/// Credit to David Stafford's "Twiddling the Bits" blog post
/// https://zimbry.blogspot.com/2011/09/better-bit-mixing-improving-on.html
constexpr u64 mixbits(u64 x) {
  x ^= (x >> 30);
  x *= 0xbf58476d1ce4e5b9uL;
  x ^= (x >> 27);
  x *= 0x94d049bb133111ebuL;
  x ^= (x >> 31);
  return x;
}

/// @brief hashes x by mixing its bits
/// @details
/// Austin Appleby's MurmurHash
constexpr u32 murmurMix(u32 x) {
  x ^= x >> 16;
  x *= 0x85ebca6b;
  x ^= x >> 13;
  x *= 0xc2b2ae35;
  x ^= x >> 16;
  return x;
}

/// @brief hash a sequence of arguments together
template <typename... Args> constexpr u64 hash(Args... args) {
  u64 h = 0;
  ((h = mixbits(h ^ static_cast<u64>(args))), ...);
  return h;
}

/// @brief hash a sequence of u32 together
template <typename... Args> constexpr u64 hash32(Args... args) {
  u32 h = 0;
  ((h = murmurMix(h ^ static_cast<u32>(args))), ...);
  return h;
}

/// @brief halton sequence for a given index and base
constexpr float halton(u32 idx, u32 base) {
  float inv_base = 1.f / static_cast<float>(base);
  float rad_inv  = 0.f;
  for (u32 i = idx; i > 0; i /= base) {   // for each digit
    rad_inv += (i % base) * inv_base;     // add fp contribution to radical inverse
    inv_base /= static_cast<float>(base); // remove power of base from inv_base
  }
  return rad_inv;
}

/// @brief Laine-Karras Permutation
/// @details
/// Laine & Karras (2011)
/// A nested uniform shuffling operation. If XOR'd with 0x71b1c2ac (permutation of 0), recovers
/// one of the original values x if applied to a sequence of X's.
constexpr u32 LKPermutation(u32 x, u32 seed) {
  x += seed;
  x ^= x * 0x6c50b47cu;
  x ^= x * 0xb82f1e52u;
  x ^= x * 0xc7afe638u;
  x ^= x * 0x8d22f6e6u;
  return x;
}

/// @brief nested uniform bit scramble
constexpr u32 nestedUniformScramble(u32 x, u32 seed) {
  x = reverseBits(x);
  x = LKPermutation(x, seed);
  x = reverseBits(x);
  return x;
}

/// @brief sobol sequence value
constexpr u32 sobol_SEQ(u32 idx, u32 dim) {
  u32 v = 0;
  for (u32 i = 0; i < SOBOL_BITS; i++) {
    u32 mask = (idx >> i) & 1u;
    v ^= mask * sobol_dirs[dim][i];
  }
  return v;
}

/// @brief sobol sequence value using AVX2 instructions
TARGET_AVX2 inline u32 sobol32_AVX2(u32 idx, u32 dim) {
  static const __m256i bit_pos =
      _mm256_set_epi32(1 << 7, 1 << 6, 1 << 5, 1 << 4, 1 << 3, 1 << 2, 1 << 1, 1);
  const u32 *dirs = sobol_dirs[dim];

  // chunk idx across four vector registers
  __m256i idx0 = _mm256_set1_epi32(idx);
  __m256i idx1 = _mm256_set1_epi32(idx >> 8);
  __m256i idx2 = _mm256_set1_epi32(idx >> 16);
  __m256i idx3 = _mm256_set1_epi32(idx >> 24);

  // per-lane masks for xor operations
  __m256i m0 = _mm256_cmpeq_epi32(_mm256_and_si256(idx0, bit_pos), bit_pos);
  __m256i m1 = _mm256_cmpeq_epi32(_mm256_and_si256(idx1, bit_pos), bit_pos);
  __m256i m2 = _mm256_cmpeq_epi32(_mm256_and_si256(idx2, bit_pos), bit_pos);
  __m256i m3 = _mm256_cmpeq_epi32(_mm256_and_si256(idx3, bit_pos), bit_pos);

  // load Sobol directions
  __m256i d0 = _mm256_loadu_si256((const __m256i *)(dirs + 0));
  __m256i d1 = _mm256_loadu_si256((const __m256i *)(dirs + 8));
  __m256i d2 = _mm256_loadu_si256((const __m256i *)(dirs + 16));
  __m256i d3 = _mm256_loadu_si256((const __m256i *)(dirs + 24));

  // xor directions masked by idx bits together
  __m256i lo = _mm256_xor_si256(_mm256_and_si256(m0, d0), _mm256_and_si256(m1, d1));
  __m256i hi = _mm256_xor_si256(_mm256_and_si256(m2, d2), _mm256_and_si256(m3, d3));
  return hxor_8u32(_mm256_xor_si256(lo, hi)); // xor vector register into a single u32
}

#if defined(__AVX2__)
force_inline u32 sobol(u32 idx, u32 dim) { return sobol32_AVX2(idx, dim); }
#else
force_inline u32 sobol(u32 idx, u32 dim) { return sobol_SEQ(idx, dim); }
#endif

// *********************************************************************************************
/// @section random sequences

/// @brief Permuted Congruential Generator
/// @details
/// Based on minimal PCG / (c) 2015 M.E. O'Neill / pcg-random.org
class PCG32 {
  u64 state; ///< rng state
  u64 inc;   ///< increment

public:
  PCG32(u64 seed) { init(seed); }                       ///< construct from seed
  PCG32(u64 _stream, u64 _idx) { init(_stream, _idx); } ///< construct from stream and index

  /// @brief random unsigned 32bit integer
  constexpr u32 uinteger() {
    u64 old_state   = state;
    state           = old_state * 0x5851f42d4c957f2duL + inc;
    u32 xor_shifted = static_cast<u32>(((old_state >> 18u) ^ old_state) >> 27u);
    u32 rot         = static_cast<u32>(old_state >> 59u);
    return (xor_shifted >> rot) | (xor_shifted << ((-rot) & 31));
  }
  /// @brief random 32bit float
  constexpr float flt() { return toUnitInterval(uinteger()); }

private:
  constexpr void init(u64 seed) { init(seed, mixbits(seed)); } ///< init from single u64

  /// @brief init to a particular stream and index in the stream
  constexpr void init(u64 stream, u64 idx) {
    state = 0ul;
    inc   = (stream << 1uL) | 1uL;
    uinteger();
    state += idx;
    uinteger();
  }
};

/// @brief Precomputed Halton sequence
template <u32 n, u32 base> class HaltonSequence {
  static constexpr std::array<R1, n> seq = []() {
    std::array<R1, n> temp;
    for (u32 i = 0; i < n; i++) temp[i] = halton(i, base);
    return temp;
  }();

public:
  constexpr R1 operator[](u64 i) const { return seq[i]; }
};

} // namespace eos
