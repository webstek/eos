// *********************************************************************************************
/// @file textures.hpp
/// @version 0.1
/// @date 2026-11-13
/// @author Kyle Webster
/// @brief Texture interface and definitions
// *****************************************
#pragma once

#include "base/buffers.hpp"
#include "base/numeric.hpp"

namespace eos {

// *********************************************************************************************
/// @section texture interfaces

template <typename T> struct Tex1D {
  virtual ~Tex1D() = default;

  virtual T eval(R1 u) const = 0;
};

template <typename T> struct Tex2D {
  virtual ~Tex2D() = default;

  virtual T eval(const R2 &uv) const = 0;
};

template <typename T> struct Tex3D {
  virtual ~Tex3D() = default;

  virtual T eval(const R3 &uvw) const = 0;
};

// *********************************************************************************************
/// @section texture definitions and implementations

// *************************************************************
/// @subsection lookup textures

/// @brief LUT utilities
namespace {

/// @brief lerp interval from parametric coordinate and LUT width
struct LerpInterval {
  u32 lb;
  u32 ub;
  R1  t;

  /// @brief construct from parametric coordinate u in [0,1] and width n
  LerpInterval(R1 u, u32 n) {
    const R1 un = clamp(0, u * n - 0.5, n - 1);
    lb          = static_cast<u32>(un);
    ub          = min(lb + 1, n - 1);
    t           = un - lb;
  }
};

/// @brief lerp between a and b, with blend factor t in [0,1]
/// @warning T must support T*R1 and T+T
template <typename T> inline T lerp(const T &a, const T &b, R1 t) { return a + (b - a) * t; }

} // namespace

/// @brief lookup texture evaluation mode
enum class LUTMode { NEAREST, LERP };

template <typename T, LUTMode mode = LUTMode::LERP> struct LUT1D : public Tex1D<T> {
  std::vector<T> data;

public:
  LUT1D(u32 size) { data.resize(size); }

  inline T eval(R1 u) const override {
    const u32 n = static_cast<u32>(data.size());
    if constexpr (mode == LUTMode::NEAREST) {
      return data[static_cast<u32>(u * n)];
    } else {
      const auto a = LerpInterval(u, n);
      return lerp(data[a.lb], data[a.ub], a.t);
    }
  }
};

template <typename T, LUTMode mode = LUTMode::LERP> struct LUT2D : public Tex2D<T> {
  Buffer2<T> data;

public:
  LUT2D(u32 w, u32 h) : data(w, h) {}

  inline N2 res() const { return {data.w, data.h}; }

  inline T eval(const R2 &uv) const override {
    if constexpr (mode == LUTMode::NEAREST) {
      return data.at(static_cast<u32>(uv.x * data.w), static_cast<u32>(uv.y * data.h));
    } else {
      const auto a = LerpInterval(uv.x, data.w);
      const auto b = LerpInterval(uv.y, data.h);
      return lerp(lerp(data.at(a.lb, b.lb), data.at(a.ub, b.lb), a.t),
        lerp(data.at(a.lb, b.ub), data.at(a.ub, b.ub), a.t), b.t);
    }
  }
};

template <typename T, LUTMode mode = LUTMode::LERP> struct LUT3D : public Tex3D<T> {
  Buffer3<T> data;

public:
  LUT3D(u16 w, u16 h, u16 d) : data(w, h, d) {}

  inline N3 res() const { return {data.w, data.h, data.d}; }

  inline T eval(const R3 &uvw) const override {
    if constexpr (mode == LUTMode::NEAREST) {
      return data.at(static_cast<u16>(uvw.x * data.w), static_cast<u16>(uvw.y * data.h),
        static_cast<u16>(uvw.z * data.d));
    } else {
      const auto a    = LerpInterval(uvw.x, data.w);
      const auto b    = LerpInterval(uvw.y, data.h);
      const auto c    = LerpInterval(uvw.z, data.d);
      const T    c_lb = lerp(lerp(data.at(a.lb, b.lb, c.lb), data.at(a.ub, b.lb, c.lb), a.t),
        lerp(data.at(a.lb, b.ub, c.lb), data.at(a.ub, b.ub, c.lb), a.t), b.t);
      const T    c_ub = lerp(lerp(data.at(a.lb, b.lb, c.ub), data.at(a.ub, b.lb, c.ub), a.t),
        lerp(data.at(a.lb, b.ub, c.ub), data.at(a.ub, b.ub, c.ub), a.t), b.t);
      return lerp(c_lb, c_ub, c.t);
    }
  }
};

// *************************************************************
/// @subsection procedural textures

template <typename T> struct ConstTex : public Tex1D<T>, public Tex2D<T>, public Tex3D<T> {
  T v;

  ConstTex(const T &_v) : v(_v) {}

  inline T eval(R1 u) const override { return v; }
  inline T eval(const R2 &uv) const override { return v; }
  inline T eval(const R3 &uvw) const override { return v; }
};

template <typename T> struct Checker2D : public Tex2D<T> {
  T  v0;
  T  v1;
  R1 freq; ///< checks per unit uv

  Checker2D(const T &_v0, const T &_v1, R1 _freq = 2) : v0(_v0), v1(_v1), freq(_freq) {}

  inline T eval(const R2 &uv) const override {
    const u32 i = static_cast<u32>(uv.x * freq);
    const u32 j = static_cast<u32>(uv.y * freq);
    return (i + j) % 2 == 0 ? v0 : v1;
  }
};

template <typename T> struct Checker3D : public Tex3D<T> {
  T  v0;
  T  v1;
  R1 freq; ///< checks per unit uvw

  Checker3D(const T &_v0, const T &_v1, R1 _freq = 2) : v0(_v0), v1(_v1), freq(_freq) {}

  inline T eval(const R3 &uvw) const override {
    const i32 i = static_cast<i32>(std::floor(uvw.x * freq));
    const i32 j = static_cast<i32>(std::floor(uvw.y * freq));
    const i32 k = static_cast<i32>(std::floor(uvw.z * freq));
    return ((i + j + k) & 1) == 0 ? v0 : v1;
  }
};

} // namespace eos
