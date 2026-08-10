// *********************************************************************************************
/// @file rng.hpp
/// @version 0.5
/// @date 2026-08-10
/// @author Kyle Webster
/// @brief Random number generation
// ********************************
#pragma once

#include "base/numeric.hpp"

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

/// @brief hash a sequence of arguments together
template <typename... Args> constexpr u64 hash(Args... args) {
  u64 h = 0;
  ((h = mixbits(h ^ static_cast<u64>(args))), ...);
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
  constexpr float flt() { return (uinteger() >> 8) * 0x1p-24f; }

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
