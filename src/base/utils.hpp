// *********************************************************************************************
/// @file utils.hpp
/// @version 0.7
/// @date 2026-08-12
/// @author Kyle Webster
/// @brief Utilities
// *****************
#pragma once

#include <cassert>
#include <cstdint>
#include <utility>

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
template <typename T> class ReqPtr {
  const T *ptr; ///< const reference to T

public:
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

} // namespace eos
