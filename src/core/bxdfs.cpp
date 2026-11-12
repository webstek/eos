// *********************************************************************************************
/// @file bxdfs.cpp
/// @version 0.4
/// @date 2026-09-18
/// @author Kyle Webster
/// @brief implementations of complicated BxDF functions
// *****************************************************

#include "core/bxdfs.hpp"

namespace eos {

// *********************************************************************************************
/// @section DeltaDielectricBSDF implementations

Option<BxDFSample> DeltaDielectricBSDF::sampleDir(
  const Vec3 &w, R1 U_lobe, const R2 &U_dir, TransportType transport) const {
  const Vec3 w_o      = w;
  R1         abs_cosu = abs(w_o.z);
  if (abs_cosu < R1_EPS) { return {}; } // too close to perpendicular
  R1 R = dielectricFr(abs_cosu, ior_i, ior_t);
  R1 T = 1 - R;

  R1 pdf_r = R;
  R1 pdf_t = T;

  if (U_lobe < pdf_r) { // sample delta reflection
    const Vec3        w_i = {-w_o.x, -w_o.y, w_o.z};
    const Attenuation f_r = R / abs_cosu;
    return {pdf_r, w_i, f_r, 1, false};

  } else { // sample delta transmission
    const auto w_t = refract(w_o, ior_i, ior_t);
    if (!w_t) [[unlikely]] { return {}; } // TIR ~ shouldn't happen because lobe sampling on T

    const R1    eta2   = sqr(ior_i / ior_t);
    Attenuation f_t    = T / abs(w_t->z);
    R1          weight = 1;
    if (transport == TransportType::RADIANCE) {
      f_t *= eta2;
      weight *= eta2;
    }
    return {pdf_t, w_t.val, f_t, weight, true};
  }
}

// *********************************************************************************************
/// @section DielectricBSDF implementations
/// TODO: pdfDir, sampleDir

Attenuation DielectricBSDF::f(const Vec3 &w_i, const Vec3 &w_o) const {
  const R1   cos_io     = w_i.z * w_o.z;
  const bool reflection = cos_io > 0;
  if (reflection) {
    Nrm3     h_r = (w_i + w_o).normalized(); // reflection half-vector
    /// TODO: guard on h_r = 0...
    const R1 F = dielectricFr(abs(w_i % h_r), ior_i, ior_t);
    return k * F * ggx.G2(w_o, w_i, h_r) * ggx.D(h_r) / (4 * cos_io);
  } else {                                                      // transmission
    const Nrm3 h_t = (-ior_i * w_i + ior_t * w_o).normalized(); // transmission half-vector
    /// TODO: guard on h_t=0
    const R1   cos_i = w_i % h_t;
    const R1   cos_o = w_o % h_t;
    const R1   F     = dielectricFr(abs(cos_i), ior_i, ior_t);
    const R1   J     = // transmission Jacobian times 1/|w_i%Z * w_o%Z|
      abs(cos_i) * abs(cos_o) * sqr(ior_t) / (abs(cos_io) * sqr(ior_i * cos_i + ior_t * cos_o));
    return k.sqrt() * (1 - F) * ggx.G2(w_o, w_i, h_t) * ggx.D(h_t) * J;
  }
}

R1 DielectricBSDF::pdfDir(
  const Vec3 &w_samp, const Vec3 &w_cond, TransportType transport) const {
  return 0;
}

Option<BxDFSample> DielectricBSDF::sampleDir(
  const Vec3 &w, R1 U_lobe, const R2 &U_dir, TransportType transport) const {
  return {};
}

} // namespace eos
