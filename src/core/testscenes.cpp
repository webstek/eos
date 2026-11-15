// *********************************************************************************************
/// @file testscenes.cpp
/// @version 0.7
/// @date 2026-11-07
/// @author Kyle Webster
/// @brief Procedural test scene definitions
// *****************************************

#include "core/testscenes.hpp"

#include "core/aggregates.hpp"
#include "core/cameras.hpp"
#include "core/lights.hpp"
#include "core/materials.hpp"
#include "core/media.hpp"

#include <algorithm>
#include <type_traits>
#include <vector>

namespace eos {

namespace {
/// @brief heap-allocated constant texture, attenuation by default
template <typename T = Attenuation>
static std::unique_ptr<Tex2D<T>> constTex(const std::type_identity_t<T> &k) {
  return std::make_unique<ConstTex<T>>(k);
}
} // namespace

// *********************************************************************************************
/// @brief volume scattering test scene
std::unique_ptr<Scene> volumeTest() {
  std::unique_ptr<Scene> scene = std::make_unique<Scene>();

  // camera
  Pnt3 from         = {-0.45, -0.45, 0.1};
  Pnt3 to           = {0, -0.025, 0.23};
  R1   film_w       = 0.036;
  R1   aspect_ratio = 16.f / 9.f;
  R1   focal_length = 0.020;
  R1   focus_dist   = (to - from).norm();
  R1   f_stop       = 2.8;
  R2   film_dim     = {film_w, film_w / aspect_ratio};
  scene->camera     = std::make_unique<PerspectiveCamera>(
    look(from, to), film_dim, focal_length, focus_dist, f_stop);

  // media
  scene->media.emplace_back(std::make_unique<VacuumMedium>());
  Medium &vacuum = *scene->media[0].get();
  scene->media.emplace_back(std::make_unique<NonScatteringMedium>(1.52, R3(5, 0, 10), 0));
  Medium &green = *scene->media[1].get();
  scene->media.emplace_back(
    std::make_unique<HomogenousMedium>(1, R3(0.784, 0.769, 0.753), 3, 0, IsotropicPF()));
  Medium &fog = *scene->media[2].get();
  scene->media.emplace_back(
    std::make_unique<NonScatteringMedium>(1, 10, 30 * R3(0.4, 0.6, 0.9)));
  Medium &vol_light = *scene->media[3].get();

  // geometry
  scene->geometry.push_back(std::make_unique<ShapeGeometry>(std::make_unique<Sphere>()));
  Geometry *sphere = scene->geometry[0].get();
  scene->geometry.push_back(std::make_unique<ShapeGeometry>(std::make_unique<Cube>()));
  Geometry *cube = scene->geometry[1].get();

  // primitives
  scene->primitives.emplace_back(cube, MediumBoundary(fog, vacuum));
  scene->primitives.emplace_back(sphere, MediumBoundary(green, fog));
  scene->primitives.emplace_back(sphere, MediumBoundary(vol_light, fog));

  // instances
  scene->instances.emplace_back( // fog
    scene->primitives[0], translate(scale({0.4}), {0, 0, 0}));
  scene->instances.emplace_back( // green sphere
    scene->primitives[1], translate(scale({0.1}), {0, 0.1, 0.1}));
  scene->instances.emplace_back( // vol_light
    scene->primitives[2], translate(scale({0.1}), {0.3, 0.2, 0.1}));

  // aggregates
  scene->aggregates.emplace_back(std::make_unique<GroupAggregate>(scene->instances));

  // lights
  scene->lights.emplace_back(std::make_unique<BackgroundLight>(5, 0.4));
  scene->lights.emplace_back(std::make_unique<PointLight>(R3(0.2, -0.25, 0.5), Radiance(2)));

  return scene;
}

// *********************************************************************************************
/// @brief surface-only cornell box: mirror/diffuse/glass spheres, ceiling area light
std::unique_ptr<Scene> cornellBox() {
  std::unique_ptr<Scene> scene = std::make_unique<Scene>();

  // straight-on view down +y (matches cornellFog)
  Pnt3 from         = {0, -1.3, 0.7};
  Pnt3 to           = {0, 0.45, 0.4};
  R1   film_w       = 0.036;
  R1   aspect_ratio = 16.f / 9;
  R1   focal_length = 0.036;
  R1   focus_dist   = (to - from).norm();
  R1   f_stop       = 4;
  R2   film_dim     = {film_w, film_w / aspect_ratio};

  // camera
  scene->camera = std::make_unique<PerspectiveCamera>(
    look(from, to), film_dim, focal_length, focus_dist, f_stop);

  // media (vacuum, non-scattering glass, and a scattering cloud)
  scene->media.emplace_back(std::make_unique<VacuumMedium>());
  scene->media.emplace_back(std::make_unique<NonScatteringMedium>(1.52, R3(6, 4, 0.5), 0));
  scene->media.emplace_back( // scattering cloud
    std::make_unique<HomogenousMedium>(1, 0.01, 12, 0, IsotropicPF()));
  scene->media.emplace_back(
    std::make_unique<HomogenousMedium>(1.3, 0, R3(6, 1, 4), 0, IsotropicPF()));
  Medium &vacuum      = *scene->media[0].get();
  Medium &glass       = *scene->media[1].get();
  Medium &cloud       = *scene->media[2].get();
  Medium &translucent = *scene->media[3].get();

  // geometry
  scene->geometry.push_back(std::make_unique<ShapeGeometry>(std::make_unique<Sphere>()));
  scene->geometry.push_back(std::make_unique<ShapeGeometry>(std::make_unique<Plane>()));

  // materials
  const R3 white = 1.0;
  scene->materials.emplace_back(
    std::make_unique<Lambertian>(constTex(R3(0.73, 0.73, 0.73)))); // white
  scene->materials.emplace_back(
    std::make_unique<Lambertian>(constTex(R3(0.65, 0.05, 0.05)))); // red
  scene->materials.emplace_back(
    std::make_unique<Lambertian>(constTex(R3(0.12, 0.45, 0.15))));                   // green
  scene->materials.emplace_back(std::make_unique<DeltaReflection>(constTex(white))); // mirror
  scene->materials.emplace_back(std::make_unique<DeltaDielectric>());                // glass
  scene->materials.emplace_back(std::make_unique<Lambertian>(constTex(R3(0))));      // light

  // area light (bound to its plane instance below)
  scene->lights.emplace_back(std::make_unique<AreaLight>(Radiance(6), true));
  AreaLight *light = static_cast<AreaLight *>(scene->lights.back().get());

  // primitives
  scene->primitives.emplace_back(scene->geometry[1].get(), MediumBoundary(vacuum, vacuum),
    Surface(scene->materials[0].get(), nullptr)); // white wall
  scene->primitives.emplace_back(scene->geometry[1].get(), MediumBoundary(vacuum, vacuum),
    Surface(scene->materials[1].get(), nullptr)); // red wall
  scene->primitives.emplace_back(scene->geometry[1].get(), MediumBoundary(vacuum, vacuum),
    Surface(scene->materials[2].get(), nullptr)); // green wall
  scene->primitives.emplace_back(scene->geometry[0].get(), MediumBoundary(vacuum, vacuum),
    Surface(scene->materials[2].get(), nullptr)); // diffuse sphere
  scene->primitives.emplace_back(scene->geometry[0].get(), MediumBoundary(vacuum, vacuum),
    Surface(scene->materials[3].get(), nullptr)); // mirror sphere
  scene->primitives.emplace_back(scene->geometry[0].get(), MediumBoundary(glass, vacuum),
    Surface(scene->materials[4].get(), nullptr)); // glass sphere
  scene->primitives.emplace_back(scene->geometry[1].get(), MediumBoundary(vacuum, vacuum),
    Surface(scene->materials[5].get(), light)); // ceiling area light
  scene->primitives.emplace_back(
    scene->geometry[0].get(), MediumBoundary(cloud, vacuum)); // scattering sphere, no surface
  scene->primitives.emplace_back(scene->geometry[0].get(), MediumBoundary(translucent, vacuum),
    Surface(scene->materials[4].get(), nullptr)); // scattering sphere, glass surface

  // box dimensions: half-width (x), half-length (y), height (z)
  const R1 wx = 0.7f;
  const R1 wy = 2.0f;
  const R1 wz = 1.20f;

  // y-offset of the objects from the y-axis
  const R1 yoff = 0.9f;

  // instances
  scene->instances.emplace_back( // bottom plane
    scene->primitives[0], translate(scale({wx, wy, 1}), {0, 0, 0}));
  scene->instances.emplace_back( // top plane
    scene->primitives[0], translate(rotate(scale({wx, wy, 1}), {1, 0, 0}, 0), {0, 0, wz}));
  scene->instances.emplace_back( // back wall
    scene->primitives[0],
    translate(rotate(scale({wx, wz / 2, 1}), {1, 0, 0}, PI_2), {0, wy, wz / 2}));
  scene->instances.emplace_back( // front wall (behind camera)
    scene->primitives[0],
    translate(rotate(scale({wx, wz / 2, 1}), {1, 0, 0}, PI_2), {0, -wy, wz / 2}));
  scene->instances.emplace_back( // left wall (red)
    scene->primitives[1],
    translate(rotate(scale({wz / 2, wy, 1}), {0, 1, 0}, PI_2), {-wx, 0, wz / 2}));
  scene->instances.emplace_back( // right wall (green)
    scene->primitives[2],
    translate(rotate(scale({wz / 2, wy, 1}), {0, 1, 0}, PI_2), {wx, 0, wz / 2}));
  scene->instances.emplace_back( // diffuse sphere
    scene->primitives[3], translate(scale({0.22}), {-0.4, 0.5f + yoff, 0.202}));
  scene->instances.emplace_back( // mirror sphere
    scene->primitives[4], translate(scale({0.22}), {0.4, 0.5f + yoff, 0.202}));
  scene->instances.emplace_back( // glass sphere
    scene->primitives[5], translate(scale({0.2}), {0.0, 0.1f + yoff, 0.202}));
  scene->instances.emplace_back( // scattering sphere (no surface)
    scene->primitives[7], translate(scale({0.2}), {-0.36, -0.35f + yoff, 0.202}));
  scene->instances.emplace_back( // scattering sphere (glass surface)
    scene->primitives[8], translate(scale({0.2}), {0.38, -0.4f + yoff, 0.202}));
  scene->instances.emplace_back( // ceiling area light (medium plane just below ceiling)
    scene->primitives[6], translate(rotate(scale({0.2f * wx, 0.2f * wy, 1}), {0, 1, 0}, PI),
                            {0, 0.2f + yoff, wz - 0.002f}));

  // aggregates
  scene->aggregates.emplace_back(std::make_unique<GroupAggregate>(scene->instances));

  return scene;
}

// *********************************************************************************************
/// @brief traditional cornell box: two prisms, absorbing glass sphere, interior fog
std::unique_ptr<Scene> cornellFog() {
  std::unique_ptr<Scene> scene = std::make_unique<Scene>();

  // straight-on view down +y with a longer focal length
  Pnt3 from         = {0, -1.8, 0.4};
  Pnt3 to           = {0, 0.45, 0.5};
  R1   film_w       = 0.036;
  R1   aspect_ratio = 16.f / 9;
  R1   focal_length = 0.036;
  R1   focus_dist   = (to - from).norm();
  R1   f_stop       = 4;
  R2   film_dim     = {film_w, film_w / aspect_ratio};

  // camera
  scene->camera = std::make_unique<PerspectiveCamera>(
    look(from, to), film_dim, focal_length, focus_dist, f_stop);

  // media
  scene->media.emplace_back(std::make_unique<VacuumMedium>());
  scene->media.emplace_back(
    std::make_unique<NonScatteringMedium>(1.52, R3(6, 4, 0.5), 0)); // bluish absorbing glass
  scene->media.emplace_back(
    std::make_unique<HomogenousMedium>(1, 0.2, 0.3, 0, IsotropicPF())); // interior fog
  Medium &vacuum = *scene->media[0].get();
  Medium &glass  = *scene->media[1].get();
  Medium &fog    = *scene->media[2].get();

  // geometry
  scene->geometry.push_back(std::make_unique<ShapeGeometry>(std::make_unique<Sphere>()));
  scene->geometry.push_back(std::make_unique<ShapeGeometry>(std::make_unique<Plane>()));
  scene->geometry.push_back(std::make_unique<ShapeGeometry>(std::make_unique<Cube>()));

  // materials
  const R3 white = 1.0;
  scene->materials.emplace_back(
    std::make_unique<Lambertian>(constTex(R3(0.73, 0.73, 0.73)))); // white
  scene->materials.emplace_back(
    std::make_unique<Lambertian>(constTex(R3(0.65, 0.05, 0.05)))); // red
  scene->materials.emplace_back(
    std::make_unique<Lambertian>(constTex(R3(0.12, 0.45, 0.15))));                   // green
  scene->materials.emplace_back(std::make_unique<DeltaReflection>(constTex(white))); // mirror
  scene->materials.emplace_back(std::make_unique<DeltaDielectric>());                // glass

  // primitives
  scene->primitives.emplace_back(scene->geometry[1].get(), MediumBoundary(fog, fog),
    Surface(scene->materials[0].get(), nullptr)); // white wall
  scene->primitives.emplace_back(scene->geometry[1].get(), MediumBoundary(fog, fog),
    Surface(scene->materials[1].get(), nullptr)); // red wall
  scene->primitives.emplace_back(scene->geometry[1].get(), MediumBoundary(fog, fog),
    Surface(scene->materials[2].get(), nullptr)); // green wall
  scene->primitives.emplace_back(scene->geometry[2].get(), MediumBoundary(vacuum, fog),
    Surface(scene->materials[0].get(), nullptr)); // diffuse prism
  scene->primitives.emplace_back(scene->geometry[2].get(), MediumBoundary(glass, fog),
    Surface(scene->materials[4].get(), nullptr)); // glass prism
  scene->primitives.emplace_back(scene->geometry[0].get(), MediumBoundary(vacuum, fog),
    Surface(scene->materials[3].get(), nullptr)); // mirror sphere
  scene->primitives.emplace_back(scene->geometry[2].get(), MediumBoundary(fog, vacuum)); // fog

  // box dimensions: half-width (x), half-length (y), height (z)
  const R1 wx = 0.7f;
  const R1 wy = 2.0f;
  const R1 wz = 1.20f;

  // y-offset of the prisms and sphere from the y-axis
  const R1 yoff = 0.9f;

  // instances
  scene->instances.emplace_back( // bottom plane
    scene->primitives[0], translate(scale({wx, wy, 1}), {0, 0, 0}));
  scene->instances.emplace_back( // top plane
    scene->primitives[0], translate(rotate(scale({wx, wy, 1}), {1, 0, 0}, 0), {0, 0, wz}));
  scene->instances.emplace_back( // back wall
    scene->primitives[0],
    translate(rotate(scale({wx, wz / 2, 1}), {1, 0, 0}, PI_2), {0, wy, wz / 2}));
  scene->instances.emplace_back( // front wall (behind camera)
    scene->primitives[0],
    translate(rotate(scale({wx, wz / 2, 1}), {1, 0, 0}, PI_2), {0, -wy, wz / 2}));
  scene->instances.emplace_back( // left wall (red)
    scene->primitives[1],
    translate(rotate(scale({wz / 2, wy, 1}), {0, 1, 0}, PI_2), {-wx, 0, wz / 2}));
  scene->instances.emplace_back( // right wall (green)
    scene->primitives[2],
    translate(rotate(scale({wz / 2, wy, 1}), {0, 1, 0}, PI_2), {wx, 0, wz / 2}));
  scene->instances.emplace_back( // diffuse prism (tall)
    scene->primitives[3],
    translate(rotate(scale({0.16, 0.16, 0.4}), {0, 0, 1}, 0.4), {-0.26, 0.22f + yoff, 0.4}));
  scene->instances.emplace_back( // glass prism (short)
    scene->primitives[4], translate(rotate(scale({0.11, 0.11, 0.11}), {0, 0, 1}, -PI / 6),
                            {-0.1, -0.45f + yoff, 0.112}));
  scene->instances.emplace_back( // mirror sphere
    scene->primitives[5], translate(scale({0.24}), {0.26, -0.08f + yoff, 0.24}));
  scene->instances.emplace_back( // interior fog
    scene->primitives[6],
    translate(scale({wx + 0.05f, wy + 0.05f, wz / 2 + 0.05f}), {0, 0, wz / 2}));

  // aggregates
  scene->aggregates.emplace_back(std::make_unique<GroupAggregate>(scene->instances));

  // lights
  scene->lights.emplace_back(
    std::make_unique<PointLight>(R3(0, 0.3f + yoff, wz - 0.16f), Radiance(2)));

  return scene;
}

// *********************************************************************************************
/// @brief volumetric caustic: a dielectric sphere focuses a tiny bright light into a fog-filled
/// cornell box, adapted from
std::unique_ptr<Scene> volumeCaustic() {
  std::unique_ptr<Scene> scene = std::make_unique<Scene>();

  // camera: at (0,1,7) looking toward the box center (0,1,0), 19 deg horizontal fov
  const Pnt3 from         = {0, 1, 7};
  const Pnt3 to           = {0, 1, 0};
  const Vec3 up           = {0, 1, 0};
  const R1   fov          = 19.f * PI / 180;
  const R1   film_w       = 0.036f;
  const R1   focal_length = 0.5f * film_w * cos(0.5f * fov) / sin(0.5f * fov);
  const R1   focus_dist   = (to - from).norm();
  const R2   film_dim     = {film_w, film_w}; // square 1024x1024 film
  scene->camera =
    std::make_unique<PerspectiveCamera>(look(from, to, up), film_dim, focal_length, focus_dist);

  // media
  scene->media.emplace_back(std::make_unique<VacuumMedium>());
  scene->media.emplace_back(std::make_unique<NonScatteringMedium>(1.5, 0, 0)); // clear glass
  scene->media.emplace_back(
    std::make_unique<HomogenousMedium>(1, 0, 0.5, 0, IsotropicPF())); // scattering fog
  Medium &vacuum = *scene->media[0].get();
  Medium &glass  = *scene->media[1].get();
  Medium &fog    = *scene->media[2].get();

  // geometry
  scene->geometry.push_back(std::make_unique<ShapeGeometry>(std::make_unique<Sphere>()));
  scene->geometry.push_back(std::make_unique<ShapeGeometry>(std::make_unique<Plane>()));
  scene->geometry.push_back(std::make_unique<ShapeGeometry>(std::make_unique<Cube>()));

  // materials
  scene->materials.emplace_back(
    std::make_unique<Lambertian>(constTex(R3(0.725, 0.71, 0.68)))); // white
  scene->materials.emplace_back(
    std::make_unique<Lambertian>(constTex(R3(0.63, 0.065, 0.05)))); // red
  scene->materials.emplace_back(
    std::make_unique<Lambertian>(constTex(R3(0.14, 0.45, 0.091))));             // green
  scene->materials.emplace_back(std::make_unique<DeltaDielectric>());           // glass
  scene->materials.emplace_back(std::make_unique<Lambertian>(constTex(R3(0)))); // light

  // lights: tiny bright area light near the ceiling
  // scene->lights.emplace_back(
  //   std::make_unique<PointLight>(R3(0, 1.98, -0.03), R3(2.7, 1.91, 0.64)));
  scene->lights.emplace_back(std::make_unique<AreaLight>(R3(541127, 381972, 127324), true));
  AreaLight *light = static_cast<AreaLight *>(scene->lights.back().get());

  // primitives (all wall/light surfaces sit inside the fog)
  scene->primitives.emplace_back(scene->geometry[1].get(), MediumBoundary(fog, fog),
    Surface(scene->materials[0].get(), nullptr)); // white wall
  scene->primitives.emplace_back(scene->geometry[1].get(), MediumBoundary(fog, fog),
    Surface(scene->materials[1].get(), nullptr)); // red wall
  scene->primitives.emplace_back(scene->geometry[1].get(), MediumBoundary(fog, fog),
    Surface(scene->materials[2].get(), nullptr)); // green wall
  scene->primitives.emplace_back(scene->geometry[0].get(), MediumBoundary(glass, fog),
    Surface(scene->materials[3].get(), nullptr)); // dielectric sphere
  scene->primitives.emplace_back(scene->geometry[1].get(), MediumBoundary(fog, fog),
    Surface(scene->materials[4].get(), light)); // area light
  scene->primitives.emplace_back(scene->geometry[2].get(), MediumBoundary(fog, vacuum)); // fog

  // instances: cornell box spanning x[-1,1], y[0,2], z[-1,1]
  scene->instances.emplace_back( // floor (y = 0, normal +y)
    scene->primitives[0], translate(rotate(scale({1, 1, 1}), {1, 0, 0}, -PI_2), {0, 0, 0}));
  scene->instances.emplace_back( // ceiling (y = 2, normal -y)
    scene->primitives[0], translate(rotate(scale({1, 1, 1}), {1, 0, 0}, PI_2), {0, 2, 0}));
  scene->instances.emplace_back( // back wall (z = -1, normal +z)
    scene->primitives[0], translate(scale({1, 1, 1}), {0, 1, -1}));
  scene->instances.emplace_back( // left wall (x = -1, red, normal +x)
    scene->primitives[1], translate(rotate(scale({1, 1, 1}), {0, 1, 0}, PI_2), {-1, 1, 0}));
  scene->instances.emplace_back( // right wall (x = 1, green, normal -x)
    scene->primitives[2], translate(rotate(scale({1, 1, 1}), {0, 1, 0}, -PI_2), {1, 1, 0}));
  scene->instances.emplace_back( // dielectric sphere
    scene->primitives[3], translate(scale({0.3}), {-0.22827, 1.2, 0.152505}));
  scene->instances.emplace_back( // area light (y = 1.98, normal -y, tiny)
    scene->primitives[4],
    translate(rotate(scale({0.0025, 0.002, 1}), {1, 0, 0}, PI_2), {-0.005, 1.98, -0.03}));
  scene->instances.emplace_back( // fog volume: cube [-2.5, 2.5]^3
    scene->primitives[5], scale({2.5}));

  // aggregates
  scene->aggregates.emplace_back(std::make_unique<GroupAggregate>(scene->instances));

  return scene;
}

// *********************************************************************************************
/// @brief volumeCaustic variant with a dielectric teapot mesh in place of the glass sphere
std::unique_ptr<Scene> teapotCaustic() {
  std::unique_ptr<Scene> scene = std::make_unique<Scene>();

  // camera: at (0,1,7) looking toward the box center (0,1,0), 19 deg horizontal fov
  const Pnt3 from         = {0, 1, 7};
  const Pnt3 to           = {0, 1, 0};
  const Vec3 up           = {0, 1, 0};
  const R1   fov          = 19.f * PI / 180;
  const R1   film_w       = 0.036f;
  const R1   focal_length = 0.5f * film_w * cos(0.5f * fov) / sin(0.5f * fov);
  const R1   focus_dist   = (to - from).norm();
  const R2   film_dim     = {film_w, film_w}; // square 1024x1024 film
  scene->camera =
    std::make_unique<PerspectiveCamera>(look(from, to, up), film_dim, focal_length, focus_dist);

  // media
  scene->media.emplace_back(std::make_unique<VacuumMedium>());
  scene->media.emplace_back(std::make_unique<NonScatteringMedium>(1.5, 0, 0)); // clear glass
  scene->media.emplace_back(
    std::make_unique<HomogenousMedium>(1, 0, 0.5, 0, IsotropicPF())); // scattering fog
  Medium &vacuum = *scene->media[0].get();
  Medium &glass  = *scene->media[1].get();
  Medium &fog    = *scene->media[2].get();

  // geometry
  scene->geometry.push_back(
    std::make_unique<MeshGeometry>(std::make_unique<TriMesh>("assets/teapot_solid_res96.obj")));
  scene->geometry.push_back(std::make_unique<ShapeGeometry>(std::make_unique<Plane>()));
  scene->geometry.push_back(std::make_unique<ShapeGeometry>(std::make_unique<Cube>()));

  // materials
  scene->materials.emplace_back(
    std::make_unique<Lambertian>(constTex(R3(0.725, 0.71, 0.68)))); // white
  scene->materials.emplace_back(
    std::make_unique<Lambertian>(constTex(R3(0.63, 0.065, 0.05)))); // red
  scene->materials.emplace_back(
    std::make_unique<Lambertian>(constTex(R3(0.14, 0.45, 0.091))));             // green
  scene->materials.emplace_back(std::make_unique<DeltaDielectric>());           // glass
  scene->materials.emplace_back(std::make_unique<Lambertian>(constTex(R3(0)))); // light

  // lights: tiny bright area light near the ceiling
  scene->lights.emplace_back(std::make_unique<AreaLight>(R3(541127, 381972, 127324), true));
  AreaLight *light = static_cast<AreaLight *>(scene->lights.back().get());

  // primitives (all wall/light surfaces sit inside the fog)
  scene->primitives.emplace_back(scene->geometry[1].get(), MediumBoundary(fog, fog),
    Surface(scene->materials[0].get(), nullptr)); // white wall
  scene->primitives.emplace_back(scene->geometry[1].get(), MediumBoundary(fog, fog),
    Surface(scene->materials[1].get(), nullptr)); // red wall
  scene->primitives.emplace_back(scene->geometry[1].get(), MediumBoundary(fog, fog),
    Surface(scene->materials[2].get(), nullptr)); // green wall
  scene->primitives.emplace_back(scene->geometry[0].get(), MediumBoundary(glass, fog),
    Surface(scene->materials[3].get(), nullptr)); // dielectric teapot
  scene->primitives.emplace_back(scene->geometry[1].get(), MediumBoundary(fog, fog),
    Surface(scene->materials[4].get(), light)); // area light
  scene->primitives.emplace_back(scene->geometry[2].get(), MediumBoundary(fog, vacuum)); // fog

  // instances: cornell box spanning x[-1,1], y[0,2], z[-1,1]
  scene->instances.emplace_back( // floor (y = 0, normal +y)
    scene->primitives[0], translate(rotate(scale({1, 1, 1}), {1, 0, 0}, -PI_2), {0, 0, 0}));
  scene->instances.emplace_back( // ceiling (y = 2, normal -y)
    scene->primitives[0], translate(rotate(scale({1, 1, 1}), {1, 0, 0}, PI_2), {0, 2, 0}));
  scene->instances.emplace_back( // back wall (z = -1, normal +z)
    scene->primitives[0], translate(scale({1, 1, 1}), {0, 1, -1}));
  scene->instances.emplace_back( // left wall (x = -1, red, normal +x)
    scene->primitives[1], translate(rotate(scale({1, 1, 1}), {0, 1, 0}, PI_2), {-1, 1, 0}));
  scene->instances.emplace_back( // right wall (x = 1, green, normal -x)
    scene->primitives[2], translate(rotate(scale({1, 1, 1}), {0, 1, 0}, -PI_2), {1, 1, 0}));
  scene->instances.emplace_back( // dielectric teapot (z-up mesh rotated to y-up, ~0.64 wide)
    scene->primitives[3],
    translate(rotate(scale({0.2}), {1, 0, 0}, -PI_2), {-0.22827, 0.75, 0.152505}));
  scene->instances.emplace_back( // area light (y = 1.98, normal -y, tiny)
    scene->primitives[4],
    translate(rotate(scale({0.0025, 0.002, 1}), {1, 0, 0}, PI_2), {-0.005, 1.98, -0.03}));
  scene->instances.emplace_back( // fog volume: cube [-2.5, 2.5]^3
    scene->primitives[5], scale({2.5}));

  // aggregates
  scene->aggregates.emplace_back(std::make_unique<GroupAggregate>(scene->instances));

  return scene;
}

// *********************************************************************************************
/// @brief cornell-style box with reflective/refractive/diffuse spheres and a point light
/// @details ported from an xml scene description; blinn materials are approximated with
/// Lambertian/DeltaReflection/DeltaDielectric since no blinn material is implemented
std::unique_ptr<Scene> sphereTrio() {
  std::unique_ptr<Scene> scene = std::make_unique<Scene>();

  // camera: straight-on view down +y, 30 degree vertical fov
  const Pnt3 from         = {0, -60, 12};
  const Pnt3 to           = {0, 0, 12};
  const R1   fov          = 30.f * PI / 180;
  const R1   film_w       = 0.036f;
  const R1   aspect_ratio = 1280.f / 720.f;
  const R1   film_h       = film_w / aspect_ratio;
  const R1   focal_length = 0.5f * film_h / tan(0.5f * fov);
  const R1   focus_dist   = (to - from).norm();
  const R2   film_dim     = {film_w, film_h};
  scene->camera =
    std::make_unique<PerspectiveCamera>(look(from, to), film_dim, focal_length, focus_dist);

  // media
  scene->media.emplace_back(std::make_unique<VacuumMedium>());
  scene->media.emplace_back(std::make_unique<NonScatteringMedium>(1.52, 0, 0)); // clear glass
  Medium &vacuum = *scene->media[0].get();
  Medium &glass  = *scene->media[1].get();

  // geometry
  scene->geometry.push_back(std::make_unique<ShapeGeometry>(std::make_unique<Plane>()));
  scene->geometry.push_back(std::make_unique<ShapeGeometry>(std::make_unique<Sphere>()));

  // materials (blinn materials approximated: pure diffuse -> Lambertian, mirror ->
  // DeltaReflection, dielectric -> DeltaDielectric)
  scene->materials.emplace_back(
    std::make_unique<Lambertian>(constTex(R3(0.7, 0.7, 0.7)))); // wall
  scene->materials.emplace_back(
    std::make_unique<Lambertian>(constTex(R3(0.7, 0.14, 0.14)))); // wallRed
  scene->materials.emplace_back(
    std::make_unique<Lambertian>(constTex(R3(0.14, 0.7, 0.14)))); // wallGreen
  scene->materials.emplace_back(
    std::make_unique<DeltaReflection>(constTex(R3(0.9))));                        // reflective
  scene->materials.emplace_back(std::make_unique<DeltaDielectric>());             // refractive
  scene->materials.emplace_back(std::make_unique<Lambertian>(constTex(R3(0.7)))); // smooth
  scene->materials.emplace_back(std::make_unique<Lambertian>(constTex(R3(0))));   // light

  // spherical area light: radiance chosen so a Lambertian sphere of radius 1 has an intensity
  // of 500 (a uniformly-emitting sphere is seen from afar as a disk of radiance L_e, so its
  // intensity is L_e * PI * r^2)
  const R1 light_radius = 1;
  scene->lights.emplace_back(
    std::make_unique<AreaLight>(Radiance(500 / (PI * light_radius * light_radius)), false));
  AreaLight *light = static_cast<AreaLight *>(scene->lights.back().get());

  // primitives
  scene->primitives.emplace_back(scene->geometry[0].get(), MediumBoundary(vacuum, vacuum),
    Surface(scene->materials[0].get(), nullptr)); // wall (bottom/top/back)
  scene->primitives.emplace_back(scene->geometry[0].get(), MediumBoundary(vacuum, vacuum),
    Surface(scene->materials[1].get(), nullptr)); // wallRed (left)
  scene->primitives.emplace_back(scene->geometry[0].get(), MediumBoundary(vacuum, vacuum),
    Surface(scene->materials[2].get(), nullptr)); // wallGreen (right)
  scene->primitives.emplace_back(scene->geometry[1].get(), MediumBoundary(vacuum, vacuum),
    Surface(scene->materials[3].get(), nullptr)); // reflective sphere
  scene->primitives.emplace_back(scene->geometry[1].get(), MediumBoundary(glass, vacuum),
    Surface(scene->materials[4].get(), nullptr)); // refractive sphere
  scene->primitives.emplace_back(scene->geometry[1].get(), MediumBoundary(vacuum, vacuum),
    Surface(scene->materials[5].get(), nullptr)); // smooth sphere
  scene->primitives.emplace_back(scene->geometry[1].get(), MediumBoundary(vacuum, vacuum),
    Surface(scene->materials[6].get(), light)); // spherical area light

  // box dimensions: half-width (x), half-length (y), height (z)
  const R1 wx = 15;
  const R1 wy = 20;
  const R1 wz = 24;
  const R1 ws = 32; // wall plane half-extent

  // instances (box group is offset by z=12 in the source scene)
  scene->instances.emplace_back( // bottom wall
    scene->primitives[0], translate(scale({ws, ws, 1}), {0, 0, 0}));
  scene->instances.emplace_back( // top wall
    scene->primitives[0], translate(rotate(scale({ws, ws, 1}), {1, 0, 0}, PI), {0, 0, wz}));
  scene->instances.emplace_back( // back wall
    scene->primitives[0],
    translate(rotate(scale({ws, ws, 1}), {1, 0, 0}, PI_2), {0, wy, wz / 2}));
  scene->instances.emplace_back( // left wall (red)
    scene->primitives[1],
    translate(rotate(scale({ws, ws, 1}), {0, 1, 0}, PI_2), {-wx, 0, wz / 2}));
  scene->instances.emplace_back( // right wall (green)
    scene->primitives[2],
    translate(rotate(scale({ws, ws, 1}), {0, 1, 0}, -PI_2), {wx, 0, wz / 2}));
  scene->instances.emplace_back( // reflective sphere
    scene->primitives[3], translate(scale({6}), {0, 4, 6}));
  scene->instances.emplace_back( // refractive sphere
    scene->primitives[4], translate(scale({5}), {9, -3, 5}));
  scene->instances.emplace_back( // smooth sphere
    scene->primitives[5], translate(scale({5}), {-9, -3, 5}));
  scene->instances.emplace_back( // spherical area light
    scene->primitives[6], translate(scale({light_radius}), {0, 0, 18}));

  // aggregates
  scene->aggregates.emplace_back(std::make_unique<GroupAggregate>(scene->instances));

  return scene;
}

// *********************************************************************************************
/// @brief sphereTrio variant with a red diffuse teapot mesh in place of the large sphere
std::unique_ptr<Scene> teapot() {
  std::unique_ptr<Scene> scene = std::make_unique<Scene>();

  // camera: straight-on view down +y, 30 degree vertical fov
  const Pnt3 from         = {0, -60, 12};
  const Pnt3 to           = {0, 0, 12};
  const R1   fov          = 30.f * PI / 180;
  const R1   film_w       = 0.036f;
  const R1   aspect_ratio = 1280.f / 720.f;
  const R1   film_h       = film_w / aspect_ratio;
  const R1   focal_length = 0.5f * film_h / tan(0.5f * fov);
  const R1   focus_dist   = (to - from).norm();
  const R2   film_dim     = {film_w, film_h};
  scene->camera =
    std::make_unique<PerspectiveCamera>(look(from, to), film_dim, focal_length, focus_dist);

  // media
  scene->media.emplace_back(std::make_unique<VacuumMedium>());
  scene->media.emplace_back(std::make_unique<NonScatteringMedium>(1.52, 0, 0)); // clear glass
  Medium &vacuum = *scene->media[0].get();
  Medium &glass  = *scene->media[1].get();

  // geometry
  scene->geometry.push_back(std::make_unique<ShapeGeometry>(std::make_unique<Plane>()));
  scene->geometry.push_back(std::make_unique<ShapeGeometry>(std::make_unique<Sphere>()));
  scene->geometry.push_back(
    std::make_unique<MeshGeometry>(std::make_unique<TriMesh>("assets/teapot_solid_res96.obj")));

  // materials
  scene->materials.emplace_back(
    std::make_unique<Lambertian>(constTex(R3(0.7, 0.7, 0.7)))); // wall
  scene->materials.emplace_back(
    std::make_unique<Lambertian>(constTex(R3(0.7, 0.14, 0.14)))); // wallRed
  scene->materials.emplace_back(
    std::make_unique<Lambertian>(constTex(R3(0.14, 0.7, 0.14)))); // wallGreen
  scene->materials.emplace_back(
    std::make_unique<Dielectric>(constTex<R2>(R2(0.001, 0.001))));                // teapot
  scene->materials.emplace_back(std::make_unique<DeltaDielectric>());             // refractive
  scene->materials.emplace_back(std::make_unique<Lambertian>(constTex(R3(0.7)))); // smooth
  scene->materials.emplace_back(std::make_unique<Lambertian>(constTex(R3(0))));   // light

  // spherical area light (see sphereTrio)
  const R1 light_radius = 1;
  scene->lights.emplace_back(
    std::make_unique<AreaLight>(Radiance(500 / (PI * light_radius * light_radius)), false));
  AreaLight *light = static_cast<AreaLight *>(scene->lights.back().get());

  // primitives
  scene->primitives.emplace_back(scene->geometry[0].get(), MediumBoundary(vacuum, vacuum),
    Surface(scene->materials[0].get(), nullptr)); // wall (bottom/top/back)
  scene->primitives.emplace_back(scene->geometry[0].get(), MediumBoundary(vacuum, vacuum),
    Surface(scene->materials[1].get(), nullptr)); // wallRed (left)
  scene->primitives.emplace_back(scene->geometry[0].get(), MediumBoundary(vacuum, vacuum),
    Surface(scene->materials[2].get(), nullptr)); // wallGreen (right)
  scene->primitives.emplace_back(scene->geometry[2].get(), MediumBoundary(glass, vacuum),
    Surface(scene->materials[3].get(), nullptr)); // teapot
  // scene->primitives.emplace_back(scene->geometry[1].get(), MediumBoundary(glass, vacuum),
  //   Surface(scene->materials[4].get(), nullptr)); // refractive sphere
  // scene->primitives.emplace_back(scene->geometry[1].get(), MediumBoundary(vacuum, vacuum),
  //   Surface(scene->materials[5].get(), nullptr)); // smooth sphere
  scene->primitives.emplace_back(scene->geometry[1].get(), MediumBoundary(vacuum, vacuum),
    Surface(scene->materials[6].get(), light)); // spherical area light

  // box dimensions: half-width (x), half-length (y), height (z)
  const R1 wx = 15;
  const R1 wy = 20;
  const R1 wz = 24;
  const R1 ws = 32; // wall plane half-extent

  // instances
  scene->instances.emplace_back( // bottom wall
    scene->primitives[0], translate(scale({ws, ws, 1}), {0, 0, 0}));
  scene->instances.emplace_back( // top wall
    scene->primitives[0], translate(rotate(scale({ws, ws, 1}), {1, 0, 0}, PI), {0, 0, wz}));
  scene->instances.emplace_back( // back wall
    scene->primitives[0],
    translate(rotate(scale({ws, ws, 1}), {1, 0, 0}, PI_2), {0, wy, wz / 2}));
  scene->instances.emplace_back( // left wall (red)
    scene->primitives[1],
    translate(rotate(scale({ws, ws, 1}), {0, 1, 0}, PI_2), {-wx, 0, wz / 2}));
  scene->instances.emplace_back( // right wall (green)
    scene->primitives[2],
    translate(rotate(scale({ws, ws, 1}), {0, 1, 0}, -PI_2), {wx, 0.005f, wz / 2}));
  scene->instances.emplace_back( // teapot (z-up, base at z=0, ~6.4 x 4 x 3 units)
    scene->primitives[3], translate(scale({3.5}), {0, 4, 0}));
  // scene->instances.emplace_back( // refractive sphere
  //   scene->primitives[4], translate(scale({5}), {9, -3, 5}));
  // scene->instances.emplace_back( // smooth sphere
  //   scene->primitives[5], translate(scale({5}), {-9, -3, 5}));
  scene->instances.emplace_back( // spherical area light
    scene->primitives[4], translate(scale({light_radius}), {0, -6, 18}));

  // aggregates
  scene->aggregates.emplace_back(std::make_unique<GroupAggregate>(scene->instances));

  return scene;
}

// *********************************************************************************************
/// @brief sphereTrio variant lit only through a glass window in the ceiling
std::unique_ptr<Scene> indirectLighting() {
  std::unique_ptr<Scene> scene = std::make_unique<Scene>();

  // camera: straight-on view down +y, 30 degree vertical fov
  const Pnt3 from         = {0, -60, 12};
  const Pnt3 to           = {0, 0, 12};
  const R1   fov          = 30.f * PI / 180;
  const R1   film_w       = 0.036f;
  const R1   aspect_ratio = 1280.f / 720.f;
  const R1   film_h       = film_w / aspect_ratio;
  const R1   focal_length = 0.5f * film_h / tan(0.5f * fov);
  const R1   focus_dist   = (to - from).norm();
  const R2   film_dim     = {film_w, film_h};
  scene->camera =
    std::make_unique<PerspectiveCamera>(look(from, to), film_dim, focal_length, focus_dist);

  // media
  scene->media.emplace_back(std::make_unique<VacuumMedium>());
  scene->media.emplace_back(std::make_unique<NonScatteringMedium>(1.52, 0, 0)); // clear glass
  Medium &vacuum = *scene->media[0].get();
  Medium &glass  = *scene->media[1].get();

  // geometry
  scene->geometry.push_back(std::make_unique<ShapeGeometry>(std::make_unique<Plane>()));
  scene->geometry.push_back(std::make_unique<ShapeGeometry>(std::make_unique<Sphere>()));
  scene->geometry.push_back(std::make_unique<ShapeGeometry>(std::make_unique<Cube>()));

  // materials
  scene->materials.emplace_back(
    std::make_unique<Lambertian>(constTex(R3(0.7, 0.7, 0.7)))); // wall
  scene->materials.emplace_back(
    std::make_unique<Lambertian>(constTex(R3(0.7, 0.14, 0.14)))); // wallRed
  scene->materials.emplace_back(
    std::make_unique<Lambertian>(constTex(R3(0.14, 0.7, 0.14)))); // wallGreen
  scene->materials.emplace_back(
    std::make_unique<DeltaReflection>(constTex(R3(0.9))));                        // reflective
  scene->materials.emplace_back(std::make_unique<DeltaDielectric>());             // refractive
  scene->materials.emplace_back(std::make_unique<Lambertian>(constTex(R3(0.7)))); // smooth
  scene->materials.emplace_back(std::make_unique<Lambertian>(constTex(R3(0))));   // light

  // box dimensions: half-width (x), half-length (y), height (z)
  const R1 wx = 15;
  const R1 wy = 20;
  const R1 wz = 24;
  const R1 ws = 32; // wall plane half-extent

  // window: square glass slab in the ceiling, light hovering above it
  const R1 win_w   = 5;   // window half-width
  const R1 win_t   = 1.0; // window half-thickness
  const R1 light_w = 2.5; // light half-width
  const R1 light_h = 6;   // light height above the ceiling
  const R1 light_a = 4 * light_w * light_w;

  // one-sided square area light; radiance chosen for a normal intensity of 1000
  scene->lights.emplace_back(std::make_unique<AreaLight>(Radiance(2000 / light_a), false));
  AreaLight *light = static_cast<AreaLight *>(scene->lights.back().get());

  // primitives
  scene->primitives.emplace_back(scene->geometry[0].get(), MediumBoundary(vacuum, vacuum),
    Surface(scene->materials[0].get(), nullptr)); // wall (bottom/top/back)
  scene->primitives.emplace_back(scene->geometry[0].get(), MediumBoundary(vacuum, vacuum),
    Surface(scene->materials[1].get(), nullptr)); // wallRed (left)
  scene->primitives.emplace_back(scene->geometry[0].get(), MediumBoundary(vacuum, vacuum),
    Surface(scene->materials[2].get(), nullptr)); // wallGreen (right)
  scene->primitives.emplace_back(scene->geometry[1].get(), MediumBoundary(vacuum, vacuum),
    Surface(scene->materials[3].get(), nullptr)); // reflective sphere
  scene->primitives.emplace_back(scene->geometry[1].get(), MediumBoundary(glass, vacuum),
    Surface(scene->materials[4].get(), nullptr)); // refractive sphere
  scene->primitives.emplace_back(scene->geometry[1].get(), MediumBoundary(vacuum, vacuum),
    Surface(scene->materials[5].get(), nullptr)); // smooth sphere
  scene->primitives.emplace_back(scene->geometry[2].get(), MediumBoundary(glass, vacuum),
    Surface(scene->materials[4].get(), nullptr)); // glass window
  scene->primitives.emplace_back(scene->geometry[0].get(), MediumBoundary(vacuum, vacuum),
    Surface(scene->materials[6].get(), light)); // square area light

  // instances
  scene->instances.emplace_back( // bottom wall
    scene->primitives[0], translate(scale({ws, ws, 1}), {0, 0, 0}));
  scene->instances.emplace_back( // back wall
    scene->primitives[0],
    translate(rotate(scale({ws, ws, 1}), {1, 0, 0}, PI_2), {0, wy, wz / 2}));
  scene->instances.emplace_back( // left wall (red)
    scene->primitives[1],
    translate(rotate(scale({ws, ws, 1}), {0, 1, 0}, PI_2), {-wx, 0, wz / 2}));
  scene->instances.emplace_back( // right wall (green)
    scene->primitives[2],
    translate(rotate(scale({ws, ws, 1}), {0, 1, 0}, -PI_2), {wx, 0, wz / 2}));

  // ceiling: four strips framing the window hole
  const R1 strip = 0.5f * (ws - win_w); // strip half-width
  const R1 mid   = 0.5f * (ws + win_w); // strip center offset
  scene->instances.emplace_back(        // ceiling +y strip
    scene->primitives[0], translate(scale({ws, strip, 1}), {0, mid, wz}));
  scene->instances.emplace_back( // ceiling -y strip
    scene->primitives[0], translate(scale({ws, strip, 1}), {0, -mid, wz}));
  scene->instances.emplace_back( // ceiling +x strip
    scene->primitives[0], translate(scale({strip, win_w, 1}), {mid, 0, wz}));
  scene->instances.emplace_back( // ceiling -x strip
    scene->primitives[0], translate(scale({strip, win_w, 1}), {-mid, 0, wz}));
  scene->instances.emplace_back( // glass window
    scene->primitives[6], translate(scale({win_w, win_w, win_t}), {0, 0, wz}));

  scene->instances.emplace_back( // reflective sphere
    scene->primitives[3], translate(scale({6}), {0, 4, 6}));
  scene->instances.emplace_back( // refractive sphere
    scene->primitives[4], translate(scale({5}), {9, -3, 5}));
  scene->instances.emplace_back( // smooth sphere
    scene->primitives[5], translate(scale({5}), {-9, -3, 5}));
  scene->instances.emplace_back( // square area light, flipped to face -z
    scene->primitives[7],
    translate(rotate(scale({light_w, light_w, 1}), {1, 0, 0}, PI), {0, 0, wz + light_h}));

  // aggregates
  scene->aggregates.emplace_back(std::make_unique<GroupAggregate>(scene->instances));

  return scene;
}

// *********************************************************************************************
/// @brief grid of unit-diameter spheres sweeping material parameters, one base color per row
/// @details rows (front to back):
///   0. Lambertian, DeltaReflection, tinted DeltaDielectric (no sweepable parameters), then
///      surfaceless NonScattering, Homogenous, and Heterogeneous (3D checker) media spheres
///   1. DeltaDielectric ior sweep (1.2 -> 2.95), tinted blue by absorption
///   2. Dielectric isotropic roughness sweep (alpha = t^2, t in [0,1]), ior 1.5
///   3. Conductor anisotropy sweep (alpha = 0.2 * (1 +- a), a in [0, 0.875]), green
///   4. Conductor edge-tint sweep (tint lerps from k_r = #99B3E6 to #00FF80), alpha 0.1
///   5. Conductor isotropic roughness sweep (alpha = t^2, t in [0,1]), gold
std::unique_ptr<Scene> materialTest() {
  std::unique_ptr<Scene> scene = std::make_unique<Scene>();

  bool furnace = false;

  // grid layout: spheres along x within a row, rows recede along +y, ground at z = 0
  constexpr int N_SWEEP = 8;
  constexpr int N_ROWS  = 6;
  const R1      r       = 0.5;  // sphere radius (diameter 1)
  const R1      dx      = 1.25; // sphere spacing within a row
  const R1      dy      = 1.5;  // row spacing
  const R1      depth   = (N_ROWS - 2) * dy;

  // camera: steeply looking down on the grid, kept below the area light so it isn't occluded
  const Pnt3 from         = {0, -2.5, 10};
  const Pnt3 to           = {0, 0.5f * depth, 0.5};
  const R1   film_w       = 0.036f;
  const R1   aspect_ratio = 16.f / 9;
  const R1   focal_length = 0.026f;
  const R1   focus_dist   = (to - from).norm();
  const R2   film_dim     = {film_w, film_w / aspect_ratio};
  scene->camera =
    std::make_unique<PerspectiveCamera>(look(from, to), film_dim, focal_length, focus_dist);

  // geometry
  scene->geometry.push_back(std::make_unique<ShapeGeometry>(std::make_unique<Plane>()));
  scene->geometry.push_back(std::make_unique<ShapeGeometry>(std::make_unique<Sphere>()));
  Geometry *plane  = scene->geometry[0].get();
  Geometry *sphere = scene->geometry[1].get();

  // media helpers (media are heap-allocated, so references stay valid as more are added)
  auto addMedium = [&](std::unique_ptr<Medium> m) -> Medium & {
    scene->media.push_back(std::move(m));
    return *scene->media.back().get();
  };
  auto addMaterial = [&](std::unique_ptr<Material> m) -> Material * {
    scene->materials.push_back(std::move(m));
    return scene->materials.back().get();
  };
  // absorption giving a transmittance of c along a diameter (none in the furnace)
  auto tint = [&](const R3 &c) {
    if (furnace) { return Attenuation(R3(0)); }
    return Attenuation(R3(-log(c.x), -log(c.y), -log(c.z)) / (2 * r));
  };
  Medium &vacuum = addMedium(std::make_unique<VacuumMedium>());

  // per-row base colors (all white in the furnace so no energy is absorbed or tinted away)
  const R3 base_colors[N_ROWS] = {
    {0.80, 0.25, 0.20}, // red
    {0.30, 0.55, 0.85}, // blue
    {0.30, 0.55, 0.85}, // blue
    {0.20, 0.80, 0.30}, // green
    {0.60, 0.70, 0.90}, // #99B3E6
    {1.00, 0.78, 0.34}, // gold
  };
  R3 colors[N_ROWS];
  for (int i = 0; i < N_ROWS; ++i) { colors[i] = furnace ? R3(1) : base_colors[i]; }
  const R3 edge_tint = furnace ? R3(1) : R3(0.0, 1.0, 0.502); // #00FF80

  // sweep parameter in [0, 1]
  auto sweep = [](int i) { return R1(i) / (N_SWEEP - 1); };
  auto ior   = [&](int i) { return 1.2f + 1.75f * sweep(i); };

  // light: normally a large one-sided rectangle facing -z. In the furnace it is instead a huge
  // two-sided sphere emitting radiance 1 inward, so every ray that escapes sees radiance 1.
  const R1 light_wx       = 6;
  const R1 light_wy       = 4;
  const R1 light_h        = 10;
  const R1 furnace_radius = 100;
  if (furnace) {
    scene->lights.emplace_back(std::make_unique<AreaLight>(Radiance(1), true));
  } else {
    scene->lights.emplace_back(std::make_unique<AreaLight>(Radiance(8), false));
  }
  AreaLight *light = static_cast<AreaLight *>(scene->lights.back().get());

  // primitives (all added before instances since instances reference them)
  struct Placement {
    size_t prim;
    int    row;
    R1     x;
  };
  std::vector<Placement> spheres;
  auto                   addSphere = [&](int row, R1 x, Material *mat, Medium &interior) {
    scene->primitives.emplace_back(
      sphere, MediumBoundary(interior, vacuum), Surface(mat, nullptr));
    spheres.push_back({scene->primitives.size() - 1, row, x});
  };
  auto sweepX = [&](int i) { return (i - 0.5f * (N_SWEEP - 1)) * dx; };

  size_t ground_prim = 0;
  size_t light_prim  = 0;
  if (!furnace) { // ground only exists outside the furnace (it would reflect/absorb energy)
    scene->primitives.emplace_back(plane, MediumBoundary(vacuum, vacuum),
      Surface(addMaterial(std::make_unique<Lambertian>(
                std::make_unique<Checker2D<Attenuation>>(R3(0.6), R3(0.3), 40))),
        nullptr)); // ground, 1 unit checks over the 40x40 plane
    ground_prim = scene->primitives.size() - 1;
  }
  // emitter: rectangle normally, enclosing sphere in the furnace; black Lambertian base so it
  // only emits and never reflects
  scene->primitives.emplace_back(furnace ? sphere : plane, MediumBoundary(vacuum, vacuum),
    Surface(addMaterial(std::make_unique<Lambertian>(constTex(R3(0)))), light));
  light_prim = scene->primitives.size() - 1;

  { // row 0: materials without sweepable parameters
    const R3 &c = colors[0];
    addSphere(0, sweepX(0), addMaterial(std::make_unique<Lambertian>(constTex(c))), vacuum);
    addSphere(
      0, sweepX(1), addMaterial(std::make_unique<DeltaReflection>(constTex(c))), vacuum);
    addSphere(0, sweepX(2), addMaterial(std::make_unique<DeltaDielectric>()),
      addMedium(std::make_unique<NonScatteringMedium>(1.5, tint(c), 0)));

    // participating media spheres without surfaces (ior 1 so the boundary is index-matched)
    auto addMediumSphere = [&](R1 x, Medium &interior) {
      scene->primitives.emplace_back(sphere, MediumBoundary(interior, vacuum));
      spheres.push_back({scene->primitives.size() - 1, 0, x});
    };
    addMediumSphere(sweepX(3), addMedium(std::make_unique<NonScatteringMedium>(1, tint(c), 0)));
    addMediumSphere(sweepX(4),
      addMedium(std::make_unique<HomogenousMedium>(1, 0.5f * tint(c), 4, 0, IsotropicPF())));
    addMediumSphere(
      sweepX(5), addMedium(std::make_unique<HeterogeneousMedium>(1,
                   std::make_unique<Checker3D<Attenuation>>(tint(c), Attenuation(0), 8),
                   std::make_unique<Checker3D<Attenuation>>(Attenuation(1), Attenuation(8), 8),
                   IsotropicPF())));
  }

  Material *delta_dielectric = addMaterial(std::make_unique<DeltaDielectric>());
  for (int i = 0; i < N_SWEEP; ++i) { // row 1: DeltaDielectric ior sweep
    addSphere(1, sweepX(i), delta_dielectric,
      addMedium(std::make_unique<NonScatteringMedium>(ior(i), tint(colors[1]), 0)));
  }

  Medium &glass = addMedium(std::make_unique<NonScatteringMedium>(1.5, 0, 0));
  for (int i = 0; i < N_SWEEP; ++i) { // row 2: Dielectric roughness sweep
    const R1 alpha = std::max(0.7f * sweep(i) * sweep(i), 0.001f);
    addSphere(2, sweepX(i),
      addMaterial(std::make_unique<Dielectric>(constTex<R2>(R2(alpha, alpha)))), glass);
  }

  for (int i = 0; i < N_SWEEP; ++i) { // row 3: Conductor anisotropy sweep
    const R1 a = 0.875f * (sweep(i) - 0.5);
    addSphere(3, sweepX(i),
      addMaterial(std::make_unique<Conductor>(constTex<R2>(R2(0.1f * (1 + a), 0.1f * (1 - a))),
        constTex(colors[3]), constTex(colors[3]))),
      vacuum);
  }

  for (int i = 0; i < N_SWEEP; ++i) { // row 4: Conductor edge-tint sweep
    const R1 t = sweep(i);
    addSphere(4, sweepX(i),
      addMaterial(std::make_unique<Conductor>(constTex<R2>(R2(0.05, 0.05)), constTex(colors[4]),
        constTex(R3(colors[4] * (1 - t) + edge_tint * t)))),
      vacuum);
  }

  for (int i = 0; i < N_SWEEP; ++i) { // row 5: Conductor roughness sweep
    const R1 alpha = std::max(sweep(i) * sweep(i), 0.001f);
    addSphere(5, sweepX(i),
      addMaterial(std::make_unique<Conductor>(
        constTex<R2>(R2(alpha, alpha)), constTex(colors[5]), constTex(colors[5]))),
      vacuum);
  }

  // instances
  if (!furnace) {
    scene->instances.emplace_back( // ground
      scene->primitives[ground_prim], scale({20, 20, 1}));
    scene->instances.emplace_back( // area light, flipped to face -z
      scene->primitives[light_prim],
      translate(
        rotate(scale({light_wx, light_wy, 1}), {1, 0, 0}, PI), {0, 0.5f * depth, light_h}));
  } else {
    scene->instances.emplace_back( // enclosing emitter, centered on the grid
      scene->primitives[light_prim], translate(scale({furnace_radius}), {0, 0.5f * depth, 0}));
  }
  for (const Placement &s : spheres) {
    scene->instances.emplace_back(
      scene->primitives[s.prim], translate(scale({r}), {s.x, s.row * dy, r + 0.002f}));
  }

  // aggregates
  scene->aggregates.emplace_back(std::make_unique<GroupAggregate>(scene->instances));

  return scene;
}

} // namespace eos
