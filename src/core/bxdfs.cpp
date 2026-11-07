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

} // namespace eos
