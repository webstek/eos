// *********************************************************************************************
/// @file utils.hpp
/// @version 0.5
/// @date 2026-07-27
/// @author Kyle Webster
/// @brief Utilities
// *****************
#pragma once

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
    if (!exists) throw;
    return &val;
  }
};

/// @brief pointer that can be nullptr
template <typename T> using OptPtr = const T *;

/// @brief pointer that can NOT be nullptr
template <typename T> class ReqPtr {
  const T &ref; ///< const reference to T

public:
  ReqPtr(const T &r) : ref(r) {} ///< initialize from reference
  ReqPtr(const T *ptr) : ref(*ptr) {
    if (!ptr) throw;
  } ///< initialize from non-null ptr
  const T *const operator->() const { return &ref; } ///< ptr-style access
  const T       &operator*() const { return ref; }   ///< dereference non-null ptr
};

} // namespace eos
