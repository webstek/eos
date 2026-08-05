// *********************************************************************************************
/// @file utils.hpp
/// @version 0.6
/// @date 2026-08-04
/// @author Kyle Webster
/// @brief Utilities
// *****************
#pragma once

#include <cassert>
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

} // namespace eos
