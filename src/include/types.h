#pragma once

#include <raylib.h>
#include <vector>
#include <variant>
#include <unordered_map>
#include <cstdio>
#include <cstdint>

#include "config.h"
#include "tween.h"

extern float view_out;
extern float start_y;

struct Asteroid;
struct Moon;
struct RockyPlanet;
struct GasPlanet;
struct Star;
struct NeutronStar;
struct Nebula;

const int CHUNK_SIZE = 12050;
extern Texture2D* starTexture;
extern Texture2D* planetTexture;

struct ChunkCoord {
    int32_t x, y, z;

    bool operator==(const ChunkCoord& other) const {
        return x == other.x && y == other.y && z == other.z;
    }
};

struct ChunkCoordHash {
    size_t operator()(const ChunkCoord& c) const {
        size_t h1 = std::hash<int32_t>{}(c.x);
        size_t h2 = std::hash<int32_t>{}(c.y);
        size_t h3 = std::hash<int32_t>{}(c.z);
        return h1 ^ (h2 * 2654435761U) ^ (h3 * 2246822519U);
    }
};

using SpatialBody = std::variant<Asteroid*, Moon*, RockyPlanet*, GasPlanet*, Star*, NeutronStar*, Nebula*>;
struct Chunk {
    std::vector<SpatialBody> bodies;
};

typedef struct {
    float a;      // Semi-major axis
    float e;      // Eccentricity (0.0 to < 1.0)
    float i;      // Inclination (radians)
    float Omega;  // Longitude of ascending node (radians)
    float omega;  // Argument of periapsis (radians)
    float M0;     // Initial mean anomaly (radians)
} OrbitElements;

struct Star_System;   // forward declaration

struct Nebula {
    char name[16];
    char full_name[100];
    Vector3 pos = (Vector3){0, 0, 0};
    Vector3 velocity;
    Color color;
    float mass;
    float radius;
    int mass_changed;
    int age;
    bool dead;
    OrbitElements orbit;
    ChunkCoord currentChunk;
};

struct NeutronStar {
    char name[16];
    char full_name[100];
    Vector3 pos;
    Vector3 velocity;
    Color color;
    float mass;
    float rotation;
    float tilt;
    float beamLength;
    int segments;
    float radius;
    int mass_changed;
    int age;
    bool dead;
    ChunkCoord currentChunk;
};

struct Star {
    char name[16];
    char full_name[100];
    Vector3 pos;
    Vector3 velocity;
    Color color;
    float radius;
    float original_mass;
    float mass;
    int phase;
    int mass_changed;
    float age; // float so aging is framerate-independent
    Star_System* system;
    bool inOrbit;
    bool dead;
    bool black_hole;
    OrbitElements orbit;
    ChunkCoord currentChunk;
    Texture* texture = starTexture;
    bool SuperMassive_Blackhole = false;
};

struct GasPlanet {
    char name[16];
    char full_name[100];
    Vector3 pos;
    Vector3 velocity;
    Color color;
    float radius;
    float original_mass;
    float mass;
    Texture* texture = planetTexture;
    OrbitElements orbit;
    int age;
    bool dead;
};

struct RockyPlanet {
    char name[16];
    char full_name[100];
    Vector3 pos;
    Vector3 velocity;
    Color color;
    float radius;
    float original_mass;
    float mass;
    Texture* texture = starTexture;
    OrbitElements orbit;
    int age;
    bool dead;
};

struct Moon {
    char name[16];
    char full_name[100];
    Vector3 pos;
    Vector3 velocity;
    Color color;
    std::variant<GasPlanet*, RockyPlanet*> parent;
    float radius;
    float original_mass;
    float mass;
    int age;
    OrbitElements orbit;
    bool dead;
};

struct Asteroid {
    char name[16];
    char full_name[100];
    Vector3 pos;
    Vector3 velocity;
    Color color;
    float radius;
    float original_mass;
    float mass;
    int age;
    bool dead;
    OrbitElements orbit;
};

struct Star_System {
    Star* central_star = nullptr;
    std::vector<std::variant<GasPlanet*, RockyPlanet*>>   planets;
    std::vector<Moon*>     moons;
    std::vector<Asteroid*> asteroids;
    int age = 0;
};

struct SupernovaEffect {
    Vector3 pos;
    Vector3 scale;
    Tween*  tween;
    bool active;
};

template <typename T>
void InitNames(T* object, const char* name, const char* suffix) {
    snprintf(object->name, sizeof(object->name), "%s", name);
    snprintf(object->full_name, sizeof(object->full_name), "%s%s", name, suffix);
}

Texture2D GenerateGasGiantTexture(unsigned int seed);

Nebula* Nebula_Create(const char* name, Vector3 pos, Color color, Vector3 velocity, float radius, float mass, int age);
NeutronStar* NeutronStar_Create(const char* name, Vector3 pos, Color color, Vector3 velocity, float radius, float mass, int age);
Star* Star_Create(const char* name, Vector3 pos, Color color, Vector3 velocity, float radius, float mass, Star_System* star_system, int age, Texture* texture = starTexture);
GasPlanet* GasPlanet_Create(const char* name, Vector3 pos, Color color, Vector3 velocity, float radius, float mass, int age);
RockyPlanet* RockyPlanet_Create(const char* name, Vector3 pos, Color color, Vector3 velocity, float radius, float mass, int age);
Moon* Moon_Create(const char* name, Vector3 pos, Color color, Vector3 velocity, float radius, float mass, std::variant<GasPlanet*, RockyPlanet*> parent, int age);
Asteroid* Asteroid_Create(const char* name, Vector3 pos, Color color, Vector3 velocity, float radius, float mass, int age);
