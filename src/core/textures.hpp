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

  virtual const T &eval(R1 u) const = 0;
};

template <typename T> struct Tex2D {
  virtual ~Tex2D() = default;

  virtual const T &eval(const R2 &uv) const = 0;
};

template <typename T> struct Tex3D {
  virtual ~Tex3D() = default;

  virtual const T &eval(const R3 &uvw) const = 0;
};

// *********************************************************************************************
/// @section texture definitions and implementations
/// TODO: interpolation

// *************************************************************
/// @subsection lookup textures

template <typename T> struct LUT1D : public Tex1D<T> {
  std::vector<T> data;

public:
  LUT1D(u32 size) { data.resize(size); }
  constexpr const T &eval(R1 u) const {
    const u32 i = static_cast<u32>(u * data.size());
    return data[i];
  }
};

template <typename T> struct LUT2D : public Tex2D<T> {
  Buffer2<T> data;

public:
  LUT2D(u32 w, u32 h) : data(w, h) {}
  constexpr const T &eval(const R2 &uv) const {
    const u32 i = static_cast<u32>(uv.x * data.w);
    const u32 j = static_cast<u32>(uv.y * data.h);
    return data.at(i, j);
  }
};

template <typename T> struct LUT3D : public Tex3D<T> {
  Buffer3<T> data;

public:
  LUT3D(u16 w, u16 h, u16 d) : data(w, h, d) {}
  constexpr const T &eval(const R3 &uvw) const {
    const u16 i = static_cast<u16>(uvw.x * data.w);
    const u16 j = static_cast<u16>(uvw.y * data.h);
    const u16 k = static_cast<u16>(uvw.z * data.d);
    return data.at(i, j, k);
  }
};

// *************************************************************
/// @subsection procedural textures

template <typename T> struct ConstTex : public Tex1D<T>, public Tex2D<T>, public Tex3D<T> {
  T v;

  ConstTex(const T &_v) : v(_v) {}

  constexpr const T &eval(R1 u) const { return v; }
  constexpr const T &eval(const R2 &uv) const { return v; }
  constexpr const T &eval(const R3 &uvw) const { return v; }
};

template <typename T> struct Checker2D : public Tex2D<T> {
  T v0;
  T v1;
  R1 freq; ///< checks per unit uv

  Checker2D(const T &_v0, const T &_v1, R1 _freq = 2) : v0(_v0), v1(_v1), freq(_freq) {}

  constexpr const T &eval(const R2 &uv) const {
    const u32 i = static_cast<u32>(uv.x * freq);
    const u32 j = static_cast<u32>(uv.y * freq);
    return (i + j) % 2 == 0 ? v0 : v1;
  }
};

} // namespace eos
