#pragma once

#include <raylib.h>

constexpr int SCREEN_WIDTH  = 1350;
constexpr int SCREEN_HEIGHT = 1050;

constexpr int GALAXY_COUNT = 5;
constexpr int STARS_PER_GALAXY = 100;
constexpr int NEUTRONSTARS_PER_GALAXY = 35;
constexpr int NEBULAS_PER_GALAXY = 20;

constexpr float CORE_MASS = 1850000.0f;
constexpr float GALAXY_R_MIN = 10000.0f;
constexpr float GALAXY_R_MAX = 50000.0f;

constexpr int NEBULA_LIMIT = GALAXY_COUNT * NEBULAS_PER_GALAXY;
constexpr float NEBULA_BASE_RADIUS = 50.0f;
constexpr float NEBULA_MAX_RADIUS  = 145.0f;

constexpr int NEUTRONSTAR_LIMIT = GALAXY_COUNT * NEUTRONSTARS_PER_GALAXY;
constexpr float NEUTRONSTAR_BASE_RADIUS = 0.15f;
constexpr float NEUTRONSTAR_MAX_RADIUS  = 4.0f;

constexpr int STAR_LIMIT = GALAXY_COUNT * STARS_PER_GALAXY;
constexpr float STAR_BASE_RADIUS = 18.0f;
constexpr float STAR_MAX_RADIUS  = 185.0f;

constexpr int PLANET_LIMIT = 6;
constexpr int ROGUE_PLANET_LIMIT = 1540;
constexpr float GAS_PLANET_BASE_RADIUS = 0.45f;
constexpr float GAS_PLANET_MAX_RADIUS  = 0.95f;

constexpr float ROCKY_PLANET_BASE_RADIUS = 0.15f;
constexpr float ROCKY_PLANET_MAX_RADIUS  = 0.55f;

constexpr int MOON_LIMIT = 5;
constexpr float MOON_BASE_RADIUS = 0.025f;
constexpr float MOON_MAX_RADIUS = 0.10f;

constexpr int ASTEROID_LIMIT = 15;
constexpr float ASTEROID_BASE_RADIUS = 0.001f;
constexpr float ASTEROID_MAX_RADIUS  = 0.0249f;

constexpr int MAX_SUPERNOVAS = 32;
constexpr int MAX_LENSES = 8;

constexpr float SUPERNOVA_MAX_SCALE = 150.0f;
constexpr const char* SUPERNOVA_CLOUD_FILE = "resources/meshes/supernova_cloud.bin";

constexpr float FLAT_PLANE = 0.0f;

constexpr float SIM_SPEED_OF_LIGHT = 2000.0f;
constexpr float GRAVITY_G = 65.0f;
constexpr float GRAVITY_SOFTEN = 1.35f; // squared, keep that in mind
constexpr float LABEL_MAX_DEPTH = 950.0f;   // labels disappear outside of this range

constexpr int CHUNK_LOAD_MULTIPLIER = 2;

constexpr float SUN_MASS = STAR_BASE_RADIUS*5.5;
constexpr float SUN_RADIUS = STAR_BASE_RADIUS;

constexpr float G_YEAR = 10000.0f;

extern float CAMERA_SPEED;
extern float view_out;
extern float start_y;
extern Color HORIZON_YELLOW;
