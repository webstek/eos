// *********************************************************************************************
/// @file utils.hpp
/// @version 0.11
/// @date 2026-11-17
/// @author Kyle Webster
/// @brief Utilities
// *****************
#pragma once

#include <algorithm>
#include <cassert>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <iterator>
#include <string>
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
  inline T *operator->() {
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
/// @section diagnostics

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

inline void reportStage(bool enabled, const char *message) {
  if (enabled) {
    std::puts(message);
    std::fflush(stdout);
  }
}

template <typename Stage>
void measure(bool enabled, std::chrono::steady_clock::duration &elapsed, Stage &&run_stage) {
  using Clock = std::chrono::steady_clock;
  const auto start = enabled ? Clock::now() : Clock::time_point{};
  std::forward<Stage>(run_stage)();
  if (enabled) { elapsed += Clock::now() - start; }
}

inline void printTimingRow(const char *stage, std::chrono::steady_clock::duration elapsed) {
  constexpr const char *units[]  = {"ns", "us", "ms", "s", "min", "h"};
  constexpr double      scales[] = {1000, 1000, 1000, 60, 60};
  double                value    = std::chrono::duration<double, std::nano>(elapsed).count();
  unsigned              unit     = 0;
  // Promote values that would round to 1000.00 in the current unit.
  for (; unit < std::size(scales) && value >= 999.995; ++unit) { value /= scales[unit]; }
  std::printf("%-20s  %.2f %s\n", stage, value, units[unit]);
}

/// @brief format seconds as HH:MM:SS
inline std::string formatDuration(double seconds) {
  if (seconds < 0) seconds = 0;
  const uint64_t total = static_cast<uint64_t>(seconds);
  char           buf[16];
  std::snprintf(buf, sizeof(buf), "%02llu:%02llu:%02llu",
    static_cast<unsigned long long>(total / 3600),
    static_cast<unsigned long long>((total % 3600) / 60),
    static_cast<unsigned long long>(total % 60));
  return buf;
}

/// @brief print a carriage-return progress line for the given fraction complete
inline void printRenderProgress(
  uint32_t wave, uint32_t spw, uint32_t max_spp, double eta_seconds) {
  const double       fraction  = static_cast<double>(std::min(wave + spw, max_spp)) / max_spp;
  const double       eta       = eta_seconds * (1.0 - fraction) / fraction;
  constexpr uint32_t bar_width = 32;
  const uint32_t     filled    = static_cast<uint32_t>(fraction * bar_width);
  std::string        bar(filled, '#');
  bar.append(bar_width - filled, '.');
  std::printf(
    "\r[%s] %3.0f%% | ETA %s", bar.c_str(), fraction * 100.0, formatDuration(eta).c_str());
  std::fflush(stdout);
}

} // namespace eos
