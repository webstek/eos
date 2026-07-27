// *********************************************************************************************
/// @file cameras.hpp
/// @version 0.3
/// @date 2026-07-27
/// @author Kyle Webster
/// @brief Camera definitions
// **************************
#pragma once

#include "base/numeric.hpp"
#include "base/sampling.hpp"
#include "base/spatial.hpp"
#include "base/transform.hpp"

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
/// @details
/// for example, a 35mm film camera using a 50mm lens at f/1.8 would have:
///  * f = 0.05 [m]
///  * dim = (0.036, 0.024) [m]
///  * aperture = 0.01389 [m]
class PerspectiveCamera : public Camera {
  R1 f;            ///< focal length
  R2 dim;          ///< film world-space dimensions
  R1 aperture = 0; ///< aperture radius
public:
  PerspectiveCamera(const Transform &T, R1 focal_dist, R2 film_dim, R1 f_stop = R1_SUP)
      : f(focal_dist), dim(film_dim) {
    transform = T;
    if (0 < f_stop && f_stop < R1_SUP) { aperture = 0.5 * f / f_stop; }
  }
  constexpr CameraRaySample sampleRay(const CameraSampleCtx &ctx) const override {
    const R3 p_film     = {dim * ctx.uv_film, 0};
    R3       p_aperture = {0, 0, f};
    if (aperture > 0) { // non-pinhole camera
      const R2 dp = sampleDiskUniform(aperture, ctx.U_lens);
      p_aperture += {dp, 0};
    }
    const Ray w_ray = transform.forward(Ray(p_film, p_film - p_aperture));
    return {w_ray.o, w_ray.u.normalized()};
  }
};

} // namespace eos
