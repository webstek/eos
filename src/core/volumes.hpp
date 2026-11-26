// *********************************************************************************************
/// @file volumes.hpp
/// @version 0.1
/// @date 2026-11-26
/// @author Kyle Webster
/// @brief Volume data interface
// *****************************
#pragma once

#include "base/spatial.hpp"
#include "core/textures.hpp"

#include "nanovdb/IO.h"

#include <memory>

namespace eos {

// *********************************************************************************************
/// @section volumetric data interface

/// @brief volumetric data of type T
template <typename T> class Volume {
public:
  virtual ~Volume() = default;

  virtual T at(const Pnt3 &c) const = 0; ///< get data at coordinate c
};

// *********************************************************************************************
/// @section volumetric data implementations

/// @brief grid data
template <typename T> class GridVol : public Volume<T> {
  LUT3D<T> grid;

public:
  GridVol(LUT3D<T> _grid) : grid(_grid) {}

  T at(const Pnt3 &c) const override { return grid.eval(c); }
};

/// @brief volumetric data from textures (procedural or otherwise)
template <typename T> class TexVol : public Volume<T> {
  std::unique_ptr<Tex3D<T>> tex;

public:
  TexVol(std::unique_ptr<Tex3D<T>> _tex) : tex(std::move(_tex)) {}

  T at(const Pnt3 &c) const override { return tex->eval(c); }
};

/// @brief NanoVDB volume
template <typename T, typename W = float> class NanoVDBVol : public Volume<T> {
  nanovdb::GridHandle<nanovdb::HostBuffer> handle;
  const nanovdb::NanoGrid<W>              *grid;
  T                                        base;

  /// @section private member functions
  u32 index(float u, int axis) const {
    const double lo = grid->indexBBox().min()[axis];
    const double hi = grid->indexBBox().max()[axis];
    return static_cast<u32>(std::round(lo + u * (hi - lo)));
  };

public:
  NanoVDBVol(const std::string &path, const T &_base = T(1))
      : handle(nanovdb::io::readGrid(path)), grid(handle.grid<W>()), base(_base) {
    if (!grid) { throw std::runtime_error("NanoVDB grid type does not match volume type"); }
  }

  T at(const Pnt3 &c) const override {
    return base *
           grid->tree().getValue(nanovdb::Coord(index(c.x, 0), index(c.y, 1), index(c.z, 2)));
  }
};

} // namespace eos
