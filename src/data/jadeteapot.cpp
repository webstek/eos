// *********************************************************************************************
/// @file jadeteapot.cpp
/// @version 0.2
/// @date 2026-11-19
/// @author Kyle Webster
/// @brief jade carver's bench scene, block-out version (shape placeholders, constant materials)
/// @details conventions: 1 unit = 1 cm, +y up, desk top at y = 0, camera on +z looking to -z
// *********************************************************************************************

#include "base/rng.hpp"
#include "base/sampling.hpp"
#include "data/testscenes.hpp"

#include <cmath>
#include <map>
#include <memory>
#include <utility>

namespace eos {

namespace {

// *********************************************************************************************
/// @section scene constants (all tunables live here)

// global
constexpr R1     EPS            = 0.01f; ///< gap between touching closed boundaries
constexpr R1     DEG            = PI / 180;
constexpr u64    SEED           = 555555;
constexpr size_t MAX_PRIMITIVES = 256; ///< instances hold raw pointers into scene->primitives

// prop toggles
constexpr bool ENABLE_DUST_MEDIUM    = true;
constexpr bool ENABLE_DUST_PARTICLES = false;
constexpr bool ENABLE_WALL           = true;
constexpr bool ENABLE_LAMP           = true;
constexpr bool ENABLE_FILL           = true;
constexpr bool ENABLE_DESK           = true;
constexpr bool ENABLE_TEAPOT         = true;
constexpr bool ENABLE_RIND           = true;
constexpr bool ENABLE_PAPER_STACK    = true;
constexpr bool ENABLE_GLASS_CUBE     = true;
constexpr bool ENABLE_PENCIL         = true;
constexpr bool ENABLE_DISH           = true;
constexpr bool ENABLE_CALIPERS       = true;  // priority 2
constexpr bool ENABLE_TOOL_ROLL      = true;  // priority 2
constexpr bool ENABLE_RAG            = true;  // priority 2
constexpr bool ENABLE_DRILL_CORE     = false; // priority 2
constexpr bool ENABLE_TEACUP         = true;  // priority 2
constexpr bool ENABLE_POWDER         = false; // priority 2, off: GroupAggregate is O(instances)

// assets
constexpr const char *TEAPOT_OBJ        = "./assets/teapot_solid_res96.obj";
constexpr R1          TEAPOT_OBJ_LENGTH = 6.43f; ///< handle to spout tip in obj units (z-up)

// teapot / jade
constexpr R3 TEAPOT_POS         = {9, 0, 5};
constexpr R1 TEAPOT_LENGTH      = 22;        ///< spout tip to handle, gives ~11 cm height
constexpr R1 TEAPOT_YAW         = -20 * DEG; ///< spout toward +x and slightly toward camera
constexpr R1 JADE_IOR           = 1.66f;
constexpr R1 JADE_ALPHA         = 0.1f;
constexpr R1 JADE_FROSTED_ALPHA = 0.35f;
constexpr R3 JADE_SIGMA_A       = {0.45f, 0.14f, 0.55f};
constexpr R1 JADE_SIGMA_S       = 1.0f;
constexpr R1 JADE_G             = 0.6f;

// rind (placeholder: flattened ellipsoid under the teapot + a block wrapping the back-left)
constexpr R3 RIND_ALBEDO     = {0.30f, 0.27f, 0.22f};
constexpr R1 RIND_BASE_R     = 7.0f;
constexpr R1 RIND_BASE_H     = 1.5f;
constexpr R1 RIND_WRAP_ANGLE = 240 * DEG; ///< xz-angle of the wrap, measured from +x
constexpr R1 RIND_WRAP_R_IN  = 7.2f;      ///< > body radius below RIND_WRAP_TOP
constexpr R1 RIND_WRAP_T     = 4.0f;
constexpr R1 RIND_WRAP_LEN   = 8.0f;
constexpr R1 RIND_WRAP_TOP   = 3.9f; ///< kept below the handle's lower attachment
constexpr R1 TEAPOT_BASE_Y   = RIND_BASE_H + 2 * EPS;

// camera
constexpr R3 CAM_FROM          = {20, 16, 72};
constexpr R3 CAM_TO            = {4, 6, 0};
constexpr R1 CAM_VFOV          = 35 * DEG;
constexpr R1 CAM_ASPECT        = 16.f / 9;
constexpr R1 CAM_FILM_W        = 3.6f; ///< cm, only ratios matter except for the aperture
constexpr R1 CAM_APERTURE_DIAM = 0.0f; ///< normally 2, set to 0 for no DoF
constexpr R3 CAM_FOCUS_POINT   = TEAPOT_POS + R3(0, 7, 7); ///< front of the teapot

// room dust (heterogeneous medium filling the room box)
constexpr R3  DUST_LO      = {-100, -40, -45 + EPS}; ///< bounded by the back wall
constexpr R3  DUST_HI      = {100, 130, 110};
constexpr R1  DUST_SIGMA_T = 0.01f;
constexpr R1  DUST_ALBEDO  = 0.9f;
constexpr R1  DUST_G       = 0.6f;
constexpr R1  DUST_MOD     = 0.9f;      ///< density in [1 - mod, 1 + mod]
constexpr R1  DUST_FEATURE = 40.0f;     ///< noise feature size (cm)
constexpr R3  DUST_OFFSET  = {0, 0, 0}; ///< noise lookup offset for later advection
constexpr u32 DUST_MAJ_RES = 8;

// dust particles
constexpr u32 DUST_N_SPECKS       = 300;
constexpr R1  DUST_SPECK_R_MIN    = 0.03f;
constexpr R1  DUST_SPECK_R_MAX    = 0.1f;
constexpr u32 DUST_N_FIBERS       = 30;
constexpr R1  DUST_FIBER_HALF_MIN = 0.15f;
constexpr R1  DUST_FIBER_HALF_MAX = 0.4f;
constexpr R1  DUST_FIBER_R        = 0.008f;
constexpr R1  DUST_SHAFT_FRACTION = 0.8f;
constexpr R1  DUST_SHAFT_RADIUS   = 10.0f;
constexpr R1  DUST_PARTICLE_MIN_Y = 14.0f; ///< keeps particles above the teapot and props
constexpr R3  DUST_SCATTER_LO     = {-40, 14, -40};
constexpr R3  DUST_SCATTER_HI     = {40, 45, 30};

// back wall with window
constexpr R1 WALL_Z      = -45;
constexpr R1 WALL_T      = 5;
constexpr R1 WALL_LO_X   = -300; ///< wide/tall so the sun can only enter through the window
constexpr R1 WALL_HI_X   = 150;
constexpr R1 WALL_LO_Y   = -60;
constexpr R1 WALL_HI_Y   = 300;
constexpr R3 WALL_ALBEDO = {0.55f, 0.53f, 0.50f};

// sun window: an open rectangular hole in the back wall (no glass, no mullion). Its center is
// derived from the sun direction and SUN_PATCH_CENTER in layout()
constexpr R1 WINDOW_W = 34; ///< along x
constexpr R1 WINDOW_H = 42; ///< along y: patch length = H / tan(elevation) along azimuth

// sun shaft
constexpr R3 SUN_COLOR          = {0.85f, 0.93f, 1.0f};
constexpr R1 SUN_RADIANCE       = 4000;
constexpr R1 SUN_ANGULAR_RADIUS = 1 * DEG;
constexpr R1 SUN_DIST           = 500; ///< emitter distance behind the window
constexpr R1 SUN_ELEVATION      = 47 * DEG;
constexpr R2 SUN_AZIMUTH        = {0.67f, 0.82f}; ///< xz travel direction: from back-left
constexpr R3 SUN_PATCH_CENTER   = {15, 0, 8};     ///< desk point between teapot and pencil

// fill light: large one-sided rectangle behind and above the camera (outside the dust box)
constexpr R3 FILL_CENTER   = {25, 120, 70};
constexpr R3 FILL_TARGET   = {0, 5, 40};
constexpr R2 FILL_HALF     = {40, 40};
constexpr R3 FILL_COLOR    = {1.0f, 0.77f, 0.42f};
constexpr R1 FILL_RADIANCE = 1.2f;

// desk lamp
constexpr R3 LAMP_COLOR     = {1.0f, 0.62f, 0.30f};
constexpr R1 LAMP_RADIANCE  = 400;
constexpr R1 LAMP_BULB_R    = 1.2f;
constexpr R3 LAMP_HEAD      = {12, 20, -28};
constexpr R3 LAMP_BASE      = {18, 0, -28};
constexpr R3 LAMP_AIM       = {-2, 4, 8}; ///< between cube and teapot, toward the camera
constexpr R3 LAMP_BASE_SIZE = {8, 1, 8};
constexpr R1 LAMP_POST_W    = 0.8f;
constexpr R1 LAMP_POST_TOP  = 36.1f;
constexpr R1 LAMP_ARM_H     = 0.6f;
constexpr R1 SHADE_HALF     = 2.5f; ///< half-width of the (square) shade tube
constexpr R1 SHADE_BACK     = 2.0f; ///< shade extents along the lamp axis, -z toward the cube
constexpr R1 SHADE_FRONT    = -5.0f;
constexpr R1 SHADE_ALPHA    = 0.3f;
constexpr R3 BRASS_COLOR    = {0.91f, 0.78f, 0.42f};
constexpr R3 BRASS_TINT     = {0.96f, 0.89f, 0.65f};

// desk
constexpr R3 DESK_SIZE   = {160, 5, 80};
constexpr R3 DESK_ALBEDO = {0.07f, 0.045f, 0.03f};

// paper stack
constexpr R3  PAPER_CENTER     = {-20, 0, 6};
constexpr u32 PAPER_COUNT      = 7;
constexpr R1  PAPER_W          = 21;
constexpr R1  PAPER_L          = 29.7f;
constexpr R1  PAPER_T          = 0.1f;
constexpr R1  PAPER_MAX_ROT    = 6 * DEG;
constexpr R1  PAPER_MAX_OFFSET = 1.5f;
constexpr u32 PAPER_SLID_IDX   = 4; ///< just under the two sketch sheets
constexpr R1  PAPER_SLID_DIST  = 5; ///< slide along the horizontal lamp->cube direction
constexpr R3  PAPER_ALBEDO     = {0.8f, 0.8f, 0.8f};
constexpr R3  SKETCH_ALBEDO    = {0.82f, 0.83f, 0.80f};

// glass cube
constexpr R3 CUBE_POS   = {-16, 0, 2}; ///< y is set from the stack height
constexpr R1 CUBE_SIZE  = 5;
constexpr R1 CUBE_YAW   = 12 * DEG;
constexpr R1 CUBE_IOR   = 1.52f;
constexpr R1 CUBE_ALPHA = 0.01f;

// glass teapot paperweight (replaces the cube when TEAPOT_PAPERWEIGHT is set)
constexpr bool TEAPOT_PAPERWEIGHT = false;
constexpr R1   PAPERWEIGHT_LENGTH = 9; ///< spout tip to handle, ~4.5 cm tall
constexpr R1   PAPERWEIGHT_YAW    = 30 * DEG;

// pencil
constexpr R3 PENCIL_POS   = {-5, 0, 5};
constexpr R1 PENCIL_LEN   = 14;
constexpr R1 PENCIL_D     = 0.8f;
constexpr R1 PENCIL_YAW   = 75 * DEG;
constexpr R2 PENCIL_ALPHA = {0.08f, 0.4f};
constexpr R3 PENCIL_COLOR = {0.60f, 0.60f, 0.62f};

// slurry dish
constexpr R3 DISH_POS       = {30, 0, 10};
constexpr R1 DISH_W         = 17;
constexpr R1 DISH_BOTTOM_T  = 0.4f;
constexpr R1 DISH_WALL_T    = 0.3f;
constexpr R1 DISH_WALL_H    = 2.0f;
constexpr R1 DISH_IOR       = 1.5f;
constexpr R1 SLURRY_DEPTH   = 1.2f;
constexpr R1 SLURRY_IOR     = 1.33f;
constexpr R3 SLURRY_SIGMA_A = {0.05f, 0.02f, 0.06f};
constexpr R1 SLURRY_SIGMA_S = 6;
constexpr R1 SLURRY_G       = 0.1f;

// calipers
constexpr R3 CALIPERS_POS   = {-9, 0, 30}; ///< front-left: left of the tool roll
constexpr R1 CALIPERS_YAW   = 50 * DEG;
constexpr R3 CALIPERS_BEAM  = {15, 0.3f, 1.2f};
constexpr R3 CALIPERS_JAW   = {1, 0.3f, 4};
constexpr R1 CALIPERS_ALPHA = 0.2f;

// tool roll + files
constexpr R3  TOOLROLL_POS    = {16, 0, 31}; ///< front-center, left part in the sun patch
constexpr R3  TOOLROLL_SIZE   = {30, 0.6f, 14};
constexpr R1  TOOLROLL_YAW    = 0;
constexpr R3  TOOLROLL_ALBEDO = {0.18f, 0.09f, 0.05f};
constexpr u32 FILE_COUNT      = 5;
constexpr R3  FILE_SIZE       = {18, 0.25f, 0.9f};
constexpr R1  FILE_SPACING    = 2;
constexpr R1  FILE_ALPHA      = 0.3f;
constexpr R3  STEEL_COLOR     = {0.56f, 0.57f, 0.58f};

// rag
constexpr R3 RAG_POS    = {32, 0, -10}; ///< just behind the lapping dish
constexpr R3 RAG_HALF   = {9, 0.6f, 7};
constexpr R1 RAG_YAW    = 15 * DEG;
constexpr R3 RAG_ALBEDO = {0.42f, 0.50f, 0.38f};

// drill core plug
constexpr R3 CORE_POS = {16, 0, 9};
constexpr R1 CORE_LEN = 3;
constexpr R1 CORE_D   = 1.5f;
constexpr R1 CORE_YAW = 10 * DEG;

// teacup blank
constexpr R3 TEACUP_POS  = {-8, 0, -16};
constexpr R3 TEACUP_HALF = {3, 2.5f, 3};

// stone powder
constexpr u32 POWDER_COUNT  = 400;
constexpr R1  POWDER_R_IN   = 7.4f;
constexpr R1  POWDER_R_OUT  = 13;
constexpr R1  POWDER_D_MIN  = 0.08f;
constexpr R1  POWDER_D_MAX  = 0.2f;
constexpr R1  POWDER_T      = 0.02f;
constexpr R3  POWDER_ALBEDO = {0.70f, 0.80f, 0.68f};

// *********************************************************************************************
/// @section asset manifest (final assets; everything is a Shape placeholder for now)

struct AssetEntry {
  const char *path;        ///< expected file
  const char *description; ///< what the real asset should be
  R3          size_cm;     ///< target bounding size (x, y, z)
  const char *material;    ///< material it uses
  bool        closed;      ///< must be watertight
  bool        uvs;         ///< needs texture coordinates
};

[[maybe_unused]] constexpr AssetEntry ASSET_MANIFEST[] = {
  {"assets/jade/teapot_body.obj", "thick-walled partially carved Utah teapot body (interior)",
    {22, 9, 14}, "jade (Dielectric + jade medium)", true, true},
  {"assets/jade/teapot_lid.obj", "separate lid with knob, EPS gap to body", {8, 3, 8}, "jade",
    true, true},
  {"assets/jade/rind.obj", "rough block with teapot-shaped cavity (boolean, EPS gap)",
    {24, 5, 20}, "rind (Lambertian + albedo tex)", true, true},
  {"assets/textures/rind_albedo.png", "brown-grey weathered jade skin", {0}, "rind", false,
    false},
  {"assets/textures/jade_roughness.png", "GGX alpha 0.35 at rind edge -> 0.03 over 1.5 cm", {0},
    "jade", false, false},
  {"assets/desk.obj", "rough dark wood slab, mild displacement", {160, 5, 80},
    "wood (Lambertian + albedo tex)", true, true},
  {"assets/textures/desk_wood_albedo.png", "dark wood grain, albedo 0.04-0.08", {0}, "wood",
    false, false},
  {"assets/wall_window.obj", "wall slab with 28x36 opening and cross mullion", {450, 360, 5},
    "plaster (Lambertian)", true, false},
  {"assets/paper_sheet.obj", "A4 sheet, thin box", {21, 0.1f, 29.7f}, "paper (Lambertian)",
    true, true},
  {"assets/textures/graph_paper_sketch.png",
    "graph paper, pencil teapot side profile, spout top view, control dots, 'x0.75' note", {0},
    "sketch paper", false, false},
  {"assets/glass_cube_rippled.obj", "subdivided cube, sine-displaced faces", {5, 5, 5},
    "glass (Dielectric a=0.01)", true, false},
  {"assets/pencil.obj", "hexagonal mechanical pencil, uv u along barrel for anisotropy",
    {14, 0.8f, 0.8f}, "brushed metal (Conductor)", true, true},
  {"assets/dish_glass.obj", "shallow round glass dish", {9, 2.4f, 9}, "dish glass", true,
    false},
  {"assets/dish_slurry.obj", "liquid volume, EPS gap from dish walls", {8.4f, 1.2f, 8.4f},
    "slurry (Dielectric + scattering medium)", true, false},
  {"assets/lamp_shade.obj", "open conical brass shade", {7, 7, 7}, "brass (Conductor)", false,
    false},
  {"assets/lamp_arm.obj", "lamp base, post and arm", {10, 37, 10}, "brass", true, false},
  {"assets/calipers.obj", "brass vernier calipers", {15, 0.3f, 5}, "brass", true, false},
  {"assets/tool_roll.obj", "unrolled leather tool roll", {30, 0.6f, 14}, "leather", true, true},
  {"assets/steel_file.obj", "thin steel needle file", {18, 0.25f, 0.9f}, "steel (Conductor)",
    true, true},
  {"assets/rag.obj", "crumpled rag", {18, 1.2f, 14}, "rag (Lambertian + stain tex)", true,
    true},
  {"assets/textures/rag_stain_albedo.png", "cloth with green slurry staining", {0}, "rag",
    false, false},
  {"assets/drill_core.obj", "cylinder", {3, 1.5f, 1.5f}, "jade", true, true},
  {"assets/teacup_blank.obj", "roughed-out teacup", {6, 5, 6}, "frosted jade", true, false},
  {"assets/dust_fiber.obj", "short thin curved fiber tube", {0.8f, 0.02f, 0.02f},
    "dust (Lambertian)", true, false},
  {"assets/textures/stone_powder_alpha.png", "powder decal alpha", {30, 0, 30},
    "powder (needs alpha)", false, true},
};

/// @brief heap-allocated constant texture, attenuation by default
template <typename T = Attenuation>
std::unique_ptr<Tex2D<T>> constTex(const std::type_identity_t<T> &k) {
  return std::make_unique<ConstTex<T>>(k);
}

inline R1 mix(R1 a, R1 b, R1 t) { return a + (b - a) * t; }

/// @brief rotation about +y applied to a vector
inline R3 yawVec(const R3 &v, R1 yaw) {
  return {cos(yaw) * v.x + sin(yaw) * v.z, v.y, -sin(yaw) * v.x + cos(yaw) * v.z};
}

/// @brief rotates T so that local -z points along d (pitch about x, then yaw about y)
inline Transform aim(const Transform &T, const Vec3 &d) {
  return rotate(rotate(T, {1, 0, 0}, std::asin(d.y)), {0, 1, 0}, std::atan2(-d.x, -d.z));
}

/// @brief low-frequency value-noise density for the room dust
/// @details uvw in [0,1]^3 spans the dust box; noise is evaluated in world cm + offset
class DustDensityTex : public Tex3D<Attenuation> {
  Attenuation sigma;  ///< mean coefficient
  R3          lo;     ///< world-space box min
  R3          size;   ///< world-space box size
  R3          offset; ///< lookup offset (advection)

  static R1 lattice(i32 x, i32 y, i32 z) {
    return toUnitInterval(static_cast<u32>(
      hash(static_cast<u32>(x), static_cast<u32>(y), static_cast<u32>(z), SEED)));
  }
  static R1 valueNoise(const R3 &p) {
    const R3  f = {std::floor(p.x), std::floor(p.y), std::floor(p.z)};
    const i32 x = static_cast<i32>(f.x), y = static_cast<i32>(f.y), z = static_cast<i32>(f.z);
    R3        t  = p - f;
    t            = t * t * (R3(3) - 2 * t); // smoothstep
    const R1 x00 = mix(lattice(x, y, z), lattice(x + 1, y, z), t.x);
    const R1 x10 = mix(lattice(x, y + 1, z), lattice(x + 1, y + 1, z), t.x);
    const R1 x01 = mix(lattice(x, y, z + 1), lattice(x + 1, y, z + 1), t.x);
    const R1 x11 = mix(lattice(x, y + 1, z + 1), lattice(x + 1, y + 1, z + 1), t.x);
    return mix(mix(x00, x10, t.y), mix(x01, x11, t.y), t.z);
  }

public:
  DustDensityTex(const Attenuation &_sigma, const R3 &_lo, const R3 &_size, const R3 &_offset)
      : sigma(_sigma), lo(_lo), size(_size), offset(_offset) {}

  inline Attenuation eval(const R3 &uvw) const override {
    const R3 p = (lo + uvw * size + offset) / DUST_FEATURE;
    const R1 n = 0.65f * valueNoise(p) + 0.35f * valueNoise(p * 2.03f + R3(17.1f));
    return sigma * clamp(1 - DUST_MOD, 1 + DUST_MOD * (2 * n - 1), 1 + DUST_MOD);
  }
};

/// @brief derived layout values shared by several props
struct Layout {
  Vec3 sun_dir;       ///< direction of travel of sunlight
  Pnt3 window_center; ///< sun window center on the left wall
  R1   stack_top;     ///< top of the paper stack
  Pnt3 cube_center;   ///< glass cube center
  Vec3 lamp_dir;      ///< lamp head -> LAMP_AIM
  R3   paper_slide;   ///< offset of the slid sheet
};

Layout layout() {
  Layout   l;
  const R2 az = SUN_AZIMUTH / sqrt(SUN_AZIMUTH % SUN_AZIMUTH);
  const R1 c = cos(SUN_ELEVATION), s = sin(SUN_ELEVATION);
  l.sun_dir = {c * az.x, -s, c * az.y};
  // trace back from the desk patch to the wall plane
  l.window_center =
    SUN_PATCH_CENTER + l.sun_dir * ((WALL_Z - SUN_PATCH_CENTER.z) / l.sun_dir.z);
  l.stack_top   = ENABLE_PAPER_STACK ? EPS + (PAPER_COUNT - 1) * (PAPER_T + EPS) + PAPER_T : 0;
  l.cube_center = CUBE_POS + R3(0, l.stack_top + EPS + 0.5f * CUBE_SIZE, 0);
  l.lamp_dir    = (LAMP_AIM - LAMP_HEAD).normalized();
  const R3 lc   = {l.cube_center.x - LAMP_HEAD.x, 0, l.cube_center.z - LAMP_HEAD.z};
  l.paper_slide = lc.normalized() * PAPER_SLID_DIST;
  return l;
}

/// @brief scene construction helpers
struct Builder {
  Scene        &scene;
  const Medium *vacuum = nullptr;
  const Medium *dust   = nullptr; ///< room medium: exterior of every prop inside the room
  Transform     dust_T = Transform::I();
  Geometry     *cube = nullptr, *sphere = nullptr, *plane = nullptr;
  std::map<std::pair<const Geometry *, const Material *>, Primitive *> prim_cache;

  const Medium &medium(std::unique_ptr<Medium> m) {
    scene.media.push_back(std::move(m));
    return *scene.media.back();
  }
  Material *material(std::unique_ptr<Material> m) {
    scene.materials.push_back(std::move(m));
    return scene.materials.back().get();
  }
  Material *lambertian(const R3 &albedo) {
    return material(std::make_unique<Lambertian>(constTex(albedo)));
  }
  Geometry *geometry(std::unique_ptr<Geometry> g) {
    scene.geometry.push_back(std::move(g));
    return scene.geometry.back().get();
  }
  /// @brief cached geometry+material primitive (emitters always get their own)
  Primitive &primitive(Geometry *g, Material *m, AreaLight *light = nullptr) {
    if (!light) {
      const auto it = prim_cache.find({g, m});
      if (it != prim_cache.end()) { return *it->second; }
    }
    assert(scene.primitives.size() < MAX_PRIMITIVES && "raise MAX_PRIMITIVES");
    scene.primitives.emplace_back(g, Surface(m, light));
    Primitive &p = scene.primitives.back();
    if (!light) { prim_cache[{g, m}] = &p; }
    return p;
  }
  /// @brief places p inside the room (exterior = dust)
  void place(Primitive &p, const Transform &T, const Medium &interior) {
    scene.instances.emplace_back(p, T, interior, *dust, dust_T);
  }
  void box(Material *m, const R3 &center, const R3 &size, R1 yaw = 0,
    const Medium *interior = nullptr) {
    place(primitive(cube, m), translate(rotate(scale(0.5f * size), {0, 1, 0}, yaw), center),
      interior ? *interior : *vacuum);
  }
  void ellipsoid(Material *m, const R3 &center, const R3 &half, R1 yaw = 0,
    const Medium *interior = nullptr) {
    place(primitive(sphere, m), translate(rotate(scale(half), {0, 1, 0}, yaw), center),
      interior ? *interior : *vacuum);
  }
  /// @brief axis-aligned box outside the room (vacuum on both sides)
  void boxOutside(Material *m, const R3 &lo, const R3 &hi) {
    scene.instances.emplace_back(primitive(cube, m),
      translate(scale(0.5f * (hi - lo)), 0.5f * (lo + hi)), *vacuum, *vacuum, Transform::I());
  }
};

// *********************************************************************************************
/// @section camera, room, lights

void addCamera(Builder &b) {
  const R1   film_h = CAM_FILM_W / CAM_ASPECT;
  const R1   focal  = 0.5f * film_h / std::tan(0.5f * CAM_VFOV);
  const Vec3 axis   = (CAM_TO - CAM_FROM).normalized();
  const R1   focus  = (CAM_FOCUS_POINT - CAM_FROM) % axis; // focal plane distance along axis
  const R1   f_stop = focal / CAM_APERTURE_DIAM;           // circular aperture, 2 cm diameter
  b.scene.camera    = std::make_unique<PerspectiveCamera>(
    look(CAM_FROM, CAM_TO, {0, 1, 0}), R2(CAM_FILM_W, film_h), focal, focus, f_stop);
}

/// @brief room-filling heterogeneous dust; must run before any prop is placed
void addDust(Builder &b) {
  b.dust_T = translate(scale(0.5f * (DUST_HI - DUST_LO)), 0.5f * (DUST_LO + DUST_HI));
  if (!ENABLE_DUST_MEDIUM) {
    b.dust = b.vacuum;
    return;
  }
  const R3      size = DUST_HI - DUST_LO;
  const Medium &dust = b.medium(std::make_unique<HeterogeneousMedium>(1.f, 0,
    std::make_unique<DustDensityTex>(
      Attenuation(DUST_SIGMA_T * (1 - DUST_ALBEDO)), DUST_LO, size, DUST_OFFSET),
    std::make_unique<DustDensityTex>(
      Attenuation(DUST_SIGMA_T * DUST_ALBEDO), DUST_LO, size, DUST_OFFSET),
    HenyeyGreensteinPF(DUST_G), N3(DUST_MAJ_RES)));
  b.dust             = &dust;
  assert(b.scene.primitives.size() < MAX_PRIMITIVES);
  b.scene.primitives.emplace_back(b.cube); // surfaceless medium boundary
  b.scene.instances.emplace_back(
    b.scene.primitives.back(), b.dust_T, dust, *b.vacuum, Transform::I());
}

/// @brief sun: small one-sided rectangle far behind the window subtending ~1 degree
/// TODO: portal/cone-limited emitter; this rectangle emits a full cosine lobe, so most light
/// subpaths hit the outside of the wall
void addSun(Builder &b, const Layout &l) {
  b.scene.lights.emplace_back(
    std::make_unique<AreaLight>(Radiance(SUN_RADIANCE * SUN_COLOR), false));
  AreaLight *light = static_cast<AreaLight *>(b.scene.lights.back().get());
  const R1   half  = SUN_DIST * std::tan(SUN_ANGULAR_RADIUS);
  const Pnt3 pos   = l.window_center - l.sun_dir * SUN_DIST;
  // plane emits toward local +z, so aim local -z away from the scene
  b.scene.instances.emplace_back(b.primitive(b.plane, b.lambertian(R3(0)), light),
    translate(aim(scale({half, half, 1}), -l.sun_dir), pos), *b.vacuum, *b.vacuum,
    Transform::I());
}

/// @brief back wall (outside the dust box) with an open rectangular window hole
void addWindowWall(Builder &b, const Layout &l) {
  Material *plaster = b.lambertian(WALL_ALBEDO);
  const R1  z0 = WALL_Z - WALL_T, z1 = WALL_Z;
  const R3  wc  = l.window_center;
  const R1  wx0 = wc.x - 0.5f * WINDOW_W, wx1 = wc.x + 0.5f * WINDOW_W;
  const R1  wy0 = wc.y - 0.5f * WINDOW_H, wy1 = wc.y + 0.5f * WINDOW_H;
  b.boxOutside(plaster, {WALL_LO_X, WALL_LO_Y, z0}, {wx0 - EPS, WALL_HI_Y, z1}); // left
  b.boxOutside(plaster, {wx1 + EPS, WALL_LO_Y, z0}, {WALL_HI_X, WALL_HI_Y, z1}); // right
  b.boxOutside(plaster, {wx0, WALL_LO_Y, z0}, {wx1, wy0 - EPS, z1});             // below
  b.boxOutside(plaster, {wx0, wy1 + EPS, z0}, {wx1, WALL_HI_Y, z1});             // above
}

/// @brief soft fill: one-sided rectangle behind/above the camera facing FILL_TARGET
void addFill(Builder &b) {
  b.scene.lights.emplace_back(
    std::make_unique<AreaLight>(Radiance(FILL_RADIANCE * FILL_COLOR), false));
  AreaLight *light = static_cast<AreaLight *>(b.scene.lights.back().get());
  const Vec3 d     = (FILL_TARGET - FILL_CENTER).normalized();
  // plane emits toward local +z, so aim local -z away from the target
  b.scene.instances.emplace_back(b.primitive(b.plane, b.lambertian(R3(0)), light),
    translate(aim(scale({FILL_HALF.x, FILL_HALF.y, 1}), -d), FILL_CENTER), *b.vacuum, *b.vacuum,
    Transform::I());
}

/// @brief warm sphere bulb in a brass shade aimed at the cube, on a post and arm
/// TODO: conical shade mesh; placeholder is an open square tube with a back cap
void addLamp(Builder &b, const Layout &l) {
  b.scene.lights.emplace_back(
    std::make_unique<AreaLight>(Radiance(LAMP_RADIANCE * LAMP_COLOR), false));
  AreaLight *bulb = static_cast<AreaLight *>(b.scene.lights.back().get());
  b.place(b.primitive(b.sphere, b.lambertian(R3(0)), bulb),
    translate(scale(R3(LAMP_BULB_R)), LAMP_HEAD), *b.vacuum);

  Material *brass = b.material(std::make_unique<Conductor>(
    constTex<R2>(R2(SHADE_ALPHA)), constTex(BRASS_COLOR), constTex(BRASS_TINT)));
  const R1  len   = SHADE_BACK - SHADE_FRONT;
  const R1  zc    = 0.5f * (SHADE_BACK + SHADE_FRONT);
  for (int k = 0; k < 4; ++k) { // tube walls (open planes: dust on both sides)
    Transform wall = translate(
      rotate(scale({0.5f * len, SHADE_HALF, 1}), {0, 1, 0}, -PI_2), {SHADE_HALF, 0, zc});
    wall = rotate(wall, {0, 0, 1}, k * PI_2);
    b.place(b.primitive(b.plane, brass), translate(aim(wall, l.lamp_dir), LAMP_HEAD), *b.dust);
  }
  b.place(b.primitive(b.plane, brass), // back cap
    translate(
      aim(translate(scale({SHADE_HALF, SHADE_HALF, 1}), {0, 0, SHADE_BACK}), l.lamp_dir),
      LAMP_HEAD),
    *b.dust);

  // base, post and arm (arm stops above the shade instead of connecting to it)
  b.box(brass, LAMP_BASE + R3(0, EPS + 0.5f * LAMP_BASE_SIZE.y, 0), LAMP_BASE_SIZE);
  const R1 post_y0 = LAMP_BASE_SIZE.y + 2 * EPS;
  b.box(brass, R3(LAMP_BASE.x, 0.5f * (post_y0 + LAMP_POST_TOP), LAMP_BASE.z),
    {LAMP_POST_W, LAMP_POST_TOP - post_y0, LAMP_POST_W});
  const R1 arm_x0 = LAMP_HEAD.x, arm_x1 = LAMP_BASE.x - 0.5f * LAMP_POST_W - EPS;
  b.box(brass, R3(0.5f * (arm_x0 + arm_x1), LAMP_POST_TOP - 0.5f * LAMP_ARM_H, LAMP_BASE.z),
    {arm_x1 - arm_x0, LAMP_ARM_H, LAMP_POST_W});
}

/// TODO: wood albedo texture and mild geometric roughness
void addDesk(Builder &b) {
  b.box(b.lambertian(DESK_ALBEDO), {0, -0.5f * DESK_SIZE.y, 0}, DESK_SIZE);
}

// *********************************************************************************************
/// @section hero

/// @brief repo teapot mesh, loaded once and shared by the jade teapot and glass paperweight
Geometry *teapotGeometry(Builder &b) {
  static Geometry *g     = nullptr;
  static Scene    *owner = nullptr;
  if (!g || owner != &b.scene) {
    g     = b.geometry(std::make_unique<MeshGeometry>(std::make_unique<TriMesh>(TEAPOT_OBJ)));
    owner = &b.scene;
  }
  return g;
}

/// @brief repo Utah teapot (newell, z-up, spout +x) as the jade teapot placeholder
/// TODO: separate body/lid meshes; TODO: roughness texture (frosted 0.35 -> polished 0.03 over
/// 1.5 cm from the rind edge), uniform JADE_ALPHA for now
void addTeapot(Builder &b, Material *jade, const Medium &jade_med) {
  const Transform T =
    translate(rotate(rotate(scale(R3(TEAPOT_LENGTH / TEAPOT_OBJ_LENGTH)), {1, 0, 0}, -PI_2),
                {0, 1, 0}, TEAPOT_YAW),
      TEAPOT_POS + R3(0, TEAPOT_BASE_Y, 0));
  b.place(b.primitive(teapotGeometry(b), jade), T, jade_med);
}

/// @brief placeholder rind: flattened ellipsoid under the teapot + block hugging the back-left
/// TODO: real rind mesh (block with boolean teapot cavity, EPS gap) and albedo texture
void addRind(Builder &b) {
  Material *rind = b.lambertian(RIND_ALBEDO);
  b.ellipsoid(rind, TEAPOT_POS + R3(0, EPS + 0.5f * RIND_BASE_H, 0),
    {RIND_BASE_R, 0.5f * RIND_BASE_H, RIND_BASE_R});
  const R3 dir = {cos(RIND_WRAP_ANGLE), 0, sin(RIND_WRAP_ANGLE)};
  b.box(rind,
    TEAPOT_POS + dir * (RIND_WRAP_R_IN + 0.5f * RIND_WRAP_T) +
      R3(0, EPS + 0.5f * RIND_WRAP_TOP, 0),
    {RIND_WRAP_T, RIND_WRAP_TOP, RIND_WRAP_LEN}, std::atan2(-dir.z, dir.x));
}

// *********************************************************************************************
/// @section priority 1 props

/// TODO: graph-paper sketch texture on the top two sheets (constant albedo for now)
void addPaperStack(Builder &b, const Layout &l) {
  PCG32     rng(SEED + 1);
  Material *paper  = b.lambertian(PAPER_ALBEDO);
  Material *sketch = b.lambertian(SKETCH_ALBEDO);
  for (u32 i = 0; i < PAPER_COUNT; ++i) {
    const R1 yaw = (2 * rng.flt() - 1) * PAPER_MAX_ROT;
    R3       off = {
      (2 * rng.flt() - 1) * PAPER_MAX_OFFSET, 0, (2 * rng.flt() - 1) * PAPER_MAX_OFFSET};
    if (i == PAPER_SLID_IDX) { off += l.paper_slide; }
    const R1 y = EPS + i * (PAPER_T + EPS) + 0.5f * PAPER_T; // EPS-separated layers
    b.box(i + 2 >= PAPER_COUNT ? sketch : paper, PAPER_CENTER + off + R3(0, y, 0),
      {PAPER_W, PAPER_T, PAPER_L}, yaw);
  }
}

/// TODO: rippled (sine-displaced, subdivided) cube mesh
void addGlassCube(Builder &b, const Layout &l) {
  const Medium &glass = b.medium(std::make_unique<NonScatteringMedium>(CUBE_IOR, 0, 0, 0));
  Material     *mat   = b.material(std::make_unique<Dielectric>(constTex<R2>(R2(CUBE_ALPHA))));
  if (TEAPOT_PAPERWEIGHT) { // solid glass teapot resting on the stack in place of the cube
    const Transform T = translate(
      rotate(rotate(scale(R3(PAPERWEIGHT_LENGTH / TEAPOT_OBJ_LENGTH)), {1, 0, 0}, -PI_2),
        {0, 1, 0}, PAPERWEIGHT_YAW),
      R3(l.cube_center.x, l.stack_top + EPS, l.cube_center.z));
    b.place(b.primitive(teapotGeometry(b), mat), T, glass);
    return;
  }
  b.box(mat, l.cube_center, R3(CUBE_SIZE), CUBE_YAW, &glass);
}

/// TODO: hexagonal barrel mesh with uvs along the barrel (anisotropic alpha is supported)
void addPencil(Builder &b) {
  Material *metal = b.material(std::make_unique<Conductor>(
    constTex<R2>(PENCIL_ALPHA), constTex(PENCIL_COLOR), constTex(PENCIL_COLOR)));
  b.box(metal, PENCIL_POS + R3(0, EPS + 0.5f * PENCIL_D, 0), {PENCIL_LEN, PENCIL_D, PENCIL_D},
    PENCIL_YAW);
}

/// @brief square glass dish (5 EPS-separated slabs) holding a slurry volume
/// TODO: round dish mesh
void addDish(Builder &b) {
  const Medium &glass  = b.medium(std::make_unique<NonScatteringMedium>(DISH_IOR, 0, 0, 0));
  const Medium &slurry = b.medium(std::make_unique<HomogenousMedium>(SLURRY_IOR, 0,
    Attenuation(SLURRY_SIGMA_A), Attenuation(SLURRY_SIGMA_S), 0, HenyeyGreensteinPF(SLURRY_G)));
  Material     *smooth = b.material(std::make_unique<DeltaDielectric>());

  const R1 W = DISH_W, T = DISH_WALL_T, H = DISH_WALL_H;
  b.box(
    smooth, DISH_POS + R3(0, EPS + 0.5f * DISH_BOTTOM_T, 0), {W, DISH_BOTTOM_T, W}, 0, &glass);
  const R1 y0 = EPS + DISH_BOTTOM_T + EPS; // walls and slurry start above the bottom
  const R1 wc = 0.5f * W - 0.5f * T;
  for (R1 s : {-1.f, 1.f}) {
    b.box(smooth, DISH_POS + R3(0, y0 + 0.5f * H, s * wc), {W, H, T}, 0, &glass);
    b.box(
      smooth, DISH_POS + R3(s * wc, y0 + 0.5f * H, 0), {T, H, W - 2 * T - 2 * EPS}, 0, &glass);
  }
  const R1 inner = W - 2 * T - 2 * EPS;
  b.box(smooth, DISH_POS + R3(0, y0 + 0.5f * SLURRY_DEPTH, 0), {inner, SLURRY_DEPTH, inner}, 0,
    &slurry);
}

// *********************************************************************************************
/// @section priority 2 props

void addCalipers(Builder &b) {
  Material *brass = b.material(std::make_unique<Conductor>(
    constTex<R2>(R2(CALIPERS_ALPHA)), constTex(BRASS_COLOR), constTex(BRASS_TINT)));
  const R3  base  = CALIPERS_POS + R3(0, EPS + 0.5f * CALIPERS_BEAM.y, 0);
  b.box(brass, base, CALIPERS_BEAM, CALIPERS_YAW);
  const R1 jz = 0.5f * CALIPERS_BEAM.z + EPS + 0.5f * CALIPERS_JAW.z;
  for (R1 jx : {0.5f * (CALIPERS_BEAM.x - CALIPERS_JAW.x), -1.f}) { // fixed + sliding jaw
    b.box(brass, base + yawVec({jx, 0, jz}, CALIPERS_YAW), CALIPERS_JAW, CALIPERS_YAW);
  }
}

void addToolRoll(Builder &b) {
  b.box(b.lambertian(TOOLROLL_ALBEDO), TOOLROLL_POS + R3(0, EPS + 0.5f * TOOLROLL_SIZE.y, 0),
    TOOLROLL_SIZE, TOOLROLL_YAW);
  Material *steel = b.material(std::make_unique<Conductor>(
    constTex<R2>(R2(FILE_ALPHA)), constTex(STEEL_COLOR), constTex(STEEL_COLOR)));
  const R1  y     = EPS + TOOLROLL_SIZE.y + EPS + 0.5f * FILE_SIZE.y;
  for (u32 i = 0; i < FILE_COUNT; ++i) {
    const R1 z = (i - 0.5f * (FILE_COUNT - 1)) * FILE_SPACING;
    b.box(steel, TOOLROLL_POS + R3(0, y, 0) + yawVec({0, 0, z}, TOOLROLL_YAW), FILE_SIZE,
      TOOLROLL_YAW);
  }
}

/// TODO: crumpled rag mesh + green stain albedo texture
void addRag(Builder &b) {
  b.ellipsoid(
    b.lambertian(RAG_ALBEDO), RAG_POS + R3(0, EPS + RAG_HALF.y, 0), RAG_HALF, RAG_YAW);
}

/// TODO: cylinder mesh (ellipsoid placeholder)
void addDrillCore(Builder &b, Material *jade, const Medium &jade_med) {
  b.ellipsoid(jade, CORE_POS + R3(0, EPS + 0.5f * CORE_D, 0),
    {0.5f * CORE_LEN, 0.5f * CORE_D, 0.5f * CORE_D}, CORE_YAW, &jade_med);
}

void addTeacup(Builder &b, Material *frosted_jade, const Medium &jade_med) {
  b.ellipsoid(
    frosted_jade, TEACUP_POS + R3(0, EPS + TEACUP_HALF.y, 0), TEACUP_HALF, 0, &jade_med);
}

/// @brief stone powder as tiny flat discs around the teapot base
/// TODO: alpha-textured decal (no alpha support); discs may overlap each other
void addPowder(Builder &b) {
  PCG32     rng(SEED + 3);
  Material *powder = b.lambertian(POWDER_ALBEDO);
  for (u32 n = 0, tries = 0; n < POWDER_COUNT && tries < 20 * POWDER_COUNT; ++tries) {
    const R1 r    = sqrt(mix(sqr(POWDER_R_IN), sqr(POWDER_R_OUT), rng.flt()));
    const R1 phi  = TWO_PI * rng.flt();
    const R3 p    = TEAPOT_POS + R3(r * cos(phi), 0, r * sin(phi));
    const R1 dphi = abs(std::remainder(phi - RIND_WRAP_ANGLE, TWO_PI));
    if (dphi < 35 * DEG && r < RIND_WRAP_R_IN + RIND_WRAP_T + 1) { continue; } // rind wrap
    if (ENABLE_DRILL_CORE && (p - CORE_POS).norm() < CORE_LEN) { continue; }   // drill core
    const R1 d = mix(POWDER_D_MIN, POWDER_D_MAX, rng.flt());
    b.ellipsoid(powder, p + R3(0, EPS + 0.5f * POWDER_T, 0), {d, 0.5f * POWDER_T, d});
    ++n;
  }
}

// *********************************************************************************************
/// @section dust particles

/// @brief deterministic white specks and fibers, mostly inside the sun shaft
/// TODO: curved fibers (straight thin ellipsoids now); instancing; specks may overlap each
/// other
void addDustParticles(Builder &b, const Layout &l) {
  PCG32       rng(SEED + 2);
  Material   *white = b.lambertian(R3(0.8f));
  const Basis shaft = orthoBasis(l.sun_dir);

  auto valid = [](const Pnt3 &p) {
    if (p.y < DUST_PARTICLE_MIN_Y || p.z < DUST_LO.z + 1 || p.x < DUST_LO.x + 1) {
      return false;
    }
    if ((p - LAMP_HEAD).norm() < 9) { return false; } // lamp head
    if (p.x > LAMP_HEAD.x - 3 && p.x < LAMP_BASE.x + 3 && abs(p.z - LAMP_BASE.z) < 3) {
      return false; // post + arm
    }
    return true;
  };
  auto sample = [&](Pnt3 &p) {
    for (int tries = 0; tries < 64; ++tries) {
      if (rng.flt() < DUST_SHAFT_FRACTION) {
        const R1 t   = 0.1f + 0.75f * rng.flt();
        const R1 r   = DUST_SHAFT_RADIUS * rng.flt(); // linear in r: denser near the axis
        const R1 phi = TWO_PI * rng.flt();
        p            = l.window_center + t * (SUN_PATCH_CENTER - l.window_center) +
                       shaft.e0 * (r * cos(phi)) + shaft.e1 * (r * sin(phi));
      } else {
        p = DUST_SCATTER_LO +
            R3(rng.flt(), rng.flt(), rng.flt()) * (DUST_SCATTER_HI - DUST_SCATTER_LO);
      }
      if (valid(p)) { return true; }
    }
    return false;
  };

  Pnt3 p;
  for (u32 i = 0; i < DUST_N_SPECKS; ++i) {
    if (!sample(p)) { continue; }
    b.place(b.primitive(b.sphere, white),
      translate(scale(R3(mix(DUST_SPECK_R_MIN, DUST_SPECK_R_MAX, rng.flt()))), p), *b.vacuum);
  }
  for (u32 i = 0; i < DUST_N_FIBERS; ++i) {
    if (!sample(p)) { continue; }
    const R1   half  = mix(DUST_FIBER_HALF_MIN, DUST_FIBER_HALF_MAX, rng.flt());
    const Vec3 axis  = sampleUnitSphereUniform(R2(rng.flt(), rng.flt()));
    const R1   angle = TWO_PI * rng.flt();
    b.place(b.primitive(b.sphere, white),
      translate(rotate(scale({half, DUST_FIBER_R, DUST_FIBER_R}), axis, angle), p), *b.vacuum);
  }
}

} // namespace

// *********************************************************************************************
/// @brief jade carver's bench: partially carved jade teapot lit by a dusty sun shaft and a warm
/// desk lamp that throws a glass-cube caustic onto graph paper (block-out with shapes)
std::unique_ptr<Scene> jadeTeapot(R1 /*time*/) {
  std::unique_ptr<Scene> scene = std::make_unique<Scene>();
  scene->primitives.reserve(MAX_PRIMITIVES); // instances point into this vector

  Builder b{*scene};
  b.vacuum       = &b.medium(std::make_unique<VacuumMedium>());
  b.cube         = b.geometry(std::make_unique<ShapeGeometry>(std::make_unique<Cube>()));
  b.sphere       = b.geometry(std::make_unique<ShapeGeometry>(std::make_unique<Sphere>()));
  b.plane        = b.geometry(std::make_unique<ShapeGeometry>(std::make_unique<Plane>()));
  const Layout l = layout();

  addCamera(b);
  addDust(b); // sets the exterior medium of every prop
  addSun(b, l);
  if (ENABLE_FILL) { addFill(b); }

  // shared jade
  const Medium &jade_med = b.medium(std::make_unique<HomogenousMedium>(JADE_IOR, 0,
    Attenuation(JADE_SIGMA_A), Attenuation(JADE_SIGMA_S), 0, HenyeyGreensteinPF(JADE_G)));
  Material     *jade = b.material(std::make_unique<Dielectric>(constTex<R2>(R2(JADE_ALPHA))));
  Material     *jade_frosted =
    b.material(std::make_unique<Dielectric>(constTex<R2>(R2(JADE_FROSTED_ALPHA))));

  if (ENABLE_WALL) { addWindowWall(b, l); }
  if (ENABLE_LAMP) { addLamp(b, l); }
  if (ENABLE_DESK) { addDesk(b); }
  if (ENABLE_TEAPOT) { addTeapot(b, jade, jade_med); }
  if (ENABLE_RIND) { addRind(b); }
  if (ENABLE_PAPER_STACK) { addPaperStack(b, l); }
  if (ENABLE_GLASS_CUBE) { addGlassCube(b, l); }
  if (ENABLE_PENCIL) { addPencil(b); }
  if (ENABLE_DISH) { addDish(b); }
  if (ENABLE_CALIPERS) { addCalipers(b); }
  if (ENABLE_TOOL_ROLL) { addToolRoll(b); }
  if (ENABLE_RAG) { addRag(b); }
  if (ENABLE_DRILL_CORE) { addDrillCore(b, jade, jade_med); }
  if (ENABLE_TEACUP) { addTeacup(b, jade_frosted, jade_med); }
  if (ENABLE_POWDER) { addPowder(b); }
  if (ENABLE_DUST_PARTICLES) { addDustParticles(b, l); }

  scene->aggregates.emplace_back(std::make_unique<GroupAggregate>(scene->instances));
  return scene;
}

} // namespace eos
