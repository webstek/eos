// *********************************************************************************************
/// @file transport.hpp
/// @version 0.16
/// @date 2026-11-26
/// @author Kyle Webster
/// @brief Quantity transported by rays - i.e. spectral quantities
// ***************************************************************
#pragma once

#include "base/color.hpp"
#include "base/numeric.hpp"

namespace eos {

/// TODO: move to spectra.hpp

/// @brief transport type
enum TransportType { RADIANCE, IMPORTANCE };

/// @brief spectral quantitiy definition
struct Spectrum {
  RGBf val;

  Spectrum() = default;
  Spectrum(R1 s) : val(s) {}              ///< init to single value
  Spectrum(R3 v) : val(v) {}              ///< init using R3
  operator R3() const { return val.rgb; } ///< implicit conversion to R3

  /// @section operators
  inline Spectrum        operator-() const { return -val.rgb; }
  inline Spectrum        operator/(R1 d) const { return val.rgb / d; }
  inline Spectrum        operator*(R1 s) const { return val.rgb * s; }
  friend Spectrum        operator-(R1 s, const Spectrum &L) { return R3(s) - L.val.rgb; }
  friend Spectrum        operator+(R1 s, const Spectrum &L) { return R3(s) + L.val.rgb; }
  inline Spectrum        operator+(const Spectrum &L) const { return val.rgb + L.val.rgb; }
  inline Spectrum        operator-(const Spectrum &L) const { return val.rgb - L.val.rgb; }
  inline Spectrum        operator*(const Spectrum &L) const { return val.rgb * L.val.rgb; }
  inline Spectrum        operator/(const Spectrum &L) const { return val.rgb / L.val.rgb; }
  inline friend Spectrum operator*(R1 s, const Spectrum &L) { return L.val.rgb * s; }
  constexpr void         operator+=(const Spectrum &L) { val.rgb += L.val.rgb; }
  constexpr void         operator*=(const Spectrum &L) { val.rgb *= L.val.rgb; }
  constexpr R1           operator[](const u8 i) const { return val.rgb[i]; }
  constexpr R1          &operator[](const u8 i) { return val.rgb[i]; }

  /// @section inline functions
  inline R1       sum() const { return val.rgb.x + val.rgb.y + val.rgb.z; }
  inline R1       avg() const { return sum() / 3; }
  inline R1       supNorm() const { return val.rgb.normSup(); }
  inline bool     nonzero() const { return val.rgb.nonzero(); }
  inline R1       component(u8 i) const { return val.rgb[i]; }
  inline Spectrum sqrt() const { return val.rgb.sqrt(); }
  inline Spectrum sqr() const { return val.rgb.sqr(); }
};
using Radiance    = Spectrum;
using Importance  = Spectrum;
using Attenuation = Spectrum;

/// @subsection Spectrum related free functions
inline Spectrum exp(const Spectrum &L) { return exp(L.val.rgb); }

} // namespace eos
