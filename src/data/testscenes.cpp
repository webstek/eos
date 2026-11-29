// *********************************************************************************************
/// @file testscenes.cpp
/// @version 0.14
/// @date 2026-11-28
/// @author Kyle Webster
/// @brief Procedural test scene definitions
// *****************************************

#include "data/testscenes.hpp"

#include "core/aggregates.hpp"
#include "core/cameras.hpp"
#include "core/lights.hpp"
#include "core/materials.hpp"
#include "core/media.hpp"
#include "core/volumes.hpp"
#include "data/proceduraltextures.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>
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
/// @brief WDAS cloud, adapted from the Mitsuba scene
std::unique_ptr<Scene> wdasCloud(R1 /*time*/) {
  auto scene = std::make_unique<Scene>();

  const Pnt3 from         = {648.064f, -82.473f, -63.856f};
  const Pnt3 to           = {6.021f, 100.043f, -43.679f};
  const Vec3 up           = {0.273f, 0.962f, -0.009f};
  const R1   film_w       = 0.036f;
  const R2   film_dim     = {film_w, film_w * 180.f / 333.f};
  const R1   image_dist   = 0.5f * film_w / tan(0.5f * 54.43f * PI / 180.f);
  const R1   focus_dist   = (to - from).norm();
  const R1   focal_length = image_dist * focus_dist / (focus_dist + image_dist);
  scene->camera =
    std::make_unique<PerspectiveCamera>(look(from, to, up), film_dim, focal_length, focus_dist);

  scene->media.emplace_back(std::make_unique<VacuumMedium>());
  auto density =
    std::make_unique<NanoVDBVol<Spectrum>>("./assets/volumes/wdas_cloud_quarter.nvdb", R3(4));
  scene->media.emplace_back(std::make_unique<HeterogeneousMedium>(1.f, 0,
    std::make_unique<TexVol<Spectrum>>(std::make_unique<ConstTex<Spectrum>>(R3(0))),
    std::move(density), HenyeyGreensteinPF(0.877f), N3(24), 1.1f, 32));
  const Medium &vacuum = *scene->media[0];
  const Medium &cloud  = *scene->media[1];

  scene->geometry.emplace_back(std::make_unique<ShapeGeometry>(std::make_unique<Plane>()));
  scene->geometry.emplace_back(std::make_unique<ShapeGeometry>(std::make_unique<Cube>()));
  scene->materials.emplace_back(std::make_unique<Lambertian>(constTex(R3(0.2f))));
  scene->lights.emplace_back(
    std::make_unique<BackgroundLight>(500.f, Radiance(R3(0.03f, 0.07f, 0.23f))));
  scene->lights.emplace_back(std::make_unique<DirectionLight>(
    500.f, Vec3(-0.5826f, -0.7660f, -0.2717f), Radiance(R3(2.6f, 2.5f, 2.3f))));

  scene->primitives.emplace_back(
    scene->geometry[0].get(), Surface(scene->materials[0].get(), nullptr));
  scene->primitives.emplace_back(scene->geometry[1].get());
  // The renderer has no disk shape; this square covers the same visible ground.
  // scene->instances.emplace_back(scene->primitives[0],
  //   translate(rotate(scale({20000, 20000, 1}), {1, 0, 0}, -PI_2), {0, -1000, 0}), vacuum,
  //   vacuum, Transform::I());
  scene->instances.emplace_back(scene->primitives[1],
    translate(scale({206.544f, 140.4f, 254.592f}), {-9.984f, 73.008f, -42.64f}), cloud, vacuum,
    Transform::I());

  scene->aggregates.emplace_back(std::make_unique<GroupAggregate>(scene->instances));
  return scene;
}

// *********************************************************************************************
/// @brief volumetric caustic: a strongly dispersive dielectric teapot in homogeneous fog
/// inside a cornell box, lit by a tiny bright area light
std::unique_ptr<Scene> volumeCaustic(R1 /*time*/) {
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
  // Exaggerated dispersion: n(400 nm) = 2.75, n(700 nm) = 1.91.
  constexpr R1 cauchy_B = 0.2f * 1'000'000.f; // um^2 converted to nm^2
  scene->media.emplace_back(std::make_unique<VacuumMedium>());
  scene->media.emplace_back(
    std::make_unique<NonScatteringMedium>(1.5, cauchy_B, 0, 0)); // clear glass
  scene->media.emplace_back(
    std::make_unique<HomogenousMedium>(1, 0, 0, 0.5, 0, IsotropicPF())); // scattering fog
  Medium &vacuum = *scene->media[0].get();
  Medium &glass  = *scene->media[1].get();
  Medium &fog    = *scene->media[2].get();

  // geometry
  scene->geometry.push_back(std::make_unique<MeshGeometry>(
    std::make_unique<TriMesh>("./assets/meshes/teapot_solid_res96.obj")));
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
  scene->primitives.emplace_back(
    scene->geometry[1].get(), Surface(scene->materials[0].get(), nullptr)); // white wall
  scene->primitives.emplace_back(
    scene->geometry[1].get(), Surface(scene->materials[1].get(), nullptr)); // red wall
  scene->primitives.emplace_back(
    scene->geometry[1].get(), Surface(scene->materials[2].get(), nullptr)); // green wall
  scene->primitives.emplace_back(
    scene->geometry[0].get(), Surface(scene->materials[3].get(), nullptr)); // dielectric teapot
  scene->primitives.emplace_back(
    scene->geometry[1].get(), Surface(scene->materials[4].get(), light)); // area light
  scene->primitives.emplace_back(scene->geometry[2].get());               // fog

  // instances: cornell box spanning x[-1,1], y[0,2], z[-1,1]
  scene->instances.emplace_back( // floor (y = 0, normal +y)
    scene->primitives[0], translate(rotate(scale({1, 1, 1}), {1, 0, 0}, -PI_2), {0, 0, 0}), fog,
    fog, Transform::I());
  scene->instances.emplace_back( // ceiling (y = 2, normal -y)
    scene->primitives[0], translate(rotate(scale({1, 1, 1}), {1, 0, 0}, PI_2), {0, 2, 0}), fog,
    fog, Transform::I());
  scene->instances.emplace_back( // back wall (z = -1, normal +z)
    scene->primitives[0], translate(scale({1, 1, 1}), {0, 1, -1}), fog, fog, Transform::I());
  scene->instances.emplace_back( // left wall (x = -1, red, normal +x)
    scene->primitives[1], translate(rotate(scale({1, 1, 1}), {0, 1, 0}, PI_2), {-1, 1, 0}), fog,
    fog, Transform::I());
  scene->instances.emplace_back( // right wall (x = 1, green, normal -x)
    scene->primitives[2], translate(rotate(scale({1, 1, 1}), {0, 1, 0}, -PI_2), {1, 1, 0}), fog,
    fog, Transform::I());
  scene->instances.emplace_back( // solid teapot, rotated from z-up to y-up
    scene->primitives[3],
    translate(rotate(scale({0.2}), {1, 0, 0}, -PI_2), {-0.22827, 0.75, 0.152505}), glass, fog,
    Transform::I());
  scene->instances.emplace_back( // area light (y = 1.98, normal -y, tiny)
    scene->primitives[4],
    translate(rotate(scale({0.0025, 0.002, 1}), {1, 0, 0}, PI_2), {-0.005, 1.98, -0.03}), fog,
    fog, Transform::I());
  scene->instances.emplace_back( // fog volume: cube [-2.5, 2.5]^3
    scene->primitives[5], scale({2.5}), fog, vacuum, Transform::I());

  // aggregates
  scene->aggregates.emplace_back(std::make_unique<GroupAggregate>(scene->instances));

  return scene;
}

// *********************************************************************************************
/// @brief cornell-style box with reflective/refractive/diffuse spheres and a point light
/// @details ported from an xml scene description; blinn materials are approximated with
/// Lambertian/Conductor/Dielectric since no blinn material is implemented
std::unique_ptr<Scene> sphereTrio(R1 /*time*/) {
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
  scene->media.emplace_back(
    std::make_unique<NonScatteringMedium>(1.52, 0, 0, 0)); // clear glass
  Medium &vacuum = *scene->media[0].get();
  Medium &glass  = *scene->media[1].get();

  // geometry
  scene->geometry.push_back(std::make_unique<ShapeGeometry>(std::make_unique<Plane>()));
  scene->geometry.push_back(std::make_unique<ShapeGeometry>(std::make_unique<Sphere>()));

  // GGX roughness approximates Blinn glossiness with alpha = sqrt(2 / (glossiness + 2)).
  // Dielectric does not support a separate transmission multiplier.
  scene->materials.emplace_back(
    std::make_unique<Lambertian>(constTex(R3(0.7, 0.7, 0.7)))); // wall
  scene->materials.emplace_back(
    std::make_unique<Lambertian>(constTex(R3(0.7, 0.14, 0.14)))); // wallRed
  scene->materials.emplace_back(
    std::make_unique<Lambertian>(constTex(R3(0.14, 0.7, 0.14)))); // wallGreen
  scene->materials.emplace_back(std::make_unique<Conductor>(
    constTex<R2>(R2(0.1f)), constTex(R3(0.9)), constTex(R3(0.9)))); // reflective
  scene->materials.emplace_back(
    std::make_unique<Dielectric>(constTex<R2>(R2(0.03f)))); // refractive
  scene->materials.emplace_back(std::make_unique<CoatedDiffuse>(
    constTex(R3(0.7)), constTex<R1>(64), constTex<R1>(1.45)));                  // smooth
  scene->materials.emplace_back(std::make_unique<Lambertian>(constTex(R3(0)))); // light

  // spherical area light: radiance chosen so a Lambertian sphere of radius 1 has an intensity
  // of 500 (a uniformly-emitting sphere is seen from afar as a disk of radiance L_e, so its
  // intensity is L_e * PI * r^2)
  const R1 light_radius = 1;
  scene->lights.emplace_back(
    std::make_unique<AreaLight>(Radiance(500 / (PI * light_radius * light_radius)), false));
  AreaLight *light = static_cast<AreaLight *>(scene->lights.back().get());

  // primitives
  scene->primitives.emplace_back(scene->geometry[0].get(),
    Surface(scene->materials[0].get(), nullptr)); // wall (bottom/top/back)
  scene->primitives.emplace_back(
    scene->geometry[0].get(), Surface(scene->materials[1].get(), nullptr)); // wallRed (left)
  scene->primitives.emplace_back(
    scene->geometry[0].get(), Surface(scene->materials[2].get(), nullptr)); // wallGreen (right)
  scene->primitives.emplace_back(
    scene->geometry[1].get(), Surface(scene->materials[3].get(), nullptr)); // reflective sphere
  scene->primitives.emplace_back(
    scene->geometry[1].get(), Surface(scene->materials[4].get(), nullptr)); // refractive sphere
  scene->primitives.emplace_back(
    scene->geometry[1].get(), Surface(scene->materials[5].get(), nullptr)); // smooth sphere
  scene->primitives.emplace_back(scene->geometry[1].get(),
    Surface(scene->materials[6].get(), light)); // spherical area light

  // box dimensions: half-width (x), half-length (y), height (z)
  const R1 wx = 15;
  const R1 wy = 20;
  const R1 wz = 24;
  const R1 ws = 32; // wall plane half-extent

  // instances (box group is offset by z=12 in the source scene)
  scene->instances.emplace_back( // bottom wall
    scene->primitives[0], translate(scale({ws, ws, 1}), {0, 0, 0}), vacuum, vacuum,
    Transform::I());
  scene->instances.emplace_back( // top wall
    scene->primitives[0], translate(rotate(scale({ws, ws, 1}), {1, 0, 0}, PI), {0, 0, wz}),
    vacuum, vacuum, Transform::I());
  scene->instances.emplace_back( // back wall
    scene->primitives[0],
    translate(rotate(scale({ws, ws, 1}), {1, 0, 0}, PI_2), {0, wy, wz / 2}), vacuum, vacuum,
    Transform::I());
  scene->instances.emplace_back( // left wall (red)
    scene->primitives[1],
    translate(rotate(scale({ws, ws, 1}), {0, 1, 0}, PI_2), {-wx, 0, wz / 2}), vacuum, vacuum,
    Transform::I());
  scene->instances.emplace_back( // right wall (green)
    scene->primitives[2],
    translate(rotate(scale({ws, ws, 1}), {0, 1, 0}, -PI_2), {wx, 0, wz / 2}), vacuum, vacuum,
    Transform::I());
  scene->instances.emplace_back( // reflective sphere
    scene->primitives[3], translate(scale({6}), {0, 4, 6}), vacuum, vacuum, Transform::I());
  scene->instances.emplace_back( // refractive sphere
    scene->primitives[4], translate(scale({5}), {9, -3, 5}), glass, vacuum, Transform::I());
  scene->instances.emplace_back( // smooth sphere
    scene->primitives[5], translate(scale({5}), {-9, -3, 5}), vacuum, vacuum, Transform::I());
  scene->instances.emplace_back( // spherical area light
    scene->primitives[6], translate(scale({light_radius}), {0, 0, 18}), vacuum, vacuum,
    Transform::I());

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
std::unique_ptr<Scene> materialTest(R1 /*time*/) {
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
  const Pnt3 from         = {6.5, -6.5, 8};
  const Pnt3 to           = {0, 0.5f * depth, -0.25};
  const R1   film_w       = 0.036f;
  const R1   aspect_ratio = 16.f / 9;
  const R1   focal_length = 0.030f;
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
  const R3 edge_tint = furnace ? R3(1) : R3(0.0, 1.0, 0.9);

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
    size_t  prim;
    int     row;
    R1      x;
    Medium *interior;
  };
  std::vector<Placement> spheres;
  auto                   addSphere = [&](int row, R1 x, Material *mat, Medium &interior) {
    scene->primitives.emplace_back(sphere, Surface(mat, nullptr));
    spheres.push_back({scene->primitives.size() - 1, row, x, &interior});
  };
  auto sweepX = [&](int i) { return (i - 0.5f * (N_SWEEP - 1)) * dx; };

  size_t ground_prim = 0;
  size_t light_prim  = 0;
  if (!furnace) { // ground only exists outside the furnace (it would reflect/absorb energy)
    Material *ground_1 =
      addMaterial(std::make_unique<Lambertian>(constTex(R3(0.855, 0.855, 0.644))));
    Material *ground_2 = addMaterial(std::make_unique<Conductor>(constTex<R2>(R2(0.4)),
      std::make_unique<LUT2D<Attenuation, LUTMode::NEAREST_TILE, R3>>(
        "./assets/textures/rough_slate.png", 1.5 * R3(0.181, 0.305, 0.093), 30),
      constTex(R3(0.3))));
    Material *mixture  = addMaterial(std::make_unique<MixtureMaterial>(
      std::initializer_list<OptPtr<Material>>{ground_1, ground_2},
      std::initializer_list<std::unique_ptr<Tex2D<R1>>>{
        std::make_unique<Checker2D<R1>>(1, 0, 80), std::make_unique<Checker2D<R1>>(0, 1, 80)}));
    scene->primitives.emplace_back(plane, Surface(mixture, nullptr));
    ground_prim = scene->primitives.size() - 1;
  }
  // emitter: rectangle normally, enclosing sphere in the furnace; black Lambertian base so it
  // only emits and never reflects
  scene->primitives.emplace_back(furnace ? sphere : plane,
    Surface(addMaterial(std::make_unique<Lambertian>(constTex(R3(0)))), light));
  light_prim = scene->primitives.size() - 1;

  { // row 0: materials without sweepable parameters
    const R3 &c = colors[0];
    addSphere(0, sweepX(0), addMaterial(std::make_unique<Lambertian>(constTex(c))), vacuum);
    addSphere(
      0, sweepX(1), addMaterial(std::make_unique<DeltaReflection>(constTex(c))), vacuum);
    addSphere(0, sweepX(2), addMaterial(std::make_unique<DeltaDielectric>()),
      addMedium(std::make_unique<NonScatteringMedium>(1.5, 0, tint(c), 0)));

    // participating media spheres without surfaces (ior 1 so the boundary is index-matched)
    auto addMediumSphere = [&](R1 x, Medium &interior) {
      scene->primitives.emplace_back(sphere);
      spheres.push_back({scene->primitives.size() - 1, 0, x, &interior});
    };
    addMediumSphere(
      sweepX(3), addMedium(std::make_unique<NonScatteringMedium>(1, 0, tint(c), 0)));
    addMediumSphere(sweepX(4), addMedium(std::make_unique<HomogenousMedium>(
                                 1, 0, tint(c), 10, 0, HenyeyGreensteinPF(-0.5))));
    addMediumSphere(sweepX(5),
      addMedium(std::make_unique<HeterogeneousMedium>(1, 0,
        std::make_unique<TexVol<Spectrum>>(std::make_unique<ConstTex<Spectrum>>(tint(c))),
        std::make_unique<TexVol<Spectrum>>(
          std::make_unique<Checker3D<Spectrum>>(Spectrum(10), Spectrum(0), 4)),
        IsotropicPF())));

    constexpr R1 cauchy_B = 1.842e4f; // 0.01342 um^2 converted to nm^2
    addSphere(0, sweepX(6), addMaterial(std::make_unique<DeltaDielectric>()),
      addMedium(std::make_unique<NonScatteringMedium>(1.5, cauchy_B, tint(c), 0)));
  }

  Material *delta_dielectric = addMaterial(std::make_unique<DeltaDielectric>());
  for (int i = 0; i < N_SWEEP; ++i) { // row 1: DeltaDielectric ior sweep
    addSphere(1, sweepX(i), delta_dielectric,
      addMedium(std::make_unique<NonScatteringMedium>(ior(i), 0, tint(colors[1]), 0)));
  }

  Medium &glass = addMedium(std::make_unique<NonScatteringMedium>(1.5, 0, 0, 0));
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
      scene->primitives[ground_prim], scale({40, 40, 1}), vacuum, vacuum, Transform::I());
    scene->instances.emplace_back( // area light, flipped to face -z
      scene->primitives[light_prim],
      translate(
        rotate(scale({light_wx, light_wy, 1}), {1, 0, 0}, PI), {0, 0.5f * depth, light_h}),
      vacuum, vacuum, Transform::I());
  } else {
    scene->instances.emplace_back( // enclosing emitter, centered on the grid
      scene->primitives[light_prim], translate(scale({furnace_radius}), {0, 0.5f * depth, 0}),
      vacuum, vacuum, Transform::I());
  }
  for (const Placement &s : spheres) {
    scene->instances.emplace_back(scene->primitives[s.prim],
      translate(scale({r}), {s.x, s.row * dy, r + 0.002f}), s.interior, vacuum, Transform::I());
  }

  // aggregates
  scene->aggregates.emplace_back(std::make_unique<BVHAggregate>(scene->instances));

  return scene;
}

// *********************************************************************************************
static std::unique_ptr<Scene> objMaterialTestImpl(R1 time, int variant) {
  auto scene = std::make_unique<Scene>();

  const bool  cloud_teapot = variant < 0;
  const bool  jade_teapot  = false;
  const char *obj_path     = cloud_teapot
                               ? "./assets/meshes/teapot_solid_res3.obj"
                               : "./assets/meshes/teapot_res48_flat_ceminterior_bijective.obj";
  bool        rotate_y_up  = false;
  std::unique_ptr<Material> obj_surface = std::make_unique<Dielectric>(constTex<R2>(R2(0.03f)));
  if (variant == 0) {
    obj_path    = "./assets/meshes/dragon_uv.obj";
    rotate_y_up = false;
    obj_surface = std::make_unique<Lambertian>(constTex(R3(0.48f)));
  } else if (variant == 1) {
    obj_path    = "./assets/meshes/xyzrgb_dragon_uv.obj";
    rotate_y_up = true;
    obj_surface = std::make_unique<Conductor>(
      constTex<R2>(R2(0.25f)), constTex(R3(0.55f)), constTex(R3(0.8f)));
  } else if (variant == 2) {
    obj_path    = "./assets/meshes/armadillo_uv.obj";
    rotate_y_up = true;
    obj_surface = std::make_unique<CoatedDiffuse>(
      constTex(R3(0.4f)), constTex<R1>(80.f), constTex<R1>(1.5f));
  }
  std::unique_ptr<Medium> obj_interior;
  if (cloud_teapot) {
    auto density =
      std::make_unique<NanoVDBVol<Spectrum>>("./assets/volumes/teapot_cloud.nvdb", R3(25));
    obj_interior = std::make_unique<HeterogeneousMedium>(1.f, 0,
      std::make_unique<TexVol<Spectrum>>(std::make_unique<ConstTex<Spectrum>>(R3(0))),
      std::move(density), HenyeyGreensteinPF(0.8f), N3(32), 1.1f, 12);
  } else if (jade_teapot) {
    using C = JadeCoefficientTex::Coefficient;
    // 1.5 times even the minimum extinction bounds every possible jade coefficient.
    obj_interior = std::make_unique<HeterogeneousMedium>(1.65f, 0,
      std::make_unique<TexVol<Spectrum>>(std::make_unique<JadeCoefficientTex>(C::ABSORPTION)),
      std::make_unique<TexVol<Spectrum>>(std::make_unique<JadeCoefficientTex>(C::SCATTERING)),
      IsotropicPF(), N3(1), 1.5f, 1);
  } else {
    obj_interior = std::make_unique<NonScatteringMedium>(2.38f, 1.4e4f, 0, 0);
  }
  const auto *obj_mat  = obj_surface.get();
  const auto &interior = *obj_interior;
  scene->materials.emplace_back(std::move(obj_surface));
  scene->media.emplace_back(std::move(obj_interior));
  scene->media.emplace_back(std::make_unique<VacuumMedium>());
  const auto &vacuum = *scene->media.back();
  scene->media.emplace_back(std::make_unique<NonScatteringMedium>(1.7f, 0, 0, 0));
  const auto &pedestal_interior = *scene->media.back();

  const R1   scene_scale = jade_teapot ? 0.02f : 1.f;
  const Pnt3 start       = scene_scale * Pnt3(8.5f, -17.f, 8.5f);
  const Pnt3 to          = scene_scale * Pnt3(0, 0, 2.1f);
  const R1   turn        = jade_teapot ? std::fmod(time, 1.0f) : 0;
  const Pnt3 from =
    turn == 0 ? start : to + rotate({0, 0, 1}, TWO_PI * turn).forwardVec(start - to);
  const R1 film_h          = 0.0225f;
  const R1 aspect          = variant == 0   ? 16.f / 9.f
                             : variant == 1 ? 16.f / 10.f
                             : variant == 2 ? 5.f / 4.f
                                            : 16.f / 9.f;
  const R2 film_dim        = {film_h * aspect, film_h};
  const R1 focus_dist      = (to - from).norm();
  const R1 reference_focus = focus_dist / scene_scale;
  const R1 image_dist      = 0.049f * reference_focus / (reference_focus - 0.049f);
  // Match the other variants' field of view despite the jade scene's smaller focus distance.
  const R1 focal_length =
    jade_teapot ? image_dist * focus_dist / (image_dist + focus_dist) : 0.049f;
  scene->camera =
    std::make_unique<PerspectiveCamera>(look(from, to), film_dim, focal_length, focus_dist);

  scene->geometry.emplace_back(
    std::make_unique<MeshGeometry>(std::make_unique<TriMesh>(obj_path)));
  scene->geometry.emplace_back(std::make_unique<ShapeGeometry>(std::make_unique<Cube>()));
  scene->geometry.emplace_back(std::make_unique<ShapeGeometry>(std::make_unique<Plane>()));
  scene->geometry.emplace_back(std::make_unique<ShapeGeometry>(std::make_unique<Sphere>()));

  scene->materials.emplace_back(std::make_unique<Conductor>(
    constTex<R2>(R2(0.1f)), constTex(R3(0.55, 0.35, 0.16)), constTex(R3(0.80, 0.58, 0.34))));
  scene->materials.emplace_back(std::make_unique<Lambertian>(constTex(R3(0.9f))));
  scene->materials.emplace_back(std::make_unique<Lambertian>(constTex(R3(0))));

  auto  overhead_light = std::make_unique<AreaLight>(Radiance(15), false);
  auto *light          = overhead_light.get();
  scene->lights.emplace_back(std::move(overhead_light));

  scene->primitives.emplace_back(scene->geometry[0].get(), Surface(obj_mat, nullptr));
  scene->primitives.emplace_back(
    scene->geometry[1].get(), Surface(scene->materials[1].get(), nullptr));
  scene->primitives.emplace_back(
    scene->geometry[2].get(), Surface(scene->materials[2].get(), nullptr));
  scene->primitives.emplace_back(
    scene->geometry[3].get(), Surface(scene->materials[3].get(), light));
  scene->primitives.emplace_back(scene->geometry[1].get());

  const R3        pedestal_half = scene_scale * R3(3.2f, 3.2f, 0.4f);
  const Bounds    obj_bounds    = scene->geometry[0]->bounds();
  const R1        obj_rotation  = rotate_y_up ? PI_2 : 0;
  const R1        azimuth       = variant == 0 ? PI_2 : variant == 2 ? PI : 0;
  const Transform obj_orientation =
    rotate(rotate(Transform::I(), {1, 0, 0}, obj_rotation), {0, 0, 1}, azimuth);
  const Bounds    oriented_bounds = obj_orientation.forward(obj_bounds);
  const R3        oriented_size   = oriented_bounds.ub - oriented_bounds.lb;
  const R1        obj_scale = scene_scale * (variant == 2 ? 4.7f : 6.f) /
                              std::max({oriented_size.x, oriented_size.y, oriented_size.z});
  const Transform obj_transform =
    rotate(rotate(scale(obj_scale), {1, 0, 0}, obj_rotation), {0, 0, 1}, azimuth);
  const Bounds transformed_bounds = obj_transform.forward(obj_bounds);
  const Vec3   obj_offset = {-transformed_bounds.centroid().x, -transformed_bounds.centroid().y,
    2 * pedestal_half.z - transformed_bounds.lb.z + (jade_teapot ? 0.001f : 0.005f)};
  const Transform obj_to_world = translate(obj_transform, obj_offset);
  scene->instances.emplace_back(scene->primitives[1],
    translate(scale(pedestal_half), {0, 0, pedestal_half.z}), pedestal_interior, vacuum,
    Transform::I());
  scene->instances.emplace_back(scene->primitives[2],
    scale({60 * scene_scale, 60 * scene_scale, 1}), vacuum, vacuum, Transform::I());
  scene->instances.emplace_back(scene->primitives[3],
    translate(scale(scene_scale * R3(3.f, 3.f, 0.22f)), {0, 0, 7 * scene_scale}), vacuum,
    vacuum, Transform::I());
  if (cloud_teapot) {
    // Proportional to teapot_cloud.nvdb indexBBox (539 x 281 x 365), resting at z = 0.805
    const R3 cloud_half = {3.25f, 3.25f * (281.f / 539.f), 3.25f * (365.f / 539.f)};
    scene->instances.emplace_back(scene->primitives[4],
      translate(
        rotate(scale(cloud_half), {1, 0, 0}, PI_2), {-0.10f, 0.0f, 0.805f + cloud_half.y}),
      interior, vacuum, Transform::I());
  } else if (jade_teapot) {
    auto &obj = scene->instances.emplace_back(
      scene->primitives[0], obj_to_world, interior, vacuum, Transform::I());
    // Keep medium coordinates in meters instead of inheriting the mesh's scale.
    obj.media.interior.trans = translate(obj_offset);
  } else {
    scene->instances.emplace_back(
      scene->primitives[0], obj_to_world, vacuum, vacuum, Transform::I());
  }

  scene->aggregates.emplace_back(std::make_unique<BVHAggregate>(scene->instances));
  return scene;
}

std::unique_ptr<Scene> objMaterialTest(R1 time) { return objMaterialTestImpl(time, -1); }

std::unique_ptr<Scene> objMaterialSeries(R1 time) {
  if (time != 0 && time != 1 && time != 2) {
    throw std::invalid_argument("objMaterialSeries requires -t 0, 1, or 2");
  }
  return objMaterialTestImpl(0, static_cast<int>(time));
}

std::unique_ptr<Scene> objMaterialCloudTeapot(R1 time) { return objMaterialTestImpl(time, 3); }

// *********************************************************************************************
/// @brief dark-side-of-the-moon homage: a dispersive, faintly hazy glass prism splits a narrow
/// white beam into a spectrum, with thin fog making the beams visible
/// @details the beam is a small area light at the back of a black, open-ended tube (a snoot)
/// that collimates its output. The beam enters the prism near minimum deviation for the mean
/// ior, and the Cauchy B coefficient is exaggerated to widen the spectrum.
std::unique_ptr<Scene> darkmoon(R1 /*time*/) {
  std::unique_ptr<Scene> scene = std::make_unique<Scene>();

  // prism: equilateral cross-section in xy (side 2 after scaling), extruded along +z
  const R1   prism_side   = 3;
  const R1   prism_height = 1.5;
  const R1   beam_z       = 0.5f * prism_height;
  const Pnt3 beam_hit     = {-0.288675f * prism_side, 0.2f, beam_z}; // on the -x entry face

  // beam enters at ~51 deg from the entry face normal (minimum deviation for n ~ 1.55)
  const R1   beam_angle = 40.8f * PI / 180;
  const Vec3 beam_dir   = {cos(beam_angle), sin(beam_angle), 0};

  // camera: directly above the prism centroid looking straight down. The prism's sides lie at
  // 30, 90 and 150 deg in xy, so rotating the image by 30 deg puts the base edge horizontal
  // with the apex up; the beam then enters from the lower left at beam_angle - 30 deg (~21
  // deg).
  const R1   image_rotation = 30.f * PI / 180;
  const Vec3 image_up       = {-sin(image_rotation), cos(image_rotation), 0};
  const Pnt3 to             = {0, 0, 0};
  const Pnt3 from           = to + Vec3(0, 0, 11);
  const R2   film_dim       = {0.036f, 0.036f * 9 / 16};
  scene->camera             = std::make_unique<PerspectiveCamera>(
    look(from, to, image_up), film_dim, 0.035f, (to - from).norm());

  // media: strongly dispersive glass (n ~ 1.48 at 700nm, ~1.65 at 400nm)
  constexpr R1 cauchy_B = 0.04f * 1'000'000.f; // 0.04 um^2 converted to nm^2
  scene->media.emplace_back(std::make_unique<VacuumMedium>());
  scene->media.emplace_back( // glass with a faint haze
    std::make_unique<HomogenousMedium>(1.4, cauchy_B, 0, 0.04, 0, IsotropicPF()));
  scene->media.emplace_back( // thin fog revealing the beams
    std::make_unique<HomogenousMedium>(1, 0, 0, 0.3, 0, HenyeyGreensteinPF(0.3)));
  Medium &vacuum = *scene->media[0].get();
  Medium &glass  = *scene->media[1].get();
  Medium &fog    = *scene->media[2].get();

  // geometry
  scene->geometry.push_back(std::make_unique<ShapeGeometry>(std::make_unique<Plane>()));
  scene->geometry.push_back(
    std::make_unique<MeshGeometry>(std::make_unique<TriMesh>("./assets/meshes/prism.obj")));
  scene->geometry.push_back(std::make_unique<ShapeGeometry>(std::make_unique<Cube>()));
  Geometry *plane = scene->geometry[0].get();
  Geometry *prism = scene->geometry[1].get();
  Geometry *cube  = scene->geometry[2].get();

  // materials
  scene->materials.emplace_back(std::make_unique<Lambertian>(constTex(R3(0)))); // black
  scene->materials.emplace_back(std::make_unique<DeltaDielectric>());           // glass

  // light: white, one-sided, emitting down the tube
  scene->lights.emplace_back(std::make_unique<AreaLight>(Radiance(360000), false));
  AreaLight *light = static_cast<AreaLight *>(scene->lights.back().get());

  // primitives
  scene->primitives.emplace_back(plane, Surface(scene->materials[0].get(), nullptr)); // tube
  scene->primitives.emplace_back(plane, Surface(scene->materials[0].get(), light));   // emitter
  scene->primitives.emplace_back(cube);                                               // fog
  scene->primitives.emplace_back(prism, Surface(scene->materials[1].get(), nullptr)); // prism

  scene->instances.emplace_back(scene->primitives[3], // prism
    translate(scale({prism_side, prism_side, prism_height}), {0, 0, 0.002}), glass, fog,
    Transform::I());

  // tube: local axis +x, width w (in the beam plane), height h, length L; the emitter caps the
  // -x end and the +x end is open
  // in-plane beam divergence is roughly 2 * tube_w / tube_l, so a narrower or longer tube gives
  // a tighter beam at the cost of less light escaping
  const R1   tube_w = 0.1;
  const R1   tube_h = 0.5;
  const R1   tube_l = 5;
  // open-air gap between the tube mouth and the prism; the tube's black top wall hides the beam
  // from the overhead camera, so only this stretch of the incoming beam is visible
  const R1   beam_gap    = 5;
  const Pnt3 tube_center = beam_hit - beam_dir * (0.5f * tube_l + beam_gap);
  auto       toWorld     = [&](const Transform &t) {
    return translate(rotate(t, {0, 0, 1}, beam_angle), tube_center - Pnt3(0));
  };
  for (const R1 side : {-1.f, 1.f}) {
    scene->instances.emplace_back( // side walls
      scene->primitives[0],
      toWorld(translate(rotate(scale({0.5f * tube_l, 0.5f * tube_h, 1}), {1, 0, 0}, PI_2),
        {0, side * 0.5f * tube_w, 0})),
      fog, fog, Transform::I());
    scene->instances.emplace_back( // top/bottom walls
      scene->primitives[0],
      toWorld(
        translate(scale({0.5f * tube_l, 0.5f * tube_w, 1}), {0, 0, side * 0.5f * tube_h})),
      fog, fog, Transform::I());
  }
  scene->instances.emplace_back( // emitter, normal +x (down the tube)
    scene->primitives[1],
    toWorld(translate(rotate(scale({0.5f * tube_h, 0.5f * tube_w, 1}), {0, 1, 0}, PI_2),
      {-0.5f * tube_l + 0.001f, 0, 0})),
    fog, fog, Transform::I());
  scene->instances.emplace_back( // black cap behind the one-sided emitter, closing the tube
    scene->primitives[0],
    toWorld(translate(rotate(scale({0.5f * tube_h, 0.5f * tube_w, 1}), {0, 1, 0}, PI_2),
      {-0.5f * tube_l - 0.001f, 0, 0})),
    fog, fog, Transform::I());

  scene->instances.emplace_back( // fog volume surrounding the prism and beam
    scene->primitives[2], translate(scale({8, 7.5, 1.5}), {1, -1, 1.49}), fog, vacuum,
    Transform::I());

  // aggregates
  scene->aggregates.emplace_back(std::make_unique<BVHAggregate>(scene->instances));

  return scene;
}

// *********************************************************************************************
/// @brief cornell box with a gold teapot lit by a cosine lobe ceiling area light
/// @param time cosine lobe focus power of the area light (0 = Lambertian emitter)
std::unique_ptr<Scene> goldTeapotBox(R1 time) {
  std::unique_ptr<Scene> scene       = std::make_unique<Scene>();
  const R1               focus_power = std::max(time, R1(0));

  // camera: closeup is a 2:1 view centered on the teapot that keeps the ceiling and light out
  // of frame (render at 2:1, e.g. -x 1024 -y 512); otherwise a square full view of the box
  constexpr bool closeup      = true;
  const Pnt3     from         = closeup ? Pnt3{0.03, 0.7, 3.2} : Pnt3{0, 0.95, 6};
  const Pnt3     to           = closeup ? Pnt3{0.03, 0.3, 0.1} : Pnt3{0, 0.95, 0};
  const Vec3     up           = {0, 1, 0};
  const R1       fov          = (closeup ? 32.f : 22.f) * PI / 180; // horizontal
  const R1       film_w       = 0.036f;
  const R1       focal_length = 0.5f * film_w * cos(0.5f * fov) / sin(0.5f * fov);
  const R1       focus_dist   = (to - from).norm();
  const R2       film_dim     = {film_w, closeup ? 0.5f * film_w : film_w};
  scene->camera =
    std::make_unique<PerspectiveCamera>(look(from, to, up), film_dim, focal_length, focus_dist);

  // media
  scene->media.emplace_back(std::make_unique<VacuumMedium>());
  Medium &vacuum = *scene->media[0].get();

  // geometry
  scene->geometry.push_back(std::make_unique<MeshGeometry>(
    std::make_unique<TriMesh>("./assets/meshes/teapot_solid_res96.obj")));
  scene->geometry.push_back(std::make_unique<ShapeGeometry>(std::make_unique<Plane>()));

  // materials (gold reflectivity/edge-tint from Gulbrandsen 2014)
  scene->materials.emplace_back(
    std::make_unique<Lambertian>(constTex(R3(0.725, 0.71, 0.68)))); // white
  scene->materials.emplace_back(
    std::make_unique<Lambertian>(constTex(R3(0.63, 0.065, 0.05)))); // red
  scene->materials.emplace_back(
    std::make_unique<Lambertian>(constTex(R3(0.14, 0.45, 0.091)))); // green
  scene->materials.emplace_back(std::make_unique<Conductor>(constTex<R2>(R2(0.12f)),
    constTex(R3(0.944, 0.776, 0.373)), constTex(R3(0.998, 0.981, 0.751))));     // gold
  scene->materials.emplace_back(std::make_unique<Lambertian>(constTex(R3(0)))); // light

  // light: one-sided square facing -y; the cosine lobe is normalized so power is independent of
  // the focus power
  scene->lights.emplace_back(
    std::make_unique<AreaLight>(Radiance(R3(12, 10.5, 8.5)), false, focus_power));
  AreaLight *light = static_cast<AreaLight *>(scene->lights.back().get());

  // primitives
  scene->primitives.emplace_back(
    scene->geometry[1].get(), Surface(scene->materials[0].get(), nullptr)); // white wall
  scene->primitives.emplace_back(
    scene->geometry[1].get(), Surface(scene->materials[1].get(), nullptr)); // red wall
  scene->primitives.emplace_back(
    scene->geometry[1].get(), Surface(scene->materials[2].get(), nullptr)); // green wall
  scene->primitives.emplace_back(
    scene->geometry[0].get(), Surface(scene->materials[3].get(), nullptr)); // gold teapot
  scene->primitives.emplace_back(
    scene->geometry[1].get(), Surface(scene->materials[4].get(), light)); // area light

  // instances: cornell box spanning x[-1,1], y[0,2], z[-1,1]
  scene->instances.emplace_back( // floor (y = 0, normal +y)
    scene->primitives[0], rotate(scale({1, 1, 1}), {1, 0, 0}, -PI_2), vacuum, vacuum,
    Transform::I());
  scene->instances.emplace_back( // ceiling (y = 2, normal -y)
    scene->primitives[0], translate(rotate(scale({1, 1, 1}), {1, 0, 0}, PI_2), {0, 2, 0}),
    vacuum, vacuum, Transform::I());
  scene->instances.emplace_back( // back wall (z = -1, normal +z)
    scene->primitives[0], translate(scale({1, 1, 1}), {0, 1, -1}), vacuum, vacuum,
    Transform::I());
  scene->instances.emplace_back( // left wall (x = -1, red, normal +x)
    scene->primitives[1], translate(rotate(scale({1, 1, 1}), {0, 1, 0}, PI_2), {-1, 1, 0}),
    vacuum, vacuum, Transform::I());
  scene->instances.emplace_back( // right wall (x = 1, green, normal -x)
    scene->primitives[2], translate(rotate(scale({1, 1, 1}), {0, 1, 0}, -PI_2), {1, 1, 0}),
    vacuum, vacuum, Transform::I());
  scene->instances.emplace_back( // teapot on the floor, z-up to y-up, turned toward the camera
    scene->primitives[3],
    translate(
      rotate(rotate(scale({0.2}), {1, 0, 0}, -PI_2), {0, 1, 0}, -PI / 6), {-0.05, 0, 0.1}),
    vacuum, vacuum, Transform::I());
  scene->instances.emplace_back( // area light (y = 1.99, normal -y)
    scene->primitives[4],
    translate(rotate(scale({0.3, 0.3, 1}), {1, 0, 0}, PI_2), {0, 1.99, 0}), vacuum, vacuum,
    Transform::I());

  // aggregates
  scene->aggregates.emplace_back(std::make_unique<GroupAggregate>(scene->instances));

  return scene;
}

} // namespace eos
