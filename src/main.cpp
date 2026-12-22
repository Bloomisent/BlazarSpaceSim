#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <cmath>
#include <string>
#include <vector>

#define RL_CULL_DISTANCE_FAR (100000.0)
#define RLIGHTS_IMPLEMENTATION

#include <raylib.h>
#include <rlgl.h>
#include <raymath.h>
#include <rcamera.h>

#include "include/spacemath.h"
#include "include/tween.h"
#include "include/types.h"
#include "include/modules/inspector.h"
#include "include/modules/spawn.h"

// ----------------------------------------------------------------------------
//  Configuration
// ----------------------------------------------------------------------------

constexpr int   SCREEN_WIDTH  = 1350;
constexpr int   SCREEN_HEIGHT = 1050;

constexpr int   GALAXY_COUNT      = 3;
constexpr int   STARS_PER_GALAXY  = 20;      // incl. the core; raise to 60+ for better tails
constexpr float CORE_MASS         = 13000.0f;
constexpr float GALAXY_R_MIN      = 3000.0f;
constexpr float GALAXY_R_MAX      = 12000.0f;

constexpr int   NEBULA_LIMIT     = 60;
constexpr float NEBULA_BASE_SIZE = 50.0f;
constexpr float NEBULA_MAX_SIZE  = 145.0f;

constexpr int   NEUTRONSTAR_LIMIT     = 60;
constexpr float NEUTRONSTAR_BASE_SIZE = 0.15f;
constexpr float NEUTRONSTAR_MAX_SIZE  = 1.0f;

constexpr int   STAR_LIMIT     = GALAXY_COUNT * STARS_PER_GALAXY;
constexpr float STAR_BASE_SIZE = 6.5f;
constexpr float STAR_MAX_SIZE  = 25.0f;

constexpr int   PLANET_LIMIT     = 8;
constexpr float PLANET_BASE_SIZE = 0.15f;
constexpr float PLANET_MAX_SIZE  = 1.75f;

constexpr int   MOON_LIMIT     = 5;
constexpr float MOON_BASE_SIZE = 0.025f;
constexpr float MOON_MAX_SIZE  = 0.15f;

constexpr int   ASTEROID_LIMIT     = 35;
constexpr float ASTEROID_BASE_SIZE = 0.001f;
constexpr float ASTEROID_MAX_SIZE  = 0.0249f;

constexpr int   MAX_SUPERNOVAS = 32;
constexpr int   MAX_LENSES     = 8;

constexpr float       SUPERNOVA_MAX_SCALE  = 150.0f;
constexpr const char* SUPERNOVA_CLOUD_FILE = "resources/meshes/supernova_cloud.bin";

constexpr float FLAT_PLANE     = 0.0f;
constexpr float GRAVITY_G      = 65.0f;
constexpr float GRAVITY_SOFTEN = 400.0f; // squared, keep that in mind (was 25.0f)
float CAMERA_SPEED   = 400.0f;
constexpr float LABEL_MAX_DEPTH = 3000.0f;   // planets/moons only labelled within this range

float view_out = 6000.0f;                    // draw distance for small bodies

Color HORIZON_YELLOW = YELLOW;

// ----------------------------------------------------------------------------
//  Data
// ----------------------------------------------------------------------------

std::vector<BaseStar*>     stars(STAR_LIMIT, nullptr);
std::vector<NeutronStar*>  nstars(NEUTRONSTAR_LIMIT, nullptr);
std::vector<Nebula*>     nebulas(STAR_LIMIT, nullptr);

BaseStar* blackhole;

// ----------------------------------------------------------------------------
//  Random helpers
// ----------------------------------------------------------------------------

float random_float(float min, float max) {
    return min + (rand() / (float)RAND_MAX) * (max - min);
}

Vector3 random_pos() {
    return { (float)(rand() % 25000 - 12500), FLAT_PLANE, (float)(rand() % 25000 - 12500) };
}

Color random_color() {
    return { (unsigned char)(rand() % 256),
             (unsigned char)(rand() % 256),
             (unsigned char)(rand() % 256), 255 };
}

void generate_random_name(char* out_name, int max_len) {
    static const char consonants[] = "bcdfghjklmnprstvwz";
    static const char vowels[]     = "aeiou";

    int len = 6;
    if (len >= max_len) len = max_len - 1;

    for (int i = 0; i < len; i++) {
        out_name[i] = (i % 2 == 0)
            ? consonants[rand() % (sizeof(consonants) - 1)]
            : vowels[rand() % (sizeof(vowels) - 1)];
    }
    out_name[len] = '\0';

    if (out_name[0] >= 'a' && out_name[0] <= 'z') out_name[0] -= 32;   // capitalise
}

// Randomise an orbit around a given semi-major axis.
void RandomizeOrbit(OrbitElements& orbit, float a,
                    float eMin, float eMax, float iRange) {
    orbit.a     = a;
    orbit.e     = random_float(eMin, eMax);
    orbit.i     = random_float(-iRange, iRange);
    orbit.Omega = random_float(0.0f, 2.0f * PI);
    orbit.omega = random_float(0.0f, 2.0f * PI);
    orbit.M0    = random_float(0.0f, 2.0f * PI);
}

// ----------------------------------------------------------------------------
//  Object construction
// ----------------------------------------------------------------------------

template <typename T>
void InitNames(T* object, const char* name, const char* suffix) {
    snprintf(object->name,      sizeof(object->name),      "%s", name);
    snprintf(object->full_name, sizeof(object->full_name), "%s%s", name, suffix);
}

Nebula* Nebula_Create(const char* name, Vector3 pos, Color color, Vector3 velocity,
                                float size, float mass, int age) {
    Nebula* object = new Nebula();
    InitNames(object, name, " | Nebula");
    object->pos           = pos;
    object->velocity      = velocity;
    object->color         = color;
    object->size          = size;
    object->mass          = mass;
    object->mass_changed  = 0;
    object->age           = age;
    object->dead          = false;
    return object;
}

NeutronStar* NeutronStar_Create(const char* name, Vector3 pos, Color color, Vector3 velocity,
                                float size, float mass, int age) {
    NeutronStar* object = new NeutronStar();
    InitNames(object, name, " | Neutron Star");
    object->pos           = pos;
    object->velocity      = velocity;
    object->color         = color;
    object->size          = size;
    object->rotation      = 180;
    object->tilt          = 0.9f;
    object->beamLength    = object->size * 100.0f;
    object->segments      = 4;
    object->mass          = mass;
    object->mass_changed  = 0;
    object->age           = age;
    object->dead          = false;
    return object;
}

BaseStar* BaseStar_Create(const char* name, Vector3 pos, Color color, Vector3 velocity,
                          float size, float mass, Star_System* star_system, int age) {
    BaseStar* object = new BaseStar();
    InitNames(object, name, " | Star");
    object->pos           = pos;
    object->velocity      = velocity;
    object->color         = color;
    object->size          = size;
    object->original_mass = mass;
    object->mass          = mass;
    object->age           = age;
    object->phase         = 0;
    object->mass_changed  = 0;
    object->system        = star_system;
    object->inOrbit       = true;
    object->dead          = false;
    object->black_hole    = false;
    object->orbit         = {};
    return object;
}

Planet* Planet_Create(const char* name, Vector3 pos, Color color, Vector3 velocity,
                      float size, float mass, int age) {
    Planet* object = new Planet();
    InitNames(object, name, " | Planet");
    object->pos           = pos;
    object->velocity      = velocity;
    object->color         = color;
    object->size          = size;
    object->original_mass = mass;
    object->mass          = mass;
    object->age           = age;
    object->dead          = false;
    object->orbit         = {};
    return object;
}

Moon* Moon_Create(const char* name, Vector3 pos, Color color, Vector3 velocity,
                  float size, float mass, Planet* parent, int age) {
    Moon* object = new Moon();
    InitNames(object, name, " | Moon");
    object->pos           = pos;
    object->velocity      = velocity;
    object->color         = color;
    object->size          = size;
    object->original_mass = mass;
    object->mass          = mass;
    object->parent        = parent;
    object->age           = age;
    object->dead          = false;
    object->orbit         = {};
    return object;
}

Asteroid* Asteroid_Create(const char* name, Vector3 pos, Color color, Vector3 velocity,
                          float size, float mass, int age) {
    Asteroid* object = new Asteroid();
    InitNames(object, name, " | Asteroid");
    object->pos           = pos;
    object->velocity      = velocity;
    object->color         = color;
    object->size          = size;
    object->original_mass = mass;
    object->mass          = mass;
    object->age           = age;
    object->dead          = false;
    object->orbit         = {};
    return object;
}

// ----------------------------------------------------------------------------
//  Supernova effects
// ----------------------------------------------------------------------------

SupernovaEffect supernovas[MAX_SUPERNOVAS] = {};

static void DrawSupernovaFireball(const SupernovaEffect& fx, const Texture2D& sprite, const Camera3D& camera) {
    const float s = fx.scale.x;
    const float t = fminf(s / SUPERNOVA_MAX_SCALE, 1.0f);      // 0 -> 1 over the effect
    const float fade = (1.0f - t) * (1.0f - t);

    // 1. White-hot flash, gone by about a third of the way through
    float flash = 1.0f - fminf(t / 0.35f, 1.0f);
    if (flash > 0.0f) {
        DrawBillboard(camera, sprite, fx.pos, SUPERNOVA_MAX_SCALE * (0.4f + t),
                      { 255, 240, 200, (unsigned char)(255 * flash) });
    }

    // 2. Fireball: outer orange shell first, hot core inside it
    DrawSphereEx(fx.pos, s * 0.8f, 24, 24, { 255, 140,  40, (unsigned char)( 90 * fade) });
    DrawSphereEx(fx.pos, s * 0.5f, 24, 24, { 255, 220, 140, (unsigned char)(140 * fade) });

    // 3. Shock rings in the galactic plane
    for (int i = 0; i < 3; i++) {
        DrawCircle3D(fx.pos, s * (1.0f + 0.12f * i), { 1, 0, 0 }, 90.0f,
                     { 150, 200, 255, (unsigned char)(200 * fade) });
    }
}

static void UnbindStar(BaseStar* s, const BaseStar* bh, Vector3 kick) {
    Vector3 rel     = Vector3Subtract(s->pos, bh->pos);
    float   r       = fmaxf(Vector3Length(rel), 1.0f);
    Vector3 tangent = Vector3Normalize({ rel.z, 0.0f, -rel.x });
    s->velocity = Vector3Add(Vector3Scale(tangent, sqrtf(GRAVITY_G * bh->mass / r)), kick);
    s->inOrbit  = false;
}

static void Blast(Vector3 origin, float strength, float radius, std::vector<NeutronStar*>& nstars, std::vector<BaseStar*>& stars, const BaseStar* bh) {
    for (NeutronStar* n : nstars) {
        if (n->dead) continue;
        Vector3 d = Vector3Subtract(n->pos, origin);
        float dist = Vector3Length(d);
        if (dist < 1.0f || dist > radius) continue;
        float f = 1.0f - dist / radius;
        n->velocity = Vector3Add(n->velocity, Vector3Scale(Vector3Normalize(d), strength * f * f));
    }
    for (BaseStar* s : stars) {
        if (s->dead || s->black_hole) continue;
        Vector3 d = Vector3Subtract(s->pos, origin);
        float dist = Vector3Length(d);
        if (dist < 1.0f || dist > radius) continue;
        float f = 1.0f - dist / radius;
        Vector3 kick = Vector3Scale(Vector3Normalize(d), strength * f * f);
        if (s->inOrbit) UnbindStar(s, bh, kick);          // knocked off its rails
        else s->velocity = Vector3Add(s->velocity, kick);
    }
}

void SpawnSupernova(Vector3 position, float endgoal) {
    for (int i = 0; i < MAX_SUPERNOVAS; i++) {
        if (supernovas[i].active) continue;

        Vector3 start = { 0.1f, 0.1f, 0.1f };
        Vector3 end   = { endgoal, endgoal, endgoal };

        supernovas[i].pos   = position;
        supernovas[i].scale = start;
        supernovas[i].tween = CreateTween(&supernovas[i].scale, end, 5.0f, EASE_SINE_IN_OUT);

        if (supernovas[i].tween == nullptr) return;   // tween pool full or malloc failed

        supernovas[i].active = true;
        PlayTween(supernovas[i].tween);
        return;
    }
}

void UpdateSupernovas() {
    for (int i = 0; i < MAX_SUPERNOVAS; i++) {
        if (!supernovas[i].active) continue;

        if (supernovas[i].tween != nullptr && supernovas[i].tween->isCompleted) {
            DestroyTween(supernovas[i].tween);
            supernovas[i].tween  = nullptr;
            supernovas[i].active = false;
        }
    }
}

// ----------------------------------------------------------------------------
//  N-body gravity
// ----------------------------------------------------------------------------

// Acceleration on `at` caused by a body of `mass` located at `from`.
Vector3 GravityPull(Vector3 at, Vector3 from, float mass) {
    Vector3 diff    = Vector3Subtract(from, at);
    float   dist_sq = Vector3LengthSqr(diff) + GRAVITY_SOFTEN;
    float   dist    = sqrtf(dist_sq);
    Vector3 dir     = Vector3Scale(diff, 1.0f / dist);
    return Vector3Scale(dir, (GRAVITY_G * mass) / dist_sq);
}

void UpdateStarsGravity(std::vector<BaseStar*>& stars, std::vector<NeutronStar*>& nstars, float dt) {

    for (size_t i = 0; i < stars.size(); i++) {
        if (stars[i]->dead) continue;

        Vector3 accel = { 0, 0, 0 };
        for (size_t j = 0; j < nstars.size(); j++) {
            if (nstars[j]->dead) continue;
            accel = Vector3Add(accel, GravityPull(stars[i]->pos, nstars[j]->pos, nstars[j]->mass));
        }
        for (size_t j = 0; j < stars.size(); j++) {
            if (nebulas[j]->dead) continue;
            accel = Vector3Add(accel, GravityPull(stars[i]->pos, nebulas[j]->pos, nebulas[j]->mass));
        }
        for (size_t j = 0; j < stars.size(); j++) {
            if (i == j || stars[j]->dead) continue;
            accel = Vector3Add(accel, GravityPull(stars[i]->pos, stars[j]->pos, stars[j]->mass));
        }
        stars[i]->velocity = Vector3Add(stars[i]->velocity, Vector3Scale(accel, dt));
    }
    for (size_t i = 0; i < nstars.size(); i++) {
        if (nstars[i]->dead) continue;

        Vector3 accel = { 0.0f, 0.0f, 0.0f };
        for (size_t j = 0; j < stars.size(); j++) {
            if (stars[j]->dead) continue;
            accel = Vector3Add(accel, GravityPull(nstars[i]->pos, stars[j]->pos, stars[j]->mass));
        }
        for (size_t j = 0; j < nstars.size(); j++) {
            if (nebulas[j]->dead) continue;
            accel = Vector3Add(accel, GravityPull(nstars[i]->pos, nebulas[j]->pos, nebulas[j]->mass));
        }
        for (size_t j = 0; j < nstars.size(); j++) {
            if (i == j || nstars[j]->dead) continue;
            accel = Vector3Add(accel, GravityPull(nstars[i]->pos, nstars[j]->pos, nstars[j]->mass));
        }
        nstars[i]->velocity = Vector3Add(nstars[i]->velocity, Vector3Scale(accel, dt));
    }

    // Integrate positions
    for (auto* star : stars) {
        if (!star->dead && !star->inOrbit) star->pos = Vector3Add(star->pos, Vector3Scale(star->velocity, dt));
    }
    for (auto* nstar : nstars) {
        if (!nstar->dead) nstar->pos = Vector3Add(nstar->pos, Vector3Scale(nstar->velocity, dt));
    }
    for (auto* nebula : nebulas) {
        if (!nebula->dead) nebula->pos = Vector3Add(nebula->pos, Vector3Scale(nebula->velocity, dt));
    }
}

// ----------------------------------------------------------------------------
//  Stellar evolution
// ----------------------------------------------------------------------------

// Enters a new life phase once; returns true only on the frame it happens.
static bool EnterPhase(BaseStar* star, int phase, float massScale) {
    if (star->mass_changed == phase) return false;
    star->phase = phase;
    star->mass_changed = phase;
    star->mass *= massScale;
    return true;
}

static void EvolveStar(BaseStar* star, Color paleYellow) {
    if (star->black_hole) return;
    const bool massive = star->original_mass >= (STAR_MAX_SIZE * 0.65f) * 10.0f;

    if (massive) {
        if (star->age >= 100000) {
            if (EnterPhase(star, 6, 0.715f)) {
                SpawnSupernova(star->pos, star->size * 15.35);
                Blast(star->pos, 90, 3000, nstars, stars, blackhole);
                star->size       = 15.0f;
                star->black_hole = true;
                snprintf(star->full_name, sizeof(star->full_name), "%s | BLACK HOLE", star->name);
                star->color = BLACK;
            }
        } else if (star->age >= 90000) {
            if (EnterPhase(star, 5, 0.715f)) { star->size *= 1.4f;  star->color = RED; }
        } else if (star->age >= 40000) {
            if (EnterPhase(star, 4, 0.715f)) { star->size *= 5.0f;  star->color = RED; }
        } else if (star->age >= 27500) {
            if (EnterPhase(star, 3, 0.715f)) { star->size *= 15.0f; star->color = ORANGE; }
        } else if (star->age >= 16500) {
            if (EnterPhase(star, 2, 1.45f))  { star->size *= 1.55f; star->color = YELLOW; }
        } else if (star->age >= 8500) {
            if (EnterPhase(star, 1, 1.15f))  { star->size *= 1.1f;  star->color = paleYellow; }
        }
    } else {
        if (star->age >= 40000) {
            if (EnterPhase(star, 4, 0.65f))  { star->size = 1.65f;  star->color = WHITE; }
        } else if (star->age >= 27500) {
            if (EnterPhase(star, 3, 0.715f)) { star->size *= 15.0f; star->color = RED; }
        } else if (star->age >= 16500) {
            if (EnterPhase(star, 2, 1.45f))  { star->size *= 1.55f; star->color = YELLOW; }
        } else if (star->age >= 8500) {
            if (EnterPhase(star, 1, 1.15f))  { star->size *= 1.1f;  star->color = WHITE; }
        }
    }
}

// ----------------------------------------------------------------------------
//  Orbit updates
// ----------------------------------------------------------------------------

static void UpdateSystemOrbits(Star_System* system, BaseStar* star, BaseStar* black_hole, float t) {
    if (star->inOrbit) {
        Vector3 rel = GetKeplerPosition(star->orbit, black_hole->mass, t);
        star->pos   = Vector3Add(black_hole->pos, rel);
    }

    for (Planet* planet : system->planets) {
        if (planet->dead) continue;
        planet->pos = Vector3Add(star->pos, GetKeplerPosition(planet->orbit, star->mass, t));
    }

    for (Moon* moon : system->moons) {
        if (moon->dead) continue;
        if (moon->parent->dead) { moon->dead = true; continue; }   // parent swallowed
        moon->pos = Vector3Add(moon->parent->pos, GetKeplerPosition(moon->orbit, moon->parent->mass, t));
    }

    for (Asteroid* asteroid : system->asteroids) {
        if (asteroid->dead) continue;
        asteroid->pos = Vector3Add(star->pos, GetKeplerPosition(asteroid->orbit, star->mass, t));
    }
}

// ----------------------------------------------------------------------------
//  Collisions
// ----------------------------------------------------------------------------

static void MergeStars(BaseStar* a, BaseStar* b) {
    BaseStar* winner = (a->mass > b->mass) ? a : b;
    BaseStar* loser  = (a->mass > b->mass) ? b : a;

    if (loser->black_hole && !winner->black_hole) std::swap(winner, loser);
    if (loser->black_hole && winner->black_hole) {
        Star_System* from = loser->system;
        Star_System* to   = winner->system;
        if (from != nullptr && to != nullptr && from != to) {
            for (Planet* planet : from->planets) {
                if (!planet->dead) {
                    RandomizeOrbit(planet->orbit,
                                   winner->size * 5.0f + random_float(6, 15) * 85.0f,
                                   0.01f, 0.08f, 0.1f);
                }
                to->planets.push_back(planet);
            }
            for (Asteroid* asteroid : from->asteroids) {
                if (!asteroid->dead) {
                    RandomizeOrbit(asteroid->orbit,
                                   winner->size * 5.0f + (int)random_float(15, 60) * 85.0f,
                                   0.01f, 0.08f, 0.1f);
                }
                to->asteroids.push_back(asteroid);
            }
            for (Moon* moon : from->moons) to->moons.push_back(moon);   // orbit their parent planet

            from->planets.clear();
            from->moons.clear();
            from->asteroids.clear();
        }

        float   total_mass = winner->mass + loser->mass;

        loser->dead   = true;
        loser->system = nullptr;

        // Conserve momentum
        Vector3 p1 = Vector3Scale(winner->velocity, winner->mass);
        Vector3 p2 = Vector3Scale(loser->velocity,  loser->mass);
        winner->mass  = total_mass;
        winner->velocity = Vector3Scale(Vector3Add(p1, p2), 1.0f / winner->mass);
    } else {
        Star_System* from = loser->system;
        Star_System* to   = winner->system;
        if (from != nullptr && to != nullptr && from != to) {
            for (Planet* planet : from->planets) {
                if (!planet->dead) {
                    RandomizeOrbit(planet->orbit,
                                   winner->size * 5.0f + random_float(6, 15) * 85.0f,
                                   0.01f, 0.08f, 0.1f);
                }
                to->planets.push_back(planet);
            }
            for (Asteroid* asteroid : from->asteroids) {
                if (!asteroid->dead) {
                    RandomizeOrbit(asteroid->orbit,
                                   winner->size * 5.0f + (int)random_float(15, 60) * 85.0f,
                                   0.01f, 0.08f, 0.1f);
                }
                to->asteroids.push_back(asteroid);
            }
            for (Moon* moon : from->moons) to->moons.push_back(moon);   // orbit their parent planet

            from->planets.clear();
            from->moons.clear();
            from->asteroids.clear();
        }

        float   total_mass = winner->mass + loser->mass;

        loser->dead   = true;
        loser->system = nullptr;
        SpawnSupernova(loser->pos, loser->size * 15.45);
        Blast(loser->pos, 40, 3000, nstars, stars, blackhole);

        // Conserve momentum
        Vector3 p1 = Vector3Scale(winner->velocity, winner->mass);
        Vector3 p2 = Vector3Scale(loser->velocity,  loser->mass);
        winner->mass  = total_mass;
        winner->velocity = Vector3Scale(Vector3Add(p1, p2), 1.0f / total_mass);
    }

    if (!winner->black_hole) {
        winner->size = STAR_BASE_SIZE * cbrtf(winner->mass / 100.0f);
        if (winner->size > 150.0f) winner->size = 150.0f;
    }
}

static void MergeStars(NeutronStar* a, NeutronStar* b) {
    NeutronStar* winner = (a->mass > b->mass) ? a : b;
    NeutronStar* loser  = (a->mass > b->mass) ? b : a;

    // Hand the loser's planets, moons and asteroids to the winner's system on new orbits.
    // (Dead objects are moved too, so ownership stays unique and moon->parent never dangles.)
    float total_mass = winner->mass + loser->mass;

    loser->dead = true;
    SpawnSupernova(loser->pos, loser->size * 125.25);
    Blast(loser->pos, 40, 3000, nstars, stars, blackhole);

    // Conserve momentum
    Vector3 p1 = Vector3Scale(winner->velocity, winner->mass);
    Vector3 p2 = Vector3Scale(loser->velocity,  loser->mass);
    winner->mass  = total_mass;
    winner->velocity = Vector3Scale(Vector3Add(p1, p2), 1.0f / total_mass);
}

static void MergeStars(BaseStar* a, NeutronStar* b) {
    if (a->mass > b->mass || a->black_hole) {
        b->dead = true;

        float total_mass = a->mass + b->mass;

        SpawnSupernova(b->pos, b->size * 134.25);
        Blast(b->pos, 40, 3000, nstars, stars, blackhole);

        // Conserve momentum
        Vector3 p1 = Vector3Scale(a->velocity, a->mass);
        Vector3 p2 = Vector3Scale(b->velocity, b->mass);
        a->mass  = total_mass;
        a->velocity = Vector3Scale(Vector3Add(p1, p2), 1.0f / total_mass);

        if (!a->black_hole) {
            a->size =  fmaxf(STAR_BASE_SIZE, STAR_BASE_SIZE * cbrtf(a->mass / 100.0f));
            if (a->size > 150.0f) a->size = 150.0f;
        }
    } else {
        Star_System* from = a->system;
        if (from != nullptr) {
            from->planets.clear();
            from->moons.clear();
            from->asteroids.clear();
        }

        float total_mass = b->mass + a->mass;

        a->system = nullptr;
        a->dead = true;
        SpawnSupernova(a->pos, a->size * 15.45);
        Blast(a->pos, 40, 3000, nstars, stars, blackhole);

        // Conserve momentum
        Vector3 p1 = Vector3Scale(b->velocity, b->mass);
        Vector3 p2 = Vector3Scale(a->velocity, a->mass);
        b->mass  = total_mass;
        b->velocity = Vector3Scale(Vector3Add(p1, p2), 1.0f / total_mass);
    }
}

// Star swallows any planets / moons / asteroids that touch it.
static void AbsorbDebris(BaseStar* star, Star_System* system) {
    for (Planet* planet : system->planets) {
        if (star->dead || planet->dead) continue;
        if (CheckCollisionSpheres(star->pos, star->size, planet->pos, planet->size)) {
            planet->dead = true;
            star->mass  += planet->mass;
        }
    }
    for (Moon* moon : system->moons) {
        if (star->dead || moon->dead) continue;
        if (CheckCollisionSpheres(star->pos, star->size, moon->pos, moon->size)) {
            moon->dead = true;
            star->mass += moon->mass;
        }
    }
    for (Asteroid* asteroid : system->asteroids) {
        if (star->dead || asteroid->dead) continue;
        if (CheckCollisionSpheres(star->pos, star->size, asteroid->pos, asteroid->size)) {
            asteroid->dead = true;
            star->mass    += asteroid->mass;
        }
    }
}

// ----------------------------------------------------------------------------
//  Labels
// ----------------------------------------------------------------------------

// Draws a floating name tag. maxDepth <= 0 means "no distance limit".
static void DrawLabel(const char* text, Vector3 worldPos, const Camera3D& camera,
                      Vector3 camForward, float maxDepth, bool bh) {
    Vector3 toObj = Vector3Subtract(worldPos, camera.position);
    float   depth = Vector3DotProduct(toObj, camForward);

    if (depth <= 0.0f) return;
    if (maxDepth > 0.0f && (depth >= maxDepth && bh == false)) return;

    Vector2 s = GetWorldToScreen(worldPos, camera);
    if (s.x < 0 || s.x > SCREEN_WIDTH || s.y < 0 || s.y > SCREEN_HEIGHT) return;

    int width = MeasureText(text, 20);
    DrawText(text, (int)s.x - width / 2, (int)s.y - 35, 20, YELLOW);
}

// ----------------------------------------------------------------------------
//  Globals
// ----------------------------------------------------------------------------

Camera3D cam = {};

// ----------------------------------------------------------------------------
// Galaxies
// ----------------------------------------------------------------------------

static void MakeCore(BaseStar* s, const char* name) {
    InitNames(s, name, " | Supermassive Black Hole");
    s->mass = s->original_mass = CORE_MASS * random_float(0.65, 3.8);
    s->size       = s->original_mass / 200.0f;
    s->color      = BLACK;
    s->black_hole = true;
    s->inOrbit    = false;
    s->age        = 0;
}

// First star in the block becomes the core; the rest orbit it. spin = +1 or -1.
static void BuildGalaxy(std::vector<BaseStar*>& stars, std::vector<NeutronStar*>& nstars, int first, int count, Vector3 centre, Vector3 drift, float spin, const char* coreName) {
    MakeCore(stars[first], coreName);
    stars[first]->pos      = centre;
    stars[first]->velocity = drift;

    for (int i = 1; i < count; i++) {
        BaseStar* s     = stars[first + i];
        float     r     = random_float(GALAXY_R_MIN, GALAXY_R_MAX);
        float     theta = random_float(0.0f, 2.0f * PI);
        Vector3 radial  = { cosf(theta), 0.0f, sinf(theta) };
        Vector3 tangent = { -sinf(theta) * spin, 0.0f, cosf(theta) * spin };
        float   vCirc   = sqrtf(GRAVITY_G * CORE_MASS / r);

        s->pos      = Vector3Add(centre, Vector3Scale(radial, r));
        s->velocity = Vector3Add(drift, Vector3Scale(tangent, vCirc * random_float(0.9f, 1.05f)));
        s->inOrbit  = false;
    }

    for (int i = 0; i < count; i++) {
        NeutronStar* s     = nstars[first + i];
        float     r     = random_float(GALAXY_R_MIN, GALAXY_R_MAX);
        float     theta = random_float(0.0f, 2.0f * PI);
        Vector3 radial  = { cosf(theta), 0.0f, sinf(theta) };
        Vector3 tangent = { -sinf(theta) * spin, 0.0f, cosf(theta) * spin };
        float   vCirc   = sqrtf(GRAVITY_G * CORE_MASS / r);

        s->pos      = Vector3Add(centre, Vector3Scale(radial, r));
        s->velocity = Vector3Add(drift, Vector3Scale(tangent, vCirc * random_float(0.9f, 1.05f)));
    }

    for (int i = 0; i < int(fmod((double)count, 4.0f)); i++) {
        Nebula* n     = nebulas[first + i];
        float     r     = random_float(GALAXY_R_MIN, GALAXY_R_MAX);
        float     theta = random_float(0.0f, 2.0f * PI);
        Vector3 radial  = { cosf(theta), 0.0f, sinf(theta) };
        Vector3 tangent = { -sinf(theta) * spin, 0.0f, cosf(theta) * spin };
        float   vCirc   = sqrtf(GRAVITY_G * CORE_MASS / r);

        n->pos      = Vector3Add(centre, Vector3Scale(radial, r));
        n->velocity = Vector3Add(drift, Vector3Scale(tangent, vCirc * random_float(0.9f, 1.05f)));
    }
}

// Utilities

bool IsPointInCameraView(Vector3 point, Camera3D camera) {
    Vector3 forward = Vector3Normalize(Vector3Subtract(camera.target, camera.position));
    Vector3 toPoint = Vector3Subtract(point, camera.position);

    if (Vector3DotProduct(forward, toPoint) <= 0.0f) return false;

    Vector2 screenPos = GetWorldToScreen(point, camera);

    return (screenPos.x >= 0 && screenPos.x <= GetScreenWidth() &&
            screenPos.y >= 0 && screenPos.y <= GetScreenHeight());
}

// ----------------------------------------------------------------------------
//  Main
// ----------------------------------------------------------------------------

int main() {
    HORIZON_YELLOW.a = 185;
    srand((unsigned int)time(nullptr));

    SetConfigFlags(FLAG_WINDOW_ALWAYS_RUN | FLAG_VSYNC_HINT);
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Space Simulator");
    ClearWindowState(FLAG_WINDOW_HIDDEN | FLAG_WINDOW_MINIMIZED);
	SetWindowPosition(100, 50);
	SetWindowFocused();
    InitTweenService();

    std::vector<Star_System*> star_systems(STAR_LIMIT, nullptr);

    // Camera
    cam.position   = { 0.0f, view_out, 1.0f };
    cam.target     = { 0.0f, 0.0f, 0.0f };
    cam.up         = { 0.0f, 1.0f, 0.0f };
    cam.fovy       = 60.0f;
    cam.projection = CAMERA_PERSPECTIVE;

    //DisableCursor();
    SetTargetFPS(60);

    // Assets
    Texture2D starlight = LoadTexture("resources/images/starlight.png");
    if (starlight.id == 0) {
        TraceLog(LOG_WARNING, "starlight.png failed to load, generating a glow sprite");
        Image glow = GenImageGradientRadial(128, 128, 0.0f, WHITE, { 255, 255, 255, 0 });
        starlight  = LoadTextureFromImage(glow);
        UnloadImage(glow);
    }

    const Color DEFAULT_STAR_COLOR = WHITE;
    const Color PALE_YELLOW        = { 255, 255, 197, 255 };

    // ------------------------------------------------------------------------
    //  Stars and their systems
    // ------------------------------------------------------------------------
    for (int s = 0; s < STAR_LIMIT; s++) {
        char  temp_name[16];
        float size;

        float age = (int)random_float(1.0f, 55.0f);

        generate_random_name(temp_name, sizeof(temp_name));
        size = STAR_BASE_SIZE + (STAR_MAX_SIZE - STAR_BASE_SIZE) * powf(random_float(0.0f, 1.0f), 3.0f);

        Vector3 star_pos = random_pos();
        star_pos.y = FLAT_PLANE;

        stars[s] = BaseStar_Create(temp_name, star_pos, DEFAULT_STAR_COLOR,
                                       { 0.0f, 0.0f, 0.0f }, size, size * 140.0f, nullptr, age);

        Star_System* system = new Star_System();
        star_systems[s]     = system;
        system->central_star = stars[s];
        system->age          = age;
        system->planets.reserve(PLANET_LIMIT);
        system->moons.reserve(PLANET_LIMIT * MOON_LIMIT);
        system->asteroids.reserve(ASTEROID_LIMIT);
        stars[s]->system = system;

        // Planets (and moons)
        for (int p = 0; p < PLANET_LIMIT; p++) {
            generate_random_name(temp_name, sizeof(temp_name));
            size = random_float(PLANET_BASE_SIZE, PLANET_MAX_SIZE);

            Planet* planet = Planet_Create(temp_name, { 0 }, random_color(), { 0 }, size, size * 10.0f, 0);
            system->planets.push_back(planet);
            RandomizeOrbit(planet->orbit, stars[s]->size * 5.0f + (p + 1) * 235.0f,
                           0.01f, 0.15f, 0.05f);

            int planet_moons = rand() % (MOON_LIMIT + 1);

            for (int m = 0; m < planet_moons; m++) {
                generate_random_name(temp_name, sizeof(temp_name));
                size = random_float(MOON_BASE_SIZE, MOON_MAX_SIZE);

                Moon* moon = Moon_Create(temp_name, { 0 }, random_color(), { 0 }, size, size * 10.0f, planet, 0);
                system->moons.push_back(moon);
                RandomizeOrbit(moon->orbit, planet->size * 10.0f + (m + 1) * 12.0f,
                               0.01f, 0.08f, 0.1f);
            }
        }

        // Asteroids
        for (int a = 0; a < ASTEROID_LIMIT; a++) {
            generate_random_name(temp_name, sizeof(temp_name));
            size = random_float(ASTEROID_BASE_SIZE, ASTEROID_MAX_SIZE);

            Asteroid* asteroid = Asteroid_Create(temp_name, { 0 }, BROWN, { 0 }, size, size * 10.0f, 0);
            system->asteroids.push_back(asteroid);
            RandomizeOrbit(asteroid->orbit, stars[s]->size * 12.0f + (a + 1) * 35.0f,
                           0.05f, 0.35f, 0.25f);
        }
    }

    // ------------------------------------------------------------------------
    //  Nebulas
    // ------------------------------------------------------------------------
    for (int n = 0; n < NEBULA_LIMIT; n++) {
        char temp_name[16];
        generate_random_name(temp_name, sizeof(temp_name));

        float   size = random_float(NEBULA_BASE_SIZE, NEBULA_MAX_SIZE);
        Vector3 pos  = random_pos();
        pos.y = FLAT_PLANE;

        Vector3 velocity = { random_float(2.5f, 60.0f), 0, random_float(2.5f, 60.0f) };

        Color c = random_color();
        c.a = 90;
        nebulas[n] = Nebula_Create(temp_name, pos, c, velocity,
                                       size, size * 450.0f, 0);
    }

    // ------------------------------------------------------------------------
    //  Neutron stars
    // ------------------------------------------------------------------------
    for (int n = 0; n < NEUTRONSTAR_LIMIT; n++) {
        char temp_name[16];
        generate_random_name(temp_name, sizeof(temp_name));

        float   size = random_float(NEUTRONSTAR_BASE_SIZE, NEUTRONSTAR_MAX_SIZE);
        Vector3 pos  = random_pos();
        pos.y = FLAT_PLANE;

        Vector3 velocity = { random_float(2.5f, 60.0f), 0, random_float(2.5f, 60.0f) };

        nstars[n] = NeutronStar_Create(temp_name, pos, WHITE, velocity,
                                       size, size * 450.0f, 0);
    }

    // ------------------------------------------------------------------------
    //  Galaxies
    // ------------------------------------------------------------------------
    const float separation = 340000.0f;
    const float impact = 6000.0f;                                    // sideways offset
    const float vEsc = sqrtf(2.0f * GRAVITY_G * (2 * CORE_MASS) / separation);
    const float rel  = 0.6f * vEsc;                                // below escape: they fall together

    BuildGalaxy(stars, nstars, 0, STARS_PER_GALAXY, { -separation / GALAXY_COUNT, 0, -(fmod(rand() + 1.0f, impact)) / GALAXY_COUNT }, {  rel / 3, 0, 0 },  1.0f, "Andromeda");
    BuildGalaxy(stars, nstars, STARS_PER_GALAXY,  STARS_PER_GALAXY, { separation / GALAXY_COUNT, 0, (fmod(rand() + 1.0f, impact)) / (GALAXY_COUNT-1) }, { -rel / 3, 0, 0 },  1.0f, "Milky Way");
    BuildGalaxy(stars, nstars, STARS_PER_GALAXY*2,  STARS_PER_GALAXY, { (-separation / GALAXY_COUNT) * 2, 0,  (fmod(rand() + 1.0f, impact)) / (GALAXY_COUNT-1) }, { rel / 3, 0, 0 },  1.0f, "Triangulum");

    blackhole = stars[0];

    // ------------------------------------------------------------------------
    //  Lensing shader
    // ------------------------------------------------------------------------
    Shader lensingShader = LoadShader(0, "resources/shaders/glsl330/lensing.fs");

    int lensPosLoc = GetShaderLocation(lensingShader, "lensScreenPos");
    int lensRadiusLoc = GetShaderLocation(lensingShader, "lensRadius");
    int behindCamLoc = GetShaderLocation(lensingShader, "isBehindCamera");
    int lensCountLoc = GetShaderLocation(lensingShader, "lensCount");
    int strengthLoc = GetShaderLocation(lensingShader, "lensingStrength");
    int aspectLoc = GetShaderLocation(lensingShader, "aspectRatio");

    float lensingStrength = 0.015f;
    float aspectRatio = (float)SCREEN_WIDTH / (float)SCREEN_HEIGHT;
    SetShaderValue(lensingShader, strengthLoc, &lensingStrength, SHADER_UNIFORM_FLOAT);
    SetShaderValue(lensingShader, aspectLoc,   &aspectRatio,     SHADER_UNIFORM_FLOAT);

    RenderTexture2D target = LoadRenderTexture(SCREEN_WIDTH, SCREEN_HEIGHT);

    static float timeScale = 1.0f;
    static float totalTime = 0.0f;

    bool view_stars = false;

    int current_star_index = 1; // 0 is root
    BaseStar* current_star = stars[current_star_index];

    bool can_move = true;

    Vector2 mouse = GetMouseDelta();
    Vector2 cam_rot = { 0.0f, 0.0f };

    // UI

    BodyInspector::ApplyDarkStyle();
    BodyInspector inspector;

    RenderTexture2D previewRT = LoadRenderTexture(360, 250); // off screen renderer

    Camera3D previewCam = { 0 };
    previewCam.position = { 0.0f, 1.5f, 4.0f };
    previewCam.target = { 0.0f, 0.0f, 0.0f };
    previewCam.up = { 0.0f, 1.0f, 0.0f };
    previewCam.fovy = 45.0f;
    previewCam.projection = CAMERA_PERSPECTIVE;

    current_star = stars[1];

    BodyData* body = new BodyData();
    body->name = std::string(current_star->name);
    body->mass = std::to_string(current_star->mass);
    body->radius = std::to_string(current_star->size / 2);
    body->age = std::to_string(current_star->age/10000);

    Vector3 vel = current_star->velocity;
    std::string vel_str = "{ " + std::to_string(vel.x) + ", " + std::to_string(vel.y) + ", " + std::to_string(vel.z) + " }";
    body->velocity = vel_str;

    body->CelestialBody = current_star;

    body->basicProps = {
        { "Name",           body->name.c_str(),       "",    true,  true }, // locked feature, change in the future
        { "Mass",            body->mass.c_str(),  "tons",    true,  true }, // locked feature, change in the future
        { "Radius",        body->radius.c_str(),  "km",      true,  true }, // locked feature, change in the future
//      { "Density",             "5.51",  "g/cm3",   true,  true }, // (not gonna implement for now) locked feature, change in the future
        { "Age",              body->age.c_str(),  "G years", true,  true }, // locked feature, change in the future
        { "Total Velocity", body->velocity.c_str(),  "km/s", true,  true } // locked feature, change in the future
    };
    body->motionProps = {
        { "Semi-major Axis",     "1.00",  "AU",      true,  true }, // locked feature, change in the future
        { "Eccentricity",        "0.017", "",        true,  true } // locked feature, change in the future
    };

    SpawnDrawer store;
    std::vector<SpawnPreset> presets = {
        { "Random Moon",  3, 0, {}, WHITE,                  true  },
        { "Small Moon",   3, 1, {}, WHITE,                  true  },
        { "Moon",         3, 4, {}, { 160, 160, 160, 255 }, false },
        { "Phobos",       3, 0, {}, { 120, 110, 105, 255 }, false },
        { "Deimos",       3, 0, {}, { 165, 130, 115, 255 }, false },
        { "Io",           3, 0, {}, { 210, 195, 110, 255 }, false },
        { "Europa",       3, 0, {}, { 190, 185, 175, 255 }, false },
        { "Ganymede",     3, 0, {}, { 150, 145, 140, 255 }, false },
        { "Callisto",     3, 0, {}, { 130, 125, 120, 255 }, false },
        { "Mimas",        3, 2, {}, { 145, 145, 150, 255 }, false },
        { "Sun",          1, 0, {}, { 255, 200,  60, 255 }, false },
        { "Earth",        2, 0, {}, {  70, 130, 220, 255 }, false }
    };
    Rectangle objectStoreBounds = { 0, 720.0f - 290.0f, 920.0f, 290.0f };

    float preview_body_rotation = 0.0f;

    // ========================================================================
    //  Main loop
    // ========================================================================
    while (!WindowShouldClose()) {
        const float frameDt = fminf(GetFrameTime(), 1.0f / 30.0f);
        const float dt = frameDt * timeScale;

        totalTime += dt;

        const int steps = (int)ceilf(dt / 0.016f);
        for (int i = 0; i < steps; i++) UpdateStarsGravity(stars, nstars, dt / steps);

        // --- Previews -------------------------------------------------------

        preview_body_rotation += 20.0f * GetFrameTime();

        // render the 3D planet into the offscreen texture
        BeginTextureMode(previewRT);
            ClearBackground(BLACK);
            BeginMode3D(previewCam);
                if (auto vis = getVisuals(body->CelestialBody)) {
                    DrawSphereEx({0.0f, 0.0f, 0.0f}, (int)(vis->size / 3) % 2, 6, 6, vis->color);
                } else {
                    DrawSphereWires({ 0.0f, 0.0f, 0.0f }, 1.41f, 16, 16, DARKBLUE);
                }
            EndMode3D();
        EndTextureMode();

        // ---- Simulation ----------------------------------------------------
        UpdateTweenService(frameDt);
        UpdateSupernovas();

        // ---- Camera input --------------------------------------------------
        const float move = CAMERA_SPEED * frameDt;

        if (can_move) {
            if (IsKeyDown(KEY_W)) CameraMoveForward(&cam, move, true);
            if (IsKeyDown(KEY_S)) CameraMoveForward(&cam, -move, true);
            if (IsKeyDown(KEY_D)) CameraMoveRight(&cam, move, true);
            if (IsKeyDown(KEY_A)) CameraMoveRight(&cam, -move, true);

            if (IsKeyDown(KEY_E)) CameraMoveUp(&cam, move);
            if (IsKeyDown(KEY_Q)) CameraMoveUp(&cam, -move);
        }

        if (IsKeyDown(KEY_O)) CAMERA_SPEED += 55;
        if (IsKeyDown(KEY_L)) CAMERA_SPEED -= 55;

        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && !CheckCollisionPointRec(GetMousePosition(), objectStoreBounds)) {
            const SpawnConfig& cfg = store.GetConfig();
            const SpawnPreset& chosen = presets[cfg.selectedPresetIndex];
            // TODO: store, do it soon jackass
        }

        if (IsMouseButtonPressed(MOUSE_RIGHT_BUTTON)) DisableCursor();

        if (IsMouseButtonDown(MOUSE_RIGHT_BUTTON)) cam_rot = mouse;
        else cam_rot = {0.0f, 0.0f};

        if (IsMouseButtonReleased(MOUSE_RIGHT_BUTTON)) {EnableCursor();}

        if (IsKeyPressed(KEY_EQUAL)) timeScale = fminf(timeScale * 2.0f, 600.0f);
        if (IsKeyPressed(KEY_MINUS)) timeScale = fmaxf(timeScale * 0.5f, 0.25f);

        if (IsKeyDown(KEY_BACKSPACE)) {view_stars = !view_stars; can_move = !view_stars;} // toggle view stars

        if (IsKeyPressed(KEY_LEFT)) {
            if (current_star_index-1>1){
                current_star_index--;
                current_star = stars[current_star_index];

                std::string type = "Star"; // change this as we allow other bodies to be viewed (with typeof())
                body->subtitle = type;

                body->name = std::string(current_star->name);
                body->mass = std::to_string(current_star->mass);
                body->radius = std::to_string(current_star->size/2);
                body->age = std::to_string(current_star->age/10000);

                vel = current_star->velocity;
                std::string vel_str = "{ " + std::to_string(vel.x) + ", " + std::to_string(vel.y) + ", " + std::to_string(vel.z) + " }";
                body->velocity = vel_str;

                body->basicProps = {
                    { "Name",           body->name.c_str(),     "",        true, true },
                    { "Mass",           body->mass.c_str(),     "earths",    true, true },
                    { "Radius",         body->radius.c_str(),   "km",      true, true },
                    { "Age",            body->age.c_str(),      "G years", true, true },
                    { "Total Velocity", body->velocity.c_str(), "km/s",    true, true }
                };

                body->CelestialBody = current_star;
            }
        }
        if (IsKeyPressed(KEY_RIGHT)) {
            if (current_star_index+1<stars.size()) {
                current_star_index++;
                current_star = stars[current_star_index];

                body->name = std::string(current_star->name);
                body->mass = std::to_string(current_star->mass);
                body->radius = std::to_string(current_star->size/2);
                body->age = std::to_string(current_star->age/10000);

                vel = current_star->velocity;
                std::string vel_str = "{ " + std::to_string(vel.x) + ", " + std::to_string(vel.y) + ", " + std::to_string(vel.z) + " }";
                body->velocity = vel_str;

                body->basicProps = {
                    { "Name",           body->name.c_str(),     "",        true, true },
                    { "Mass",           body->mass.c_str(),     "earths",    true, true },
                    { "Radius",         body->radius.c_str(),   "km",      true, true },
                    { "Age",            body->age.c_str(),      "G years", true, true },
                    { "Total Velocity", body->velocity.c_str(), "km/s",    true, true }
                };

                body->CelestialBody = current_star;
            }
        }

        if (IsKeyPressed(KEY_X)) inspector.SetOpen(!inspector.IsOpen());

        if (CAMERA_SPEED <= 0) CAMERA_SPEED = 1;

        mouse = GetMouseDelta();
        UpdateCameraPro(&cam, (Vector3){0.0f, 0.0f, 0.0f}, (Vector3){cam_rot.x * 0.05f, cam_rot.y * 0.05f, 0.0f}, 0.0f);

        Matrix  viewMat = GetCameraMatrix(cam);
        Vector3 camForward = { -viewMat.m2, -viewMat.m6, -viewMat.m10 };

        // ---- Gravitational lens uniforms ----------------------------------
        Vector2 lensScreenPos[MAX_LENSES];
        float lensRadius[MAX_LENSES];
        int lensBehind[MAX_LENSES];
        int lensCount = 0;

        if (view_stars) {
            cam.position = current_star->pos;
            cam.position.x += (current_star->size/2) * 23.85;
            cam.position.z += (current_star->size/2) * 23.85;
        }

        for (size_t i = 0; i < stars.size() && lensCount < MAX_LENSES; i++) {
            BaseStar* s = stars[i];
            if (s->dead || !s->black_hole) continue;

            Vector3 camToBh   = Vector3Subtract(s->pos, cam.position);
            if (sqrt((camToBh.x*camToBh.x)+(camToBh.y*camToBh.y)+(camToBh.z*camToBh.z)) > view_out) continue;
            Vector2 screenPos = GetWorldToScreen(s->pos, cam);
            float   distToCam = fmaxf(Vector3Distance(s->pos, cam.position), 1.0f);

            lensScreenPos[lensCount] = { screenPos.x / (float)SCREEN_WIDTH,
                                         1.0f - (screenPos.y / (float)SCREEN_HEIGHT) };
            lensRadius[lensCount]    = (s->size / distToCam) * 1.6f;
            lensBehind[lensCount]    = (Vector3DotProduct(camToBh, camForward) <= 0.0f) ? 1 : 0;
            lensCount++;
        }

        SetShaderValueV(lensingShader, lensPosLoc,    lensScreenPos, SHADER_UNIFORM_VEC2,  lensCount);
        SetShaderValueV(lensingShader, lensRadiusLoc, lensRadius,    SHADER_UNIFORM_FLOAT, lensCount);
        SetShaderValueV(lensingShader, behindCamLoc,  lensBehind,    SHADER_UNIFORM_INT,   lensCount);
        SetShaderValue(lensingShader, lensCountLoc,  &lensCount,    SHADER_UNIFORM_INT);

        // ---- Age, evolve and orbit every system ---------------------------
        for (int i = 0; i < STAR_LIMIT; i++) {
            BaseStar* star = star_systems[i]->central_star;
            if (star->dead) continue;

            float age_speed = random_float(5.0f, 125.0f);
            star->age += age_speed * dt;
            EvolveStar(star, PALE_YELLOW);
            UpdateSystemOrbits(star_systems[i], star, blackhole, totalTime);
        }

        // ---- Rotate every neutron star ------------------------------------

        for (NeutronStar* nstar:nstars) {
            if (nstar->dead) continue;

            float age_speed = random_float(5.0f, 125.0f);
            nstar->age += age_speed * dt;
            nstar->rotation = fmodf(nstar->rotation + 15.0f * frameDt, 2.0f * PI);
        }

        // ---- Collisions ----------------------------------------------------
        for (int x = 0; x < STAR_LIMIT; x++) {
            BaseStar* star1 = stars[x];
            if (star1->dead) continue;

            for (int y = x + 1; y < STAR_LIMIT; y++) {
                BaseStar* star2 = stars[y];
                if (star2->dead) continue;

                if (CheckCollisionSpheres(star1->pos, star1->size/2, star2->pos, star2->size/2)) {
                    MergeStars(star1, star2);
                    if (star1->dead) break;
                }
            }

            if (star1->system != nullptr) AbsorbDebris(star1, star1->system);
        }

        for (int x = 0; x < NEUTRONSTAR_LIMIT; x++) {
            NeutronStar* nstar1 = nstars[x];
            if (nstar1->dead) continue;

            for (int y = x + 1; y < NEUTRONSTAR_LIMIT; y++) {
                NeutronStar* nstar2 = nstars[y];
                if (nstar2->dead) continue;

                if (CheckCollisionSpheres(nstar1->pos, nstar1->size/2, nstar2->pos, nstar2->size/2)) {
                    MergeStars(nstar1, nstar2);
                    if (nstar1->dead) break;
                }
            }
        }

        for (int x = 0; x < STAR_LIMIT; x++) {
            BaseStar* star = stars[x];
            if (star->dead) continue;

            for (int y = 0; y < NEUTRONSTAR_LIMIT; y++) {
                NeutronStar* nstar = nstars[y];
                if (nstar->dead) continue;

                if (CheckCollisionSpheres(star->pos, star->size/2, nstar->pos, nstar->size/2)) {
                    MergeStars(star, nstar);
                    if (star->dead) break;
                }
            }
        }

        // ---- Render 3D scene to texture -----------------------------------
        BeginTextureMode(target);
            ClearBackground(BLACK);
            BeginMode3D(cam);

                // Solid bodies
                for (int i = 0; i < STAR_LIMIT; i++) {
                    Star_System* system = star_systems[i];
                    BaseStar*    star   = system->central_star;

                    if (!star->dead && !star->black_hole) {
                        DrawSphereEx(star->pos, star->size, 16, 16, star->color);
                    }
                    for (Planet* planet : system->planets) {
                        if (planet->dead || Vector3Distance(planet->pos, cam.position) >= view_out) continue;
                        DrawSphereEx(planet->pos, planet->size, 9, 9, planet->color);
                    }
                    for (Moon* moon : system->moons) {
                        if (moon->dead || Vector3Distance(moon->pos, cam.position) >= view_out) continue;
                        DrawSphereEx(moon->pos, moon->size, 8, 8, moon->color);
                    }
                    for (Asteroid* asteroid : system->asteroids) {
                        if (asteroid->dead || Vector3Distance(asteroid->pos, cam.position) >= view_out) continue;
                        DrawSphereEx(asteroid->pos, asteroid->size, 6, 6, asteroid->color);
                    }
                }

                for (NeutronStar* nstar:nstars) {
                    if (!nstar->dead) DrawSphereEx(nstar->pos, nstar->size, 16, 16, nstar->color);
                }

                for (Nebula* nebula:nebulas) {
                    if (!nebula->dead) DrawSphereEx(nebula->pos, nebula->size, 16, 16, nebula->color);
                }

                // Additive glow pass: accretion halo, supernovas, star flares
                rlSetBlendMode(BLEND_ADDITIVE);

                for (int i = 0; i < STAR_LIMIT; i++) {
                    if (stars[i]->dead || !stars[i]->black_hole) continue;
                    DrawSphereEx(stars[i]->pos, stars[i]->size * 1.0125f, 32, 32, HORIZON_YELLOW);
                }
                rlDisableDepthMask();
                for (int i = 0; i < MAX_SUPERNOVAS; i++) {
                    if (supernovas[i].active) DrawSupernovaFireball(supernovas[i], starlight, cam);
                }
                rlEnableDepthMask();
                for (int i = 0; i < STAR_LIMIT; i++) {
                    if (stars[i]->dead || stars[i]->black_hole) continue;
                    DrawBillboard(cam, starlight, stars[i]->pos, stars[i]->size * 13.0f, WHITE);
                }

                // Black hole event horizon (drawn last, opaque)
                rlSetBlendMode(BLEND_ALPHA);
                for (int i = 0; i < STAR_LIMIT; i++) {
                    if (stars[i]->dead || !stars[i]->black_hole) continue;
                    DrawSphereEx(stars[i]->pos, stars[i]->size, 32, 32, BLACK);
                }

                rlSetBlendMode(BLEND_ADDITIVE);
                rlDisableDepthMask();
                rlDisableBackfaceCulling();
                for (int n = 0; n < NEUTRONSTAR_LIMIT; n++) {
                    NeutronStar* nstar = nstars[n];
                    if (nstar->dead) continue;

                    Vector3 dir = { sinf(nstar->tilt) * cosf(nstar->rotation),
                                    cosf(nstar->tilt),
                                    sinf(nstar->tilt) * sinf(nstar->rotation) };

                    for (int side = -1; side <= 1; side += 2) {
                        Vector3 axis = Vector3Scale(dir, (float)side);
                        for (int s = 0; s < nstar->segments; s++) {
                            float t0 = (float)s / nstar->segments;
                            float t1 = (float)(s + 1) / nstar->segments;
                            float tm = 0.5f * (t0 + t1);

                            Vector3 a  = Vector3Add(nstar->pos, Vector3Scale(axis, nstar->beamLength * t0));
                            Vector3 b  = Vector3Add(nstar->pos, Vector3Scale(axis, nstar->beamLength * t1));
                            float   r0 = nstar->size * 0.3f + t0 * nstar->beamLength * 0.05f;
                            float   r1 = nstar->size * 0.3f + t1 * nstar->beamLength * 0.05f;

                            Color c = { 170, 205, 255, (unsigned char)(70.0f * powf(1.0f - tm, 1.5f)) };
                            DrawCylinderEx(a, b, r0, r1, 8, c);
                        }
                    }
                }
                rlEnableBackfaceCulling();
                rlEnableDepthMask();
                rlSetBlendMode(BLEND_ALPHA);

            EndMode3D();
        EndTextureMode();

        // ---- Composite to screen through lensing shader -------------------
        BeginDrawing();
            ClearBackground(BLACK);

            BeginShaderMode(lensingShader);
                DrawTextureRec(target.texture,
                               { 0, 0, (float)target.texture.width, (float)-target.texture.height },
                               { 0, 0 }, WHITE);
            EndShaderMode();

            // Labels
            for (int i = 0; i < STAR_LIMIT; i++) {
                Star_System* system = star_systems[i];
                BaseStar*    star   = system->central_star;

                if (!star->dead) {
                    DrawLabel(star->full_name, star->pos, cam, camForward, LABEL_MAX_DEPTH * 8.5, star->black_hole);
                    if (Vector3Distance(star->pos, cam.position) && IsPointInCameraView(star->pos, cam)) {
                        Vector2 screenPos = GetWorldToScreen(star->pos, cam);
                        DrawCircleV(screenPos, star->size / 50, star->color);
                    }
                }
                for (Planet* planet : system->planets) {
                    if (!planet->dead) {
                        DrawLabel(planet->full_name, planet->pos, cam, camForward, LABEL_MAX_DEPTH, false);
                    }
                }
                for (Moon* moon : system->moons) {
                    if (!moon->dead) {
                        DrawLabel(moon->full_name, moon->pos, cam, camForward, LABEL_MAX_DEPTH, false);
                    }
                }
            }
            for (int n = 0; n < NEBULA_LIMIT; n++) {
                if (!nebulas[n]->dead) {
                    DrawLabel(nebulas[n]->full_name, nebulas[n]->pos, cam, camForward, LABEL_MAX_DEPTH * 7.5, false);
                }
            }
            for (int n = 0; n < NEUTRONSTAR_LIMIT; n++) {
                if (!nstars[n]->dead) {
                    DrawLabel(nstars[n]->full_name, nstars[n]->pos, cam, camForward, LABEL_MAX_DEPTH * 7.5, false);
                }
            }

            inspector.Draw({ ((float)SCREEN_WIDTH/4)*3, 0, 360, 720 }, *body, &previewRT);
            store.Draw(objectStoreBounds, presets);

            DrawFPS(10, 10);
        EndDrawing();
    }

    // ========================================================================
    //  Cleanup
    // ========================================================================
    for (int i = 0; i < STAR_LIMIT; i++) {
        if (star_systems[i] != nullptr) {
            for (Planet*   p : star_systems[i]->planets)   delete p;
            for (Moon*     m : star_systems[i]->moons)     delete m;
            for (Asteroid* a : star_systems[i]->asteroids) delete a;
            delete star_systems[i];
        }
        delete stars[i];
    }
    for (NeutronStar* n : nstars) delete n;

    delete body;

    UnloadTexture(starlight);
    UnloadRenderTexture(target);
    UnloadRenderTexture(previewRT);
    UnloadShader(lensingShader);
    CloseTweenService();
    CloseWindow();
    return 0;
}
