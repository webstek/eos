// *********************************************************************************************
/// @file bxdfs.cpp
/// @version 0.5
/// @date 2026-11-12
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

Attenuation DielectricBSDF::f(const Vec3 &w_i, const Vec3 &w_o) const {
  const R1   cos_io     = w_i.z * w_o.z;
  const bool reflection = cos_io > 0;
  if (reflection) {
    const Nrm3 h_r = (w_i + w_o).normalized(); // reflection half-vector
    /// TODO: guard on h_r = 0...
    const R1   F = dielectricFr(abs(w_i % h_r), ior_i, ior_t);
    return k * F * ggx.G2(w_o, w_i, h_r) * ggx.D(h_r) / (4 * cos_io);
  } else {                                               // transmission
    Nrm3 h_t = (ior_i * w_i + ior_t * w_o).normalized(); // transmission half-vector
    if (w_i % h_t * w_i.z < 0) { h_t *= -1; }            // orient towards w_i
    /// TODO: guard on h_t=0
    const R1 cos_i = w_i % h_t;
    const R1 cos_o = w_o % h_t;
    const R1 F     = dielectricFr(abs(cos_i), ior_i, ior_t);
    const R1 J     = // refraction jacobian times |cos_i|/|w_i%Z * w_o%Z|
      abs(cos_i) * abs(cos_o) * sqr(ior_t) / (abs(cos_io) * sqr(ior_i * cos_i + ior_t * cos_o));
    return k.sqrt() * (1 - F) * ggx.G2(w_o, w_i, h_t) * ggx.D(h_t) * J;
  }
}

R1 DielectricBSDF::pdfDir(
  const Vec3 &w_samp, const Vec3 &w_cond, TransportType transport) const {
  const bool reflection = w_samp.z * w_cond.z > 0;
  if (reflection) {
    const Nrm3 h_r      = (w_samp + w_cond).normalized(); // need to guard on 0 still
    const R1   cos_cond = abs(w_cond % h_r);
    const R1   p_refl   = dielectricFr(cos_cond, ior_i, ior_t);
    const R1   J        = 0.25f / cos_cond; // reflection jacobian
    return ggx.VNDF(w_cond, h_r) * J * p_refl;
  } else {
    Nrm3 h_t = (ior_i * w_cond + ior_t * w_samp).normalized();
    if (w_cond % h_t * w_cond.z < 0) { h_t *= -1; }
    const R1 cond_dot_h = w_cond % h_t;
    const R1 samp_dot_h = w_samp % h_t;
    const R1 p_trans    = 1 - dielectricFr(abs(cond_dot_h), ior_i, ior_t);
    const R1 J          = // refraction jacobian
      sqr(ior_t) * abs(samp_dot_h) / sqr(ior_i * cond_dot_h + ior_t * samp_dot_h);
    return ggx.VNDF(w_cond, h_t) * J * p_trans;
  }
}

Option<BxDFSample> DielectricBSDF::sampleDir(
  const Vec3 &w, R1 U_lobe, const R2 &U_dir, TransportType transport) const {
  // sample VNDF conditioned on w
  const Nrm3 h     = ggx.sampleVNDF(w, U_dir.x, U_dir.y);
  const R1   pdf_h = ggx.VNDF(w, h);

  // choose lobe
  const R1 w_dot_h = w % h;
  const R1 F       = dielectricFr(abs(w_dot_h), ior_i, ior_t);
  const R1 T       = 1 - F;
  const R1 pdf_r   = F;
  const R1 pdf_t   = T;

  if (U_lobe < pdf_r) { // reflection
    const Vec3 w_samp = reflect(w, h);
    if (w_samp.z * w.z < 0) { return {}; } // reflecting to interior is a nono
    /// TODO: handle multiple facet scattering
    const R1          pdf_samp = pdf_h / (4 * abs(w_dot_h));
    const R1          pdf      = pdf_r * pdf_samp;
    const R1          G2       = ggx.G2(w_samp, w, h);
    const Attenuation f        = k * F * G2 * ggx.D(h) / (4 * abs(w.z * w_samp.z));
    const Attenuation weight   = k * G2 / ggx.G1(w, h);
    return {pdf, w_samp, f, weight, false};

  } else { // transmission
    const auto w_samp = refract(w, h, ior_i, ior_t);
    if (!w_samp || w_samp->z * w.z > 0) { return {}; }
    /// TODO: handle multiple facet scattering
    const R1    samp_dot_h = w_samp.val % h;
    const R1    J = sqr(ior_t) * abs(samp_dot_h) / sqr(ior_i * w_dot_h + ior_t * samp_dot_h);
    const R1    pdf_samp = pdf_h * J;
    const R1    pdf      = pdf_t * pdf_samp;
    const R1    G2       = ggx.G2(w_samp.val, w, h);
    Attenuation f      = k.sqrt() * T * G2 * ggx.D(h) * J * abs(w_dot_h) / abs(w.z * w_samp->z);
    Attenuation weight = k.sqrt() * G2 / ggx.G1(w, h);
    if (transport == TransportType::RADIANCE) {
      const R1 inv_eta2 = sqr(ior_i / ior_t);
      f *= inv_eta2;
      weight *= inv_eta2;
    }
    return {pdf, w_samp.val, f, weight, true};
  }
}

} // namespace eos
