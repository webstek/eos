// *********************************************************************************************
/// @file bxdfs.cpp
/// @version 0.6
/// @date 2026-11-13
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
  if (w_i.z == 0 || w_o.z == 0) { return 0; }
  const R1 eta_i = ior(w_i);
  const R1 eta_o = ior(w_o);
  const R1 E     = K(dielectricEss(abs(w_o.z), ggx.isoAlpha(), iorOpposite(w_o) / eta_o));

  if (w_i.z * w_o.z > 0) {                     // reflection
    const Nrm3 h_r = (w_i + w_o).normalized(); // nonzero since w_i, w_o share a hemisphere
    const R1   F   = dielectricFr(abs(w_i % h_r), eta_i, iorOpposite(w_i));
    return E * F * ggx.G2(w_o, w_i, h_r) * ggx.D(h_r) / (4 * abs(w_i.z * w_o.z));
  }

  // transmission
  const Vec3 h_sum = eta_i * w_i + eta_o * w_o;        // generalized half-vector
  if (h_sum.normSquared() < sqr(R1_EPS)) { return 0; } // only for matched iors, w_o = -w_i
  Nrm3 h_t = h_sum.normalized();
  if (h_t.z < 0) { h_t *= -1; }
  const R1 i_dot_h = w_i % h_t;
  const R1 o_dot_h = w_o % h_t;
  if (i_dot_h * w_i.z <= 0 || o_dot_h * w_o.z <= 0) { return 0; } // back-facing microfacet
  const R1 F = dielectricFr(abs(o_dot_h), eta_o, eta_i);
  const R1 J = // |w_i.h||w_o.h| eta_o^2 / (|w_i.z w_o.z| (eta_i w_i.h + eta_o w_o.h)^2)
    abs(i_dot_h * o_dot_h) * sqr(eta_o) /
    (abs(w_i.z * w_o.z) * sqr(eta_i * i_dot_h + eta_o * o_dot_h));
  return E * (1 - F) * ggx.G2(w_o, w_i, h_t) * ggx.D(h_t) * J;
}

R1 DielectricBSDF::pdfDir(
  const Vec3 &w_samp, const Vec3 &w_cond, TransportType transport) const {
  if (w_samp.z == 0 || w_cond.z == 0) { return 0; }
  const R1 eta_c = ior(w_cond);
  const R1 eta_t = iorOpposite(w_cond);

  if (w_samp.z * w_cond.z > 0) {                          // reflection
    const Nrm3 h_r      = (w_samp + w_cond).normalized(); // in w_cond's hemisphere
    const R1   cond_dot = w_cond % h_r;
    const R1   p_refl   = dielectricFr(cond_dot, eta_c, eta_t);
    const R1   J        = 0.25f / cond_dot; // reflection jacobian
    return ggx.VNDF(w_cond, h_r) * J * p_refl;
  }

  // transmission
  const Vec3 h_sum = eta_c * w_cond + eta_t * w_samp;
  if (h_sum.normSquared() < sqr(R1_EPS)) { return 0; }
  Nrm3 h_t = h_sum.normalized();
  if (h_t.z * w_cond.z < 0) { h_t *= -1; } // VNDF samples normals in w_cond's hemisphere
  const R1 cond_dot_h = w_cond % h_t;
  const R1 samp_dot_h = w_samp % h_t;
  if (samp_dot_h >= 0) { return 0; } // refraction through h can't produce w_samp
  const R1 p_trans = 1 - dielectricFr(abs(cond_dot_h), eta_c, eta_t);
  const R1 J       = // refraction jacobian
    sqr(eta_t) * abs(samp_dot_h) / sqr(eta_c * cond_dot_h + eta_t * samp_dot_h);
  return ggx.VNDF(w_cond, h_t) * J * p_trans;
}

Option<BxDFSample> DielectricBSDF::sampleDir(
  const Vec3 &w, R1 U_lobe, const R2 &U_dir, TransportType transport) const {
  if (w.z == 0) { return {}; }
  const R1 eta_w = ior(w);
  const R1 eta_t = iorOpposite(w);

  // sample VNDF conditioned on w
  const Nrm3 h       = ggx.sampleVNDF(w, U_dir.x, U_dir.y);
  const R1   w_dot_h = w % h;
  if (w_dot_h <= 0) { return {}; }
  const R1 pdf_h = ggx.VNDF(w, h);
  const R1 E     = // energy normalization factor
    K(dielectricEss(abs(w.z), ggx.isoAlpha(), eta_t / eta_w));

  // choose lobe
  const R1 F     = dielectricFr(w_dot_h, eta_w, eta_t);
  const R1 T     = 1 - F;
  const R1 pdf_r = F;
  const R1 pdf_t = T;

  if (U_lobe < pdf_r) { // reflection
    const Vec3 w_samp = reflect(w, h);
    if (w_samp.z * w.z <= 0) { return {}; } // reflecting to interior is a nono
    /// TODO: handle multiple facet scattering
    const R1          pdf_samp = pdf_h / (4 * w_dot_h);
    const R1          pdf      = pdf_r * pdf_samp;
    const R1          G2       = ggx.G2(w_samp, w, h);
    const Attenuation f        = E * F * G2 * ggx.D(h) / (4 * abs(w.z * w_samp.z));
    const Attenuation weight   = E * G2 / ggx.G1(w, h);
    return {pdf, w_samp, f, weight, false};

  } else { // transmission
    const auto w_samp = refract(w, h, eta_w, eta_t);
    if (!w_samp || w_samp->z * w.z >= 0) { return {}; }
    /// TODO: handle multiple facet scattering
    const R1 samp_dot_h = w_samp.val % h;
    const R1 J = sqr(eta_t) * abs(samp_dot_h) / sqr(eta_w * w_dot_h + eta_t * samp_dot_h);
    const R1 pdf_samp = pdf_h * J;
    const R1 pdf      = pdf_t * pdf_samp;
    const R1 G2       = ggx.G2(w_samp.val, w, h);
    // f is the radiance BSDF, so its eta^2 factor uses the ior on the camera-side direction
    const R1 eta_cam    = transport == TransportType::RADIANCE ? eta_w : eta_t;
    const R1 eta2       = sqr(eta_cam / eta_t);
    const Attenuation f = E * T * G2 * ggx.D(h) * J * w_dot_h / abs(w.z * w_samp->z) * eta2;
    const Attenuation weight = E * G2 / ggx.G1(w, h) * eta2;
    return {pdf, w_samp.val, f, weight, true};
  }
}

// *********************************************************************************************
/// @section ConductorBRDF implementation

Attenuation ConductorBRDF::f(const Vec3 &w_i, const Vec3 &w_o) const {
  const R1 cos_io = w_i.z * w_o.z;
  if (cos_io <= 0) { return 0; }
  const Nrm3 w_m = (w_i + w_o).normalized();
  return K(conductorEss(abs(w_o.z), ggx.isoAlpha()), F0) *
         conductorFr(abs(w_i % w_m), eta, k) * ggx.G2(w_o, w_i, w_m) * ggx.D(w_m) /
         (4 * cos_io);
}

R1 ConductorBRDF::pdfDir(
  const Vec3 &w_samp, const Vec3 &w_cond, TransportType transport) const {
  const R1 cos_sc = w_samp.z * w_cond.z;
  if (cos_sc <= 0) { return 0; }
  const Nrm3 w_m = (w_samp + w_cond).normalized();
  const R1   J   = 0.25f / abs(w_cond % w_m);
  return ggx.VNDF(w_cond, w_m) * J;
}

Option<BxDFSample> ConductorBRDF::sampleDir(
  const Vec3 &w, R1 U_lobe, const R2 &U_dir, TransportType transport) const {
  const Nrm3 w_m     = ggx.sampleVNDF(w, U_dir.x, U_dir.y);
  const Vec3 w_samp  = reflect(w, w_m);
  const R1   w_dot_m = w % w_m;
  if (w_samp.z * w.z <= 0 || w_dot_m <= 0) { return {}; }
  const R1          pdf_h = ggx.VNDF(w, w_m);
  const R1          pdf   = pdf_h / (4 * abs(w_dot_m));
  const R1          G2    = ggx.G2(w_samp, w, w_m);
  const Attenuation F     = conductorFr(abs(w_dot_m), eta, k);
  const Attenuation E     = // energy normalization factor
    K(conductorEss(abs(w.z), ggx.isoAlpha()), F0);
  const Attenuation f      = E * F * G2 * ggx.D(w_m) / (4 * w.z * w_samp.z);
  const Attenuation weight = E * F * G2 / ggx.G1(w, w_m);
  return {pdf, w_samp, f, weight, false};
}

} // namespace eos
