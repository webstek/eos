// *********************************************************************************************
/// @file lights.hpp
/// @version 0.19
/// @date 2026-11-28
/// @author Kyle Webster
/// @brief Light interface and definitions
// ***************************************
#pragma once

#include "base/numeric.hpp"
#include "base/sampling.hpp"
#include "base/spatial.hpp"
#include "base/transport.hpp"
#include "base/utils.hpp"
#include "core/geometry.hpp"

#include <cassert>

namespace eos {

// *********************************************************************************************
/// @section light Li sampling structs

/// @brief incoming radiance and direction sample
struct LightLiSample {
  R1       pdf; ///< probability of sampling Li and w_l
  Radiance Li;  ///< radiance coming from direction w_l
  Vec3     u_l; ///< direction to point on light source
  R1       d;   ///< distance to point on light from sample context point
};

/// @brief outgoing radiance position and direction sample
struct LightLeSample {
  Ray      ray;        ///< outgoing ray
  Radiance L_e0;       ///< emitted radiance
  R1       L_e1;       ///< directional attenuation
  R1       dPdA;       ///< area probability density of origin
  R1       dPdProjSig; ///< projected solid angle probability density of direction
  Basis    basis;      ///< basis at ray origin
};

/// @brief sample context
struct LightSampleCtx {
  Pnt3 p;    ///< point to sample from
  Nrm3 n;    ///< normal at p
  Vec3 dpdu; ///< tangent at p
  Vec3 dpdv; ///< bitangent at p

  LightSampleCtx() = default;
  LightSampleCtx(const Pnt3 &_p, const Nrm3 &_n, const Vec3 &u, const Vec3 &v)
      : p(_p), n(_n), dpdu(u), dpdv(v) {}
  LightSampleCtx(const Pnt3 &_p) : p(_p), n({0, 0, 1}), dpdu({1, 0, 0}), dpdv({0, 1, 0}) {}
  LightSampleCtx(const GeometryIntersection &geom)
      : p(geom.p), n(geom.n), dpdu(geom.dpdu), dpdv(geom.dpdv) {}
  inline Vec3 toLocal(const Vec3 &u) const { return {dpdu % u, dpdv % u, n % u}; }
  inline Vec3 toWorld(const Vec3 &w) const { return dpdu * w.x + dpdv * w.y + n * w.z; }
};

// *********************************************************************************************
/// @section light interface and definitions

/// @brief Light interface
class Light {
public:
  bool infinite;
  bool delta_pnt;
  bool delta_dir;

  virtual ~Light() = default;

  /// @brief light cannot be hit by a scattering-sampled direct-light ray
  inline bool isDelta() const { return delta_pnt || delta_dir; }

  /// @brief samples light's contribution to a point
  virtual Option<LightLiSample> sampleLi(const LightSampleCtx &ctx, const R2 &U) const = 0;
  /// @brief pdf of the light's sampling routine
  virtual R1                    pdfLi(const LightSampleCtx &ctx, const Vec3 &w_l) const = 0;

  /// @brief samples an outgoing direction from a point on the light
  virtual LightLeSample sampleLe(const R4 &U) const = 0;
  /// @brief area probability density of sampleLe generating the point
  /// TODO: augment dPdA with point (once non-uniform area-light sampling is a thing)
  virtual R1            dPdA() const = 0;
  /// @brief projected solid angle probability density of sampleLe generating the direction
  /// @note dPdSig returns solid angle measure for infinite lights using worldspace vectors
  virtual R1            dPdSig(const Vec3 &w_o) const = 0;

  /// @brief directional attenuation given the cosine of the outgoing direction
  inline virtual R1 dirAttenuation(R1 cos_o) const { return 1; }

  /// @brief infinite light's emission along a ray
  /// @warning should only be called from infinite lights
  virtual inline Radiance Le(const Ray &ray) const = 0;

  /// @brief area light's emission
  /// @warning should only be called from area lights
  virtual inline Radiance L(const Vec3 &w_o, const GeometryIntersection &g_intr) const = 0;

  /// @brief centroid of light
  /// @warning should only be called from non-infinite lights
  virtual inline Pnt3 centroid() const = 0;
};

// *********************************************************************************************
/// @section non-infinite lights

/// @brief Point light
class PointLight : public Light {
  R3       p;   ///< world-space point
  Radiance L_e; ///< emitted radiance

public:
  PointLight(const Pnt3 &p, const Radiance &L) : p(p), L_e(L) {
    infinite  = false;
    delta_pnt = true;
    delta_dir = false;
  }

  inline Option<LightLiSample> sampleLi(const LightSampleCtx &ctx, const R2 &U) const override {
    const Vec3 l  = p - ctx.p;
    R1         d2 = l.normSquared();
    return {1.f, L_e / d2, l.normalized(), sqrt(d2)};
  };
  inline R1 pdfLi(const LightSampleCtx &ctx, const Vec3 &u_l) const override { return 0; };

  inline LightLeSample sampleLe(const R4 &U) const override {
    const Vec3 w_o = sampleUnitSphereUniform({U.z, U.w});
    return {{p, w_o}, L_e, 1, 1, pdfUnitSphereUniform(), orthoBasis(w_o)};
  }
  inline R1 dPdA() const override { return 1; }
  inline R1 dPdSig(const Vec3 &w_o) const override { return pdfUnitSphereUniform(); }

  inline Radiance Le(const Ray &ray) const override {
    assert(false && "Le called from non-infinite-light");
    return 0;
  }
  inline Radiance L(const Vec3 &w_o, const GeometryIntersection &g_intr) const override {
    assert(false && "L called from non-area-light");
    return 0;
  }
  inline Pnt3 centroid() const override { return p; }
};

/// @brief Cosine lobe attenuated area light
class AreaLight : public Light {
  Radiance L_e;         ///< emitted radiance
  bool     two_sided;   ///< emission on both sides or not
  R1       focus_power; ///< cosine lobe attenuation power

  const Geometry *geom;      ///< view of associated geometry
  Transform       transform; ///< transform of associated geometry
  R1              inv_sa;    ///< 1/surface area of the transformed geometry

public:
  AreaLight(const Radiance &_L_e, bool _two_sided, R1 _focus_power = 0)
      : L_e(_L_e), two_sided(_two_sided), focus_power(_focus_power) {
    infinite  = false;
    delta_pnt = false;
    delta_dir = false;
  }

  inline void setGeometry(const Geometry *_geom, const Transform &T) {
    geom      = _geom;
    transform = T;
    inv_sa    = geom->invSA(transform);
  }

  Option<LightLiSample> sampleLi(const LightSampleCtx &ctx, const R2 &U) const override;
  R1                    pdfLi(const LightSampleCtx &ctx, const Vec3 &w_l) const override;

  /// @brief cosine lobe attenuation factor
  constexpr R1 dirAttenuation(R1 cos_o) const override {
    return 0.5f * (focus_power + 2) * pow(cos_o, focus_power);
  }

  inline LightLeSample sampleLe(const R4 &U) const override {
    // sample point on geometry
    const auto  surf_sample = geom->sampleSurface({U.x, U.y});
    const Pnt3  p           = transform.forwardPnt(surf_sample.p);
    const Basis basis       = transform.forward(surf_sample.basis);
    const R1    dPdA        = inv_sa;

    // sample direction according to sidedness
    Vec3 w_o;
    if (two_sided) {
      if (U.z > 0.5) { // choose front hemisphere
        w_o = sampleUnitHemisphereCosinePower(focus_power, {2 * U.z - 1, U.w});
      } else {
        w_o   = sampleUnitHemisphereCosinePower(focus_power, {2 * U.z, U.w});
        w_o.z = -w_o.z;
      }
    } else {
      w_o = sampleUnitHemisphereCosinePower(focus_power, {U.z, U.w});
    }
    R1 dPdProjSig = pdfUnitHemisphereCosinePower(abs(w_o.z), focus_power) / abs(w_o.z);
    if (two_sided) { dPdProjSig /= 2; }
    const Vec3 u_o = basis.fromBasis(w_o);

    // fill sample info
    const R1 L_e1 = dirAttenuation(abs(w_o.z));
    const R1 flip = sign(w_o.z);
    return {
      {p, u_o}, L_e, L_e1, dPdA, dPdProjSig, {basis.e0, flip * basis.e1, flip * basis.e2}};
  }
  inline R1 dPdA() const override { return inv_sa; }
  inline R1 dPdSig(const Vec3 &w_o) const override {
    R1 dPdProjSig = pdfUnitHemisphereCosinePower(abs(w_o.z), focus_power) / abs(w_o.z);
    return two_sided ? dPdProjSig / 2 : dPdProjSig;
  }

  inline Radiance Le(const Ray &ray) const override {
    assert(false && "Le called from non-infinite light");
    return 0;
  }
  inline Radiance L(const Vec3 &u_o, const GeometryIntersection &g_intr) const override {
    R1 attenuation = dirAttenuation(abs(g_intr.n % u_o));
    if (two_sided) { return attenuation * L_e; }
    return g_intr.backface ? 0 : attenuation * L_e;
  }

  /// TODO: update with transformation of geometry centroid
  inline Pnt3 centroid() const override { return transform.forwardPnt({0, 0, 0}); }
};

// *********************************************************************************************
/// @section infinite lights

/// @brief background light
class BackgroundLight : public Light {
  R1       dist; // must be greater than the scene diameter
  Radiance L_e;

public:
  BackgroundLight(R1 _dist, const Radiance &_L_e) : dist(_dist), L_e(_L_e) {
    infinite  = true;
    delta_pnt = false;
    delta_dir = false;
  }

  inline Option<LightLiSample> sampleLi(const LightSampleCtx &ctx, const R2 &U) const override {
    return {pdfS2(), L_e, sampleS2(U), dist};
  };
  inline R1 pdfLi(const LightSampleCtx &ctx, const Vec3 &u_l) const override { return INV_4PI; }

  inline LightLeSample sampleLe(const R4 &U) const override {
    const Vec3  u    = sampleS2({U.z, U.w});
    const Basis B    = orthoBasis(u);
    const R2    disk = sampleDiskUniform(dist, {U.x, U.y});
    const Pnt3  p    = -dist * u + B.fromBasis({disk.x, disk.y, 0});
    return {{p, u}, L_e, 1, dPdA(), dPdSig({0, 0, 0}), B};
  }
  inline R1       dPdA() const override { return pdfDiskUniform(dist); }
  inline R1       dPdSig(const Vec3 &u) const override { return pdfS2(); }
  inline Radiance Le(const Ray &ray) const override { return L_e; }

  inline Radiance L(const Vec3 &w_o, const GeometryIntersection &g_intr) const override {
    assert(false && "L called from non-area-light");
    return 0;
  }
  inline Pnt3 centroid() const override {
    assert(false && "centroid called from infinite light");
    return 0;
  }
};

/// @brief directional light
class DirectionLight : public Light {
  R1       dist; // must be greater than the scene diameter
  Vec3     u_l;  ///< direction towards the light
  Radiance L_e;  ///< emitted radiance

public:
  DirectionLight(R1 _dist, const Vec3 &_l, const Radiance &_L_e)
      : dist(_dist), u_l(-_l.normalized()), L_e(_L_e) {
    infinite  = true;
    delta_pnt = false;
    delta_dir = true;
  }

  inline Option<LightLiSample> sampleLi(const LightSampleCtx &ctx, const R2 &U) const override {
    return {1, L_e, u_l, dist};
  }
  inline R1 pdfLi(const LightSampleCtx &ctx, const Vec3 &u_l) const override { return 0; }

  inline LightLeSample sampleLe(const R4 &U) const override {
    const Pnt3  o    = dist * u_l;                           // point outside scene
    const Basis B    = orthoBasis(-u_l);                     // basis on disk
    const R2    disk = sampleDiskUniform(dist, {U.x, U.y});  // offset in disk
    const Pnt3  p    = o + B.fromBasis({disk.x, disk.y, 0}); // outgoing ray origin
    return {{p, -u_l}, L_e, 1, dPdA(), 1, B};
  }
  constexpr R1    dPdA() const override { return pdfDiskUniform(dist); }
  constexpr R1    dPdSig(const Vec3 &u) const override { return 0; }
  constexpr R1    dirAttenuation(R1 cos_o) const override { return 0; }
  inline Radiance Le(const Ray &ray) const override { return 0; }

  inline Radiance L(const Vec3 &w_o, const GeometryIntersection &g_intr) const override {
    assert(false && "L called from non-area-light");
    return 0;
  }
  inline Pnt3 centroid() const override {
    assert(false && "centroid called from infinite light");
    return 0;
  }
};

} // namespace eos
