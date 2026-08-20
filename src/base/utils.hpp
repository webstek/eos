// *********************************************************************************************
/// @file utils.hpp
/// @version 0.9
/// @date 2026-08-16
/// @author Kyle Webster
/// @brief Utilities
// *****************
#pragma once

#include <cassert>
#include <cstdint>
#include <utility>
#ifdef EOS_DEBUG
#include <cstdio>
#endif

// *********************************************************************************************
/// @section compiler intrinsics

#define force_inline __attribute__((always_inline)) inline

namespace eos {

// *********************************************************************************************
/// @section utility types

/// @brief no data type for Option
struct NullType {};

/// @brief optional value struct
/// @warning Option MUST hold only trivial types
template <typename T> struct Option {
  union {
    NullType null; ///< value does not exist
    T        val;  ///< optional value
  };
  bool exists = false; ///< if val is set or not

public:
  Option() : null(), exists(false) {} ///< value does not exist

  /// @brief forwarding constructor
  template <typename... Args>
  Option(Args &&...args) : val(std::forward<Args>(args)...), exists(true) {}

  explicit operator bool() const { return exists; } ///< value exists or not

  /// @brief pointer to stored value
  inline const T *operator->() const {
    if (!exists) assert(false && "-> called on NullType");
    return &val;
  }
};

/// @brief pointer to const that can be nullptr
template <typename T> using OptPtr = const T *;

/// @brief pointer to const that can NOT be nullptr (i.e. a const reference)
template <typename T> struct ReqPtr {
  const T *ptr; ///< const reference to T

  ReqPtr(const T &ref) : ptr(&ref) {} ///< initialize from reference
  ReqPtr(const T *_ptr) : ptr(_ptr) {
    if (!ptr) assert(false && "ReqPtr initialized with nullptr");
  } ///< initialize from non-null ptr
  const T *const operator->() const { return ptr; } ///< ptr-style access
  const T       &operator*() const { return *ptr; } ///< dereference non-null ptr
};

// *********************************************************************************************
/// @section utility functions

/// @brief reverses the bits of a 32-bit uinteger
constexpr uint32_t reverseBits(uint32_t x) {
  x = ((x & 0xffff0000) >> 16) | ((x & 0x0000ffff) << 16);
  x = ((x & 0xff00ff00) >> 8) | ((x & 0x00ff00ff) << 8);
  x = ((x & 0xf0f0f0f0) >> 4) | ((x & 0x0f0f0f0f) << 4);
  x = ((x & 0xcccccccc) >> 2) | ((x & 0x33333333) << 2);
  x = ((x & 0xaaaaaaaa) >> 1) | ((x & 0x55555555) << 1);
  return x;
}

/// @brief converts u32 to [0,1) without rounding
constexpr float toUnitInterval(uint32_t x) { return (x >> 8) * 0x1p-24f; }

// *********************************************************************************************
/// @section debug diagnostics

/// @brief firefly diagnostic constants
inline constexpr float       FIREFLY_THRESH = 1e32;
inline constexpr const char *FF_FMT =
  "[firefly] %-16s segs=%u |c|=%.4g |T|=%.4g r_s=%.4g r_l=%.4g\n";

#ifdef EOS_DEBUG
/// @brief logs fmt and asserts when quantity's magnitude exceeds thresh
template <typename Q, typename Thresh, typename... Args>
force_inline void debugMagnitudeCheck(
  const Q &q, Thresh thresh, const char *fmt, Args... args) {
  if (q.supNorm() > thresh) {
    fprintf(stderr, fmt, args...);
    assert(false && "debug magnitude exceeded threshold");
  }
}
#else
template <typename Q, typename Thresh, typename... Args>
force_inline void debugMagnitudeCheck(const Q &, Thresh, const char *, Args...) {}
#endif

} // namespace eos
