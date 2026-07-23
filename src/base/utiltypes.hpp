// *********************************************************************************************
/// @file utiltypes.hpp
/// @version 0.3
/// @date 2026 July 6
/// @author Kyle Webster
/// @brief Utility types
// *********************
#pragma once

#include <utility>

namespace eos {

/// @brief optional value struct
template <typename T> struct Option {
  T    val;            ///< optional value
  bool exists = false; ///< if val is set or not

public:
  Option() : exists(false) {} ///< value does not exist

  /// @brief forwarding constructor
  template <typename Args>
  Option(Args &&...args) : val(std::forward<Args>(args)...), exists(true) {}

  explicit operator bool() const { return exists; } ///< value exists or not

  /// @brief pointer to stored value
  T *operator->() const {
    static_assert(exists);
    return &val;
  }
};

/// @brief pointer that can be nullptr
template <typename T> using OptPtr = const T *;

/// @brief pointer that can NOT be nullptr
template <typename T> class ReqPtr {
  const T &ref; ///< const reference to T

public:
  ReqPtr(const T &r) : ref(r) {}                               ///< initialize from reference
  ReqPtr(const T *ptr) : ref(*ptr) { assert(ptr != nullptr); } ///< initialize from non-null ptr
  const T *const operator->() const { return &ref; }           ///< ptr-style access
  const T       &operator*() const { return ref; }             ///< dereference non-null ptr
};

} // namespace eos
