// *********************************************************************************************
/// @file simd.hpp
/// @version 0.1
/// @date 2026-08-11
/// @author Kyle Webster
/// @brief SIMD utilities
// ********************************

#include <cstdint>
#include <immintrin.h>

// *********************************************************************************************
/// @section SIMD target defines

#define TARGET_AVX2 __attribute__((target("avx2")))

namespace eos {

// *********************************************************************************************
/// @section simd helper functions

/// @brief horizontal xor across __m128i of 4 u32 values
/// @details
/// adapted from Peter Cordes' answer to
/// https://stackoverflow.com/questions/60108658/fastest-method-to-calculate-sum-of-all-packed-32-bit-integers-using-avx512-or-av
inline uint32_t hxor_i32_avx(__m128i x) {
  __m128i hi64  = _mm_unpackhi_epi64(x, x);
  __m128i sum64 = _mm_xor_si128(hi64, x);
  __m128i hi32  = _mm_shuffle_epi32(sum64, _MM_SHUFFLE(2, 3, 0, 1));
  __m128i sum32 = _mm_xor_si128(sum64, hi32);
  return _mm_cvtsi128_si32(sum32);
}

/// @brief horizontal xor across __m256i of 8 u32 values
/// @details
/// adapted from Peter Cordes' answer to
/// https://stackoverflow.com/questions/60108658/fastest-method-to-calculate-sum-of-all-packed-32-bit-integers-using-avx512-or-av
inline uint32_t hxor_8u32(__m256i v) {
  __m128i sum128 = _mm_xor_si128(_mm256_castsi256_si128(v), _mm256_extracti128_si256(v, 1));
  return hxor_i32_avx(sum128);
}

} // namespace eos
