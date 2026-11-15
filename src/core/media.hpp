// *********************************************************************************************
/// @file media.hpp
/// @version 0.9
/// @date 2026-11-14
/// @author Kyle Webster
/// @brief Medium interface and definitions
// ****************************************
#pragma once

#include "base/sampling.hpp"
#include "base/transform.hpp"
#include "base/utils.hpp"
#include "core/numsamplers.hpp"
#include "core/phasefunctions.hpp"
#include "core/textures.hpp"

#include <memory>

namespace eos {

// *********************************************************************************************
/// @section medium related structs

struct MediumInteraction {
  Radiance              L_e;     ///< emission
  Attenuation           sigma_a; ///< absorption coefficient
  Attenuation           sigma_s; ///< scattering coefficient
  Option<PhaseFunction> pf;      ///< phase function

  inline Attenuation sigma_t() const { return sigma_a + sigma_s; }
};

enum TransferType { ABSORBED, SCATTERED, EXITED };

/// @brief medium transfer sample information
struct TransferSample {
  TransferType type; ///< free path interaction sampled
  Attenuation  Tr;   ///< transmittance for any type
  R3           pdf;  ///< per-channel pdf of sample

  /// @section absorption type values
  Radiance    L_e     = 0; ///< emitted radiance at p
  Attenuation sigma_a = 0; ///< absorption coefficient at p

  /// @section scattering type values ~ medium holds phase function
  Attenuation           sigma_s = 0;  ///< scattering coefficient at p
  R1                    d       = 0;  ///< sampled free path distance
  Option<PhaseFunction> pf      = {}; ///< phase function at p, exists if .type is SCATTERED
};

/// @brief majorant sample context
struct MajorantSampleCtx {
  const Ray &ray;   ///< ray to look along
  R1         t_min; ///< total bounding minimum distance
  R1         t_max; ///< total bounding maximum distance
};

/// @brief majorant info for some ray
struct MajorantInfo {
  R1          dist;      ///< length of the majorant
  Attenuation sigma_maj; ///< majorant
};

/// @brief majorant sample information
struct MajorantSample {
  R3                        pdf;       ///< per-channel pdf
  R1                        t;         ///< distance along context ray
  Attenuation               T_maj;     ///< transmittance from t_min to t
  Attenuation               sigma_maj; ///< majorant between t_min and t
  Option<MediumInteraction> intr;      ///< optional medium interaction along majorant
  bool                      exited;    ///< true if sample exited the medium

  /// @brief vacuum constructor
  static MajorantSample vacuum(R1 t_max) { return {1, t_max, 1, 0, {}, true}; }
};

/// @brief equiangular distance sample geometry
struct EquiangularGeom {
  R1 D;
  R1 delta;
  R1 a;
  R1 b;
  R1 theta_a;
  R1 theta_b;

  EquiangularGeom(const Pnt3 &p, const Ray &r, R1 t_min, R1 t_max) {
    delta           = (p - r.o) % r.u;
    const Pnt3 proj = r(delta);
    a               = t_min - delta;
    b               = t_max - delta;
    D               = (p - proj).norm();
    theta_a         = atan2(a, D);
    theta_b         = atan2(b, D);
  }
};

// *********************************************************************************************
/// @section medium interface

/// @brief medium interface
class Medium {
public:
  R1   ior;              ///< index of refraction of medium
  bool scatters = false; ///< flag for medium causing scattering

  virtual ~Medium() = default;

  /// @brief evaluate the transmittance along a ray segment
  virtual Attenuation    transmittance(const Ray &ray, R1 t_max, R1 U = 0) const = 0;
  /// @brief sample the transfer of a ray through the medium
  virtual TransferSample sampleTransfer(const Ray &ray, R1 t_max, u8 channel, R1 U_dist,
    R1 U_type, R1 U_equiangular = 0, const Pnt3 &p = {0, 0, 0}) const = 0;
  virtual MajorantSample sampleMajorant(
    const MajorantSampleCtx &ctx, u8 channel, R1 U_t) const = 0;
};

// *********************************************************************************************
/// @section medium implementations

/// @brief vacuum medium
class VacuumMedium : public Medium {

public:
  VacuumMedium() { ior = 1.0; }

  inline Attenuation transmittance(const Ray &ray, R1 t_max, R1 U = 0) const override {
    return 1;
  }
  inline TransferSample sampleTransfer(const Ray &ray, R1 t_max, u8 channel, R1 U_dist,
    R1 U_type, R1 U_equiangular, const Pnt3 &p) const override {
    return {TransferType::EXITED, 1, 1};
  }
  inline MajorantSample sampleMajorant(
    const MajorantSampleCtx &ctx, u8 channel, R1 U_t) const override {
    return MajorantSample::vacuum(ctx.t_max);
  }
};

/// @brief non-scattering medium
class NonScatteringMedium : public Medium {
  Attenuation sigma_a;
  Radiance    L_e;

public:
  NonScatteringMedium(R1 _ior, const Attenuation _sigma_a, const Radiance _L_e)
      : sigma_a(_sigma_a), L_e(_L_e) {
    ior = _ior;
  }

  inline Attenuation transmittance(const Ray &ray, R1 t_max, R1 U = 0) const override {
    return exp(-sigma_a * t_max);
  }
  TransferSample sampleTransfer(const Ray &ray, R1 t_max, u8 channel, R1 U_dist, R1 U_type,
    R1 U_equiangular, const Pnt3 &p) const override;
  MajorantSample sampleMajorant(
    const MajorantSampleCtx &ctx, u8 channel, R1 u_t) const override;
};

/// @brief spatially uniform medium
class HomogenousMedium : public Medium {
  Attenuation   sigma_a;
  Attenuation   sigma_s;
  Attenuation   sigma_t;
  Radiance      L_e;
  PhaseFunction pf;

public:
  HomogenousMedium(R1 _ior, const Attenuation &_sigma_a, const Attenuation &_sigma_s,
    const Radiance &_L_e, PhaseFunction _pf)
      : sigma_a(_sigma_a), sigma_s(_sigma_s), sigma_t(_sigma_a + _sigma_s), L_e(_L_e), pf(_pf) {
    ior      = _ior;
    scatters = true;
  }

  inline Attenuation transmittance(const Ray &ray, R1 t_max, R1 U = 0) const override {
    return exp(-sigma_t * t_max);
  }
  TransferSample sampleTransfer(const Ray &ray, R1 t_max, u8 channel, R1 U_dist, R1 U_type,
    R1 U_equiangular, const Pnt3 &p) const override;
  MajorantSample sampleMajorant(
    const MajorantSampleCtx &ctx, u8 channel, R1 U_t) const override;
};

/// @brief spatially varying medium
class HeterogeneousMedium : public Medium {
  std::unique_ptr<Tex3D<Attenuation>> sigma_a; ///< absorption coefficient volume texture
  std::unique_ptr<Tex3D<Attenuation>> sigma_s; ///< scattering coefficient volume texture
  PhaseFunction                       pf;      ///< homogenous scattering function

  /// @brief transform from texture space [0,1]^3 to object space, default [-1,1]^3
  Transform trans = translate(scale(R3(2)), R3(-1));

  /// @brief transforms an object-space point to [0,1]^3
  inline R3 pToUVW(const Pnt3 &p) const { return trans.inversePnt(p).decimal(); }

  std::unique_ptr<LUT3D<Attenuation, LUTMode::NEAREST>> maj_grid; ///< derived from sigma_a/s
  std::unique_ptr<LUT3D<Attenuation, LUTMode::NEAREST>> computeMajGrid(
    const N3 &res, R1 scale, u32 sub_steps);

  /// @brief returns the majorant info for a local-space ray
  /// @param ray texture-space ray with normalized direction vector
  MajorantInfo lookupMajorant(const Ray &ray) const;

public:
  HeterogeneousMedium(R1 _ior, std::unique_ptr<Tex3D<Attenuation>> _sigma_a,
    std::unique_ptr<Tex3D<Attenuation>> _sigma_s, PhaseFunction _pf,
    const N3 &maj_grid_res = N3(2), R1 maj_grid_scale = 1.1, u32 maj_grid_steps = 16)
      : sigma_a(std::move(_sigma_a)), sigma_s(std::move(_sigma_s)), pf(_pf) {
    ior      = _ior;
    scatters = true;
    maj_grid = computeMajGrid(maj_grid_res, maj_grid_scale, maj_grid_steps);
  }

  inline MediumInteraction sampleProperties(const Pnt3 &p) const {
    const R3          uvw = pToUVW(p);
    const Attenuation L_e = 0;
    return {L_e, sigma_a->eval(uvw), sigma_s->eval(uvw), pf};
  }

  Attenuation    transmittance(const Ray &ray, R1 t_max, R1 U) const override;
  MajorantSample sampleMajorant(
    const MajorantSampleCtx &ctx, u8 channel, R1 U_t) const override;

  /// @warning sampleTransfer should not be called from heterogeneous media
  inline TransferSample sampleTransfer(const Ray &ray, R1 t_max, u8 channel, R1 U_dist,
    R1 U_type, R1 U_eq, const Pnt3 &p) const override {
    assert(false && "heterogeneous medium does not support radiative transfer sampling");
    return {};
  }
};

// *********************************************************************************************
/// @section medium boundary structs

/// @brief boundary between media
struct MediumBoundary {
  ReqPtr<Medium> interior; ///< medium inside the boundary
  ReqPtr<Medium> exterior; ///< medium outside the boundary

  MediumBoundary(const Medium &_interior, const Medium &_exterior)
      : interior(_interior), exterior(_exterior) {}
};

/// @brief tracks which medium a ray should transition into/from at medium boundaries
struct MediumTracker {};

} // namespace eos
