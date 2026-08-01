// *********************************************************************************************
/// @file cameras.hpp
/// @version 0.5
/// @date 2026-08-01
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

/// @brief camera ray sample
struct CameraRaySample {
  Ray ray;          ///< world ray from pupil into world
  R1  weight = 1.0; ///< ray weighting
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

  constexpr virtual CameraRaySample sampleRay(const CameraSampleCtx &ctx) const = 0;
};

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
  inline CameraRaySample sampleRay(const CameraSampleCtx &ctx) const override {
    const R3 p_image    = projector * R3(dim * (ctx.uv_film - 0.5), -image_dist);
    R3       p_aperture = {0, 0, 0};
    if (aperture > 0) { // non-pinhole camera
      const R2 dp = sampleDiskUniform(aperture, ctx.U_lens);
      p_aperture += {dp, 0};
    }
    const Ray w_ray = transform.forward(Ray(p_aperture, p_image - p_aperture));
    return {Ray(w_ray.o, w_ray.u.normalized()), 1.0};
  }
};

} // namespace eos
