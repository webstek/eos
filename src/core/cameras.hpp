// *********************************************************************************************
/// @file cameras.hpp
/// @version 0.11
/// @date 2026-11-15
/// @author Kyle Webster
/// @brief Camera definitions
// **************************
#pragma once

#include "base/numeric.hpp"
#include "base/sampling.hpp"
#include "base/spatial.hpp"
#include "base/transform.hpp"

#include <cassert>

namespace eos {

/// @brief camera sample context
struct CameraSampleCtx {
  R2 uv_film;
  R2 U_lens;
};

/// @brief camera We sample context
struct CameraWeSampleCtx {
  Pnt3 p;
  R2   U_lens;
};

/// @brief camera ray sample
struct CameraRaySample {
  Ray   ray;          ///< world ray from pupil into world
  R1    weight = 1.0; ///< ray weighting
  R1    W_e0;         ///< lens importance
  R1    W_e1;         ///< direction importance
  R1    dPdA;         ///< area measure lens sampling pdf
  R1    dPdProjSig;   ///< projected solid angle measure direction sampling pdf
  Basis basis;        ///< tangent space
  Pnt3  p_lens;       ///< world-space point on lens
};

/// @brief camera importance sample
struct CameraWeSample {
  R1   We;      ///< importance
  R2   uv_film; ///< film uv of sample
  Vec3 u;       ///< direction from ctx point to lens
  R1   d;       ///< distance from p to p_lens
};

// *********************************************************************************************
/// @brief camera interface
/// @details
/// -z oriented camera
class Camera {
protected:
  Transform transform; ///< forward transform gives camera to world space
public:
  virtual ~Camera() = default;

  /// @brief samples the importance emitted from the camera to a point in the scene
  inline virtual Option<CameraWeSample> sampleWe(const CameraWeSampleCtx &ctx) const = 0;

  /// @brief sample a ray using sample ctx
  inline virtual CameraRaySample sampleRay(const CameraSampleCtx &ctx) const = 0;

  /// @brief generate a light sample ctx at lens parameterization uv
  inline virtual LightSampleCtx getLightSampleCtx(const Pnt3 &p_lens) const = 0;

  inline virtual R1 dPdA() const                   = 0;
  inline virtual R1 dPdProjSig(R1 cos_theta) const = 0;

  inline virtual R1 W_e0() const { return dPdA(); }
  inline virtual R1 W_e1(R1 cos_theta) const { return dPdProjSig(cos_theta); }
};

// *********************************************************************************************
/// @section camera implementations

/// @brief perspective camera
class PerspectiveCamera : public Camera {
  R2 dim;          ///< film world-space dimensions
  R1 image_dist;   ///< distance from aperture to image-plane
  R1 projector;    ///< ratio of focus distance to image distance
  R1 aperture = 0; ///< aperture radius

public:
  PerspectiveCamera(
    const Transform &T, R2 film_dim, R1 focal_len, R1 focus_dist, R1 f_stop = R1_SUP)
      : dim(film_dim) {
    transform = T;
    if (0 < f_stop && f_stop < R1_SUP) { aperture = 0.5 * focal_len / f_stop; }
    if (focus_dist <= focal_len) assert(false && "focus distance too close to camera");
    image_dist = focal_len * focus_dist / (focus_dist - focal_len);
    projector  = focus_dist / image_dist;
  }

  inline Option<CameraWeSample> sampleWe(const CameraWeSampleCtx &ctx) const override {
    const Pnt3 p      = transform.inversePnt(ctx.p);
    Pnt3       p_lens = {0, 0, 0};
    if (aperture > 0) { p_lens += {sampleDiskUniform(aperture, ctx.U_lens), 0}; }
    const Vec3 w_tot = p_lens - p;
    const R1   d     = w_tot.norm();
    const Vec3 w     = w_tot.normalized();

    // get point at image plane
    const R1 cosw = w.z;
    if (cosw <= 0) { return {}; }
    const Pnt3 p_img = p_lens / projector + (image_dist / cosw) * (-w);
    if (abs(p_img.x) >= dim.x * 0.5 || abs(p_img.y) >= dim.y * 0.5) { return {}; }
    const R2 uv_film = {(p_img.x / dim.x) + 0.5f, 0.5f - (p_img.y / dim.y)};
    // We = W_e0()*W_e1(cosw)*cosw / dPdA()
    return CameraWeSample{W_e1(cosw) * cosw, uv_film, transform.forwardVec(w), d};
  }

  inline CameraRaySample sampleRay(const CameraSampleCtx &ctx) const override {
    const R3 p_image    = projector * R3(dim * (ctx.uv_film - 0.5), -image_dist);
    R3       p_aperture = {0, 0, 0};
    if (aperture > 0) { // non-pinhole camera
      const R2 dp = sampleDiskUniform(aperture, ctx.U_lens);
      p_aperture += {dp, 0};
    }
    const Ray w_ray = transform.forward(Ray(p_aperture, (p_image - p_aperture).normalized()));
    const R1  p_A   = dPdA();
    const R1  p_dir = dPdProjSig(abs(w_ray.u % transform.z));
    // weight is W_e0*W_e1/p_A*p_dir = 1.0
    return {w_ray, 1.0, p_A, p_dir, p_A, p_dir, Basis(transform.x, transform.y, transform.z),
      transform.forwardPnt(p_aperture)};
  }

  inline LightSampleCtx getLightSampleCtx(const Pnt3 &p_lens) const override {
    return {transform.forwardPnt(p_lens), -transform.z, -transform.x, transform.y};
  }

  inline R1 dPdA() const override {
    return aperture > 0 ? 1.f / (PI * aperture * aperture) : 1.f;
  }
  inline R1 dPdProjSig(R1 cos_theta) const override {
    return image_dist * image_dist / (dim.x * dim.y * pow(cos_theta, 4));
  }
};

/// TODO: orthographic camera

} // namespace eos
