#include <raylib.h>
#include <cmath>
#include <valarray>
#include <variant>

#include "../../include/utilities.h"
#include "../../include/core/spacemath.h"
#include "../../include/config.h"

Vector3 GetKeplerPosition(OrbitElements orb, float parentMass, float time) {
    const float mu = GRAVITY_G * parentMass;

    float n = sqrtf(mu / (orb.a * orb.a * orb.a));
    float M = fmodf(orb.M0 + n * time, 2.0f * PI);

    float E = M;
    for (int it = 0; it < 8; it++) {
        float f = E - orb.e * sinf(E) - M;
        float f_prime = 1.0f - orb.e * cosf(E);
        E -= f / f_prime;
    }

    float sinE = sinf(E);
    float cosE = cosf(E);
    float r = orb.a * (1.0f - orb.e * cosE);

    float sinV = (sqrtf(1.0f - orb.e * orb.e) * sinE) / (1.0f - orb.e * cosE);
    float cosV = (cosE - orb.e) / (1.0f - orb.e * cosE);
    float v = atan2f(sinV, cosV);

    float x_prime = r * cosf(v);
    float z_prime = r * sinf(v);

    float cosO = cosf(orb.Omega), sinO = sinf(orb.Omega);
    float cosw = cosf(orb.omega), sinw = sinf(orb.omega);
    float cosi = cosf(orb.i),     sini = sinf(orb.i);

    Vector3 pos;
    pos.x = x_prime * (cosw * cosO - sinw * cosi * sinO) - z_prime * (sinw * cosO + cosw * cosi * sinO);
    pos.y = x_prime * (sinw * sini)                      + z_prime * (cosw * sini);
    pos.z = x_prime * (cosw * sinO + sinw * cosi * cosO) - z_prime * (sinw * sinO - cosw * cosi * cosO);

    return pos;
}

float SolveEccentricAnomaly(float M, float e) {
    float E = M; // Initial guess
    for (int i = 0; i < 10; i++) {
        float f = E - e * sinf(E) - M;
        float f_prime = 1.0f - e * cosf(E);
        E = E - (f / f_prime);
    }
    return E;
};

void RandomizeOrbit(OrbitElements& orbit, float a, float eMin, float eMax, float iRange) {
    orbit.a     = a;
    orbit.e     = random_float(eMin, eMax);
    orbit.i     = random_float(-iRange, iRange);
    orbit.Omega = random_float(0.0f, 2.0f * PI);
    orbit.omega = random_float(0.0f, 2.0f * PI);
    orbit.M0    = random_float(0.0f, 2.0f * PI);
}

void DrawSupernovaFireball(const SupernovaEffect& fx, const Texture2D& sprite, const Camera3D& camera) {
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

void UnbindStar(Star* s, const Star* bh, Vector3 kick) {
    Vector3 rel     = Vector3Subtract(s->pos, bh->pos);
    float   r       = fmaxf(Vector3Length(rel), 1.0f);
    Vector3 tangent = Vector3Normalize({ rel.z, 0.0f, -rel.x });
    s->velocity = Vector3Add(Vector3Scale(tangent, sqrtf(GRAVITY_G * bh->mass / r)), kick);
    s->inOrbit  = false;
}

void Blast(Vector3 origin, float strength, float radius, const Star* bh) {
    for (NeutronStar* n : nstars) {
        if (n->dead) continue;
        Vector3 d = Vector3Subtract(n->pos, origin);
        float dist = Vector3Length(d);
        if (dist < 1.0f || dist > radius) continue;
        float f = 1.0f - dist / radius;
        n->velocity = Vector3Add(n->velocity, Vector3Scale(Vector3Normalize(d), strength * f * f));
    }
    for (Star* s : stars) {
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

void UpdateStarsGravity(float dt) {

    for (size_t i = 0; i < stars.size(); i++) {
        if (stars[i]->dead) continue;

        Vector3 accel = { 0, 0, 0 };
        for (size_t j = 0; j < stars.size(); j++) {
            if (i == j || stars[j]->dead) continue;
            accel = Vector3Add(accel, GravityPull(stars[i]->pos, stars[j]->pos, stars[j]->mass));
        }
        for (size_t j = 0; j < nstars.size(); j++) {
            if (nstars[j]->dead) continue;
            accel = Vector3Add(accel, GravityPull(stars[i]->pos, nstars[j]->pos, nstars[j]->mass));
        }
        for (size_t j = 0; j < nebulas.size(); j++) {
            if (nebulas[j]->dead) continue;
            accel = Vector3Add(accel, GravityPull(stars[i]->pos, nebulas[j]->pos, nebulas[j]->mass));
        }
        stars[i]->velocity = Vector3Add(stars[i]->velocity, Vector3Scale(accel, dt));
    }
    for (size_t i = 0; i < nstars.size(); i++) {
        if (nstars[i]->dead) continue;

        Vector3 accel = { 0.0f, 0.0f, 0.0f };
        for (size_t j = 0; j < nstars.size(); j++) {
            if (i == j || nstars[j]->dead) continue;
            accel = Vector3Add(accel, GravityPull(nstars[i]->pos, nstars[j]->pos, nstars[j]->mass));
        }
        for (size_t j = 0; j < stars.size(); j++) {
            if (stars[j]->dead) continue;
            accel = Vector3Add(accel, GravityPull(nstars[i]->pos, stars[j]->pos, stars[j]->mass));
        }
        for (size_t j = 0; j < nebulas.size(); j++) {
            if (nebulas[j]->dead) continue;
            accel = Vector3Add(accel, GravityPull(nstars[i]->pos, nebulas[j]->pos, nebulas[j]->mass));
        }
        nstars[i]->velocity = Vector3Add(nstars[i]->velocity, Vector3Scale(accel, dt));
    }
    for (size_t i = 0; i < nebulas.size(); i++) {
        if (nebulas[i]->dead) continue;

        Vector3 accel = { 0.0f, 0.0f, 0.0f };
        for (size_t j = 0; j < nebulas.size(); j++) {
            if (i == j || nebulas[j]->dead) continue;
            accel = Vector3Add(accel, GravityPull(nebulas[i]->pos, nebulas[j]->pos, nebulas[j]->mass));
        }
        for (size_t j = 0; j < stars.size(); j++) {
            if (stars[j]->dead) continue;
            accel = Vector3Add(accel, GravityPull(nebulas[i]->pos, stars[j]->pos, stars[j]->mass));
        }
        for (size_t j = 0; j < nstars.size(); j++) {
            if (nstars[j]->dead) continue;
            accel = Vector3Add(accel, GravityPull(nebulas[i]->pos, nstars[j]->pos, nstars[j]->mass));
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

Vector3 ComputeGravityAccel(Vector3 posA, Vector3 posB, float massB, float softeningSq) {
    Vector3 diff = { posB.x - posA.x, posB.y - posA.y, posB.z - posA.z };
    float distSq = diff.x * diff.x + diff.y * diff.y + diff.z * diff.z + softeningSq;
    float invDist = 1.0f / std::sqrt(distSq);
    float invDist3 = invDist * invDist * invDist;
    float factor = GRAVITY_G * massB * invDist3;
    return { diff.x * factor, diff.y * factor, diff.z * factor };
}

void UpdateStarsGravityChunked(const std::vector<Star*>& galacticCores, ChunkManager& chunkManager, float dt){
    auto applyGravityToBody = [&](auto* bodyA) {
        if (!bodyA || bodyA->dead) return;

        Vector3 totalAccel = { 0.0f, 0.0f, 0.0f };

        // 1. Long-range pull from supermassive galaxy cores
        for (Star* core : galacticCores) {
            if (!core || core->dead || (void*)core == (void*)bodyA) continue;
            Vector3 a = ComputeGravityAccel(bodyA->pos, core->pos, core->mass);
            totalAccel.x += a.x;
            totalAccel.y += a.y;
            totalAccel.z += a.z;
        }

        // 2. Short-range pull from local & adjacent chunks (3x3x3 neighborhood)
        chunkManager.ForEachNearbyBody(bodyA->pos, 1, [&](SpatialBody& neighbor) {
            std::visit([&](auto* bodyB) {
                if (!bodyB || bodyB->dead || (void*)bodyB == (void*)bodyA) return;

                // Skip if bodyB is already in galacticCores so we don't double-count its gravity
                if constexpr (std::is_same_v<decltype(bodyB), Star*>) {
                    for (Star* core : galacticCores) {
                        if (bodyB == core) return;
                    }
                }

                // Nebulae are diffuse gas clouds; skip unless you want them pulling stars
                Vector3 a = ComputeGravityAccel(bodyA->pos, bodyB->pos, bodyB->mass);
                totalAccel.x += a.x;
                totalAccel.y += a.y;
                totalAccel.z += a.z;
            }, neighbor);
        });

        // Symplectic Euler integration (stable for orbital mechanics)
        bodyA->velocity.x += totalAccel.x * dt;
        bodyA->velocity.y += totalAccel.y * dt;
        bodyA->velocity.z += totalAccel.z * dt;
    };

    for (Star* s : stars) applyGravityToBody(s);
    for (NeutronStar* ns : nstars) applyGravityToBody(ns);
    for (Nebula* nb : nebulas) applyGravityToBody(nb);

    // Advance positions after all accelerations are computed
    for (Star* s : stars) {
        if (s && !s->dead) {
            s->pos.x += s->velocity.x * dt;
            s->pos.y += s->velocity.y * dt;
            s->pos.z += s->velocity.z * dt;
        }
    }
    for (NeutronStar* ns : nstars) {
        if (ns && !ns->dead) {
            ns->pos.x += ns->velocity.x * dt;
            ns->pos.y += ns->velocity.y * dt;
            ns->pos.z += ns->velocity.z * dt;
        }
    }
    for (Nebula* nb : nebulas) {
        if (nb && !nb->dead) {
            nb->pos.x += nb->velocity.x * dt;
            nb->pos.y += nb->velocity.y * dt;
            nb->pos.z += nb->velocity.z * dt;
        }
    }
}

// ----------------------------------------------------------------------------
//  Stellar evolution
// ----------------------------------------------------------------------------

// Enters a new life phase once; returns true only on the frame it happens.
bool EnterPhase(Star* star, int phase, float massScale) {
    if (star->mass_changed == phase) return false;
    star->phase = phase;
    star->mass_changed = phase;
    star->mass *= massScale;
    return true;
}

void EvolveStar(Star* star, Color paleYellow) {
    if (star->black_hole) return;
    const bool massive = star->original_mass >= (STAR_MAX_RADIUS * 0.65f) * 155.0f;

    if (massive) {
        if (star->age >= 100000) {
            if (EnterPhase(star, 6, 0.715f)) {
                SpawnSupernova(star->pos, star->radius * 15.35);
                Blast(star->pos, 90, 3000, blackhole);
                star->radius = 15.0f;
                star->black_hole = true;
                snprintf(star->full_name, sizeof(star->full_name), "%s | BLACK HOLE", star->name);
                star->color = BLACK;
            }
        } else if (star->age >= 90000) {
            if (EnterPhase(star, 5, 0.715f)) { star->radius *= 1.4f;  star->color = RED; }
        } else if (star->age >= 40000) {
            if (EnterPhase(star, 4, 0.715f)) { star->radius *= 5.0f;  star->color = RED; }
        } else if (star->age >= 27500) {
            if (EnterPhase(star, 3, 0.715f)) { star->radius *= 15.0f; star->color = ORANGE; }
        } else if (star->age >= 16500) {
            if (EnterPhase(star, 2, 1.45f))  { star->radius *= 1.55f; star->color = YELLOW; }
        } else if (star->age >= 8500) {
            if (EnterPhase(star, 1, 1.15f))  { star->radius *= 1.1f;  star->color = paleYellow; }
        }
    } else {
        if (star->age >= 40000) {
            if (EnterPhase(star, 4, 0.65f))  { star->radius = 1.65f;  star->color = WHITE; }
        } else if (star->age >= 27500) {
            if (EnterPhase(star, 3, 0.715f)) { star->radius *= 15.0f; star->color = RED; }
        } else if (star->age >= 16500) {
            if (EnterPhase(star, 2, 1.45f))  { star->radius *= 1.55f; star->color = YELLOW; }
        } else if (star->age >= 8500) {
            if (EnterPhase(star, 1, 1.15f))  { star->radius *= 1.1f;  star->color = WHITE; }
        }
    }
}

// ----------------------------------------------------------------------------
//  Orbit updates
// ----------------------------------------------------------------------------

void UpdateSystemOrbits(Star_System* system, Star* star, Star* black_hole, float t) {
    if (star->inOrbit) {
        Vector3 rel = GetKeplerPosition(star->orbit, black_hole->mass, t);
        star->pos   = Vector3Add(black_hole->pos, rel);
    }

    for (std::variant<GasPlanet*, RockyPlanet*> planet : system->planets) {
        std::visit([&](auto* ptr) {
            if (ptr->dead) return;
            ptr->pos = Vector3Add(star->pos, GetKeplerPosition(ptr->orbit, star->mass, t));
        }, planet);
    }

    for (Moon* moon : system->moons) {
        if (moon->dead) continue;
        std::visit([&](auto* ptr) {
            if (ptr->dead) { moon->dead = true; return; }   // parent swallowed
            moon->pos = Vector3Add(ptr->pos, GetKeplerPosition(moon->orbit, ptr->mass, t));
        }, moon->parent);
    }

    for (Asteroid* asteroid : system->asteroids) {
        if (asteroid->dead) continue;
        asteroid->pos = Vector3Add(star->pos, GetKeplerPosition(asteroid->orbit, star->mass, t));
    }
}

// ----------------------------------------------------------------------------
//  Collisions
// ----------------------------------------------------------------------------

void MergeStars(Star* a, Star* b) {
    if (!a || !b || a == b || a->dead || b->dead) return;
    Star* winner = (a->mass > b->mass) ? a : b;
    Star* loser  = (a->mass > b->mass) ? b : a;

    if (loser->black_hole && !winner->black_hole) std::swap(winner, loser);
    if (loser->black_hole && winner->black_hole) {
        Star_System* from = loser->system;
        Star_System* to   = winner->system;
        if (from != nullptr && to != nullptr && from != to) {
            for (std::variant<GasPlanet*, RockyPlanet*> planet : from->planets) {
                std::visit([&](auto* ptr) {
                    if (!ptr->dead) {
                        RandomizeOrbit(ptr->orbit, winner->radius * 5.0f + random_float(6, 15) * 85.0f, 0.01f, 0.08f, 0.1f);
                    }
                }, planet);
                to->planets.push_back(planet);
            }
            for (Asteroid* asteroid : from->asteroids) {
                if (!asteroid->dead) {
                    RandomizeOrbit(asteroid->orbit,
                                   winner->radius * 5.0f + (int)random_float(15, 60) * 85.0f,
                                   0.01f, 0.08f, 0.1f);
                }
                to->asteroids.push_back(asteroid);
            }
            for (Moon* moon : from->moons) to->moons.push_back(moon);   // orbit their parent planet

            from->planets.clear();
            from->moons.clear();
            from->asteroids.clear();
        }

        float total_mass = winner->mass + loser->mass;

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
            for (std::variant<GasPlanet*, RockyPlanet*> planet: from->planets) {
                std::visit([&](auto* ptr) {
                    if (!ptr->dead) {
                        RandomizeOrbit(ptr->orbit, winner->radius * 5.0f + random_float(6, 15) * 85.0f, 0.01f, 0.08f, 0.1f);
                    }
                }, planet);
                to->planets.push_back(planet);
            }
            for (Asteroid* asteroid : from->asteroids) {
                if (!asteroid->dead) {
                    RandomizeOrbit(asteroid->orbit,
                                   winner->radius * 5.0f + (int)random_float(15, 60) * 85.0f,
                                   0.01f, 0.08f, 0.1f);
                }
                to->asteroids.push_back(asteroid);
            }
            for (Moon* moon : from->moons) to->moons.push_back(moon);   // orbit their parent planet

            from->planets.clear();
            from->moons.clear();
            from->asteroids.clear();
        }

        float total_mass = winner->mass + loser->mass;

        loser->dead   = true;
        loser->system = nullptr;
        SpawnSupernova(loser->pos, loser->radius * 15.45);
        Blast(loser->pos, 40, 3000, blackhole);

        // Conserve momentum
        Vector3 p1 = Vector3Scale(winner->velocity, winner->mass);
        Vector3 p2 = Vector3Scale(loser->velocity,  loser->mass);
        winner->mass  = total_mass;
        winner->velocity = Vector3Scale(Vector3Add(p1, p2), 1.0f / total_mass);
    }

    if (!winner->black_hole) {
        if (winner->radius > 150.0f) winner->radius = 150.0f;
        else winner->radius += loser->radius / loser->mass * 1.45;
    }
}

void MergeStars(NeutronStar* a, NeutronStar* b) {
    if (!a || !b || a == b || a->dead || b->dead) return;
    NeutronStar* winner = (a->mass > b->mass) ? a : b;
    NeutronStar* loser  = (a->mass > b->mass) ? b : a;

    // Hand the loser's planets, moons and asteroids to the winner's system on new orbits.
    // (Dead objects are moved too, so ownership stays unique and moon->parent never dangles.)
    float total_mass = winner->mass + loser->mass;

    loser->dead = true;
    SpawnSupernova(loser->pos, loser->radius * 125.25);
    Blast(loser->pos, 40, 3000, blackhole);

    // Conserve momentum
    Vector3 p1 = Vector3Scale(winner->velocity, winner->mass);
    Vector3 p2 = Vector3Scale(loser->velocity,  loser->mass);
    winner->mass  = total_mass;
    winner->velocity = Vector3Scale(Vector3Add(p1, p2), 1.0f / total_mass);
}

void MergeStars(Star* a, NeutronStar* b) {
    if (!a || !b || a->dead || b->dead) return;
    if (a->mass > b->mass || a->black_hole) {
        b->dead = true;

        float total_mass = a->mass + b->mass;

        SpawnSupernova(b->pos, b->radius * 134.25);
        Blast(b->pos, 40, 3000, blackhole);

        // Conserve momentum
        Vector3 p1 = Vector3Scale(a->velocity, a->mass);
        Vector3 p2 = Vector3Scale(b->velocity, b->mass);
        a->mass  = total_mass;
        a->velocity = Vector3Scale(Vector3Add(p1, p2), 1.0f / total_mass);

        if (!a->black_hole) {
            a->radius += b->radius / b->mass * 1.45;
            if (a->radius > 150.0f) a->radius = 150.0f;
        }
    } else {
        Star_System* from = a->system;
        if (from != nullptr) {
            for (auto x : from->planets) {
                std::visit([&](auto* ptr) {
                    delete ptr;
                }, x);
            }
            for (auto x : from->moons) delete x;
            for (auto x : from->asteroids) delete x;
            from->planets.clear();
            from->moons.clear();
            from->asteroids.clear();
        }

        float total_mass = b->mass + a->mass;

        a->system = nullptr;
        a->dead = true;
        SpawnSupernova(a->pos, a->radius * 15.45);
        Blast(a->pos, 40, 3000, blackhole);

        // Conserve momentum
        Vector3 p1 = Vector3Scale(b->velocity, b->mass);
        Vector3 p2 = Vector3Scale(a->velocity, a->mass);
        b->mass  = total_mass;
        b->velocity = Vector3Scale(Vector3Add(p1, p2), 1.0f / total_mass);
    }
}

void AbsorbDebris(Star* star, Star_System* system) {
    for (std::variant<GasPlanet*, RockyPlanet*> planet : system->planets) {
        std::visit([&](auto* ptr) {
            if (star->dead || ptr->dead) return;
            if (CheckCollisionSpheres(star->pos, star->radius, ptr->pos, ptr->radius)) {
                ptr->dead = true;
                star->mass  += ptr->mass;
            }
        }, planet);
    }
    for (Moon* moon : system->moons) {
        if (star->dead || moon->dead) continue;
        if (CheckCollisionSpheres(star->pos, star->radius, moon->pos, moon->radius)) {
            moon->dead = true;
            star->mass += moon->mass;
        }
    }
    for (Asteroid* asteroid : system->asteroids) {
        if (star->dead || asteroid->dead) continue;
        if (CheckCollisionSpheres(star->pos, star->radius, asteroid->pos, asteroid->radius)) {
            asteroid->dead = true;
            star->mass    += asteroid->mass;
        }
    }
}

// maxDepth <= 0 means "no distance limit".
void DrawLabel(const char* text, Vector3 worldPos, const Camera3D& camera, Vector3 camForward, float maxDepth, bool bh) {
    Vector3 toObj = Vector3Subtract(worldPos, camera.position);
    float depth = Vector3DotProduct(toObj, camForward);

    if (depth <= 0.0f) return;
    if (maxDepth > 0.0f && (depth >= maxDepth && bh == false)) return;

    Vector2 s = GetWorldToScreen(worldPos, camera);
    if (s.x < 0 || s.x > SCREEN_WIDTH || s.y < 0 || s.y > SCREEN_HEIGHT) return;

    int width = MeasureText(text, 20);
    DrawText(text, (int)s.x - width / 2, (int)s.y - 35, 20, YELLOW);
}

// ----------------------------------------------------------------------------
// Galaxies
// ----------------------------------------------------------------------------

void MakeCore(Star* s, const char* name) {
    InitNames(s, name, " | Supermassive Black Hole");
    s->mass = s->original_mass = CORE_MASS * random_float(0.65, 3.8);
    s->radius = 850.0f;
    s->color = BLACK;
    s->black_hole = true;
    s->inOrbit = false;
    s->age = 0;
}

static void SetCircularOrbit(Vector3& pos, Vector3& velocity, Vector3 centre, Vector3 drift, float spin) {
    constexpr int ARM_COUNT = 3;
    float r = random_float(GALAXY_R_MIN, GALAXY_R_MAX);

    int arm = (int)random_float(0.0f, (float)ARM_COUNT);
    float armOffset = arm * (2.0f * PI / ARM_COUNT);
    float spiral = 3.0f * spin * logf(r / GALAXY_R_MIN);

    float theta = armOffset + spiral + random_float(-0.22f, 0.22f);
    Vector3 radial = (Vector3){ cosf(theta), 0.0f, sinf(theta) };
    Vector3 tangent = (Vector3){ -sinf(theta) * spin, 0.0f, cosf(theta) * spin };

    float vCirc = sqrtf(GRAVITY_G * CORE_MASS / r);
    pos = Vector3Add(centre, Vector3Scale(radial, r));
    velocity = Vector3Add(drift, Vector3Scale(tangent, vCirc * random_float(0.9f, 1.05f)));
}

// First star in the block becomes the core; the rest orbit it. spin = +1 or -1.
void BuildGalaxy(int n, Vector3 centre, Vector3 drift, float spin, const char* coreName) {
    int starCount = STARS_PER_GALAXY;
    int nstarCount = NEUTRONSTARS_PER_GALAXY;
    int nebulaCount = NEBULAS_PER_GALAXY;

    int starsFirst = (STARS_PER_GALAXY*n)+1; int nstarsFirst = NEUTRONSTARS_PER_GALAXY*n; int nebulaFirst = NEBULAS_PER_GALAXY*n;

    MakeCore(stars[starsFirst], coreName);
    stars[starsFirst]->pos = centre;
    stars[starsFirst]->velocity = drift;

    for (int i = 1; i < starCount; i++) {
        if (starsFirst + i >= stars.size()) break;
        Star* s = stars[starsFirst + i];
        SetCircularOrbit(s->pos, s->velocity, centre, drift, spin);
        s->pos.y = random_float(-10.5f, 22.25f);
        s->inOrbit = false;
    }

    for (int i = 0; i < nstarCount; i++) {
        if (nstarsFirst + i >= nstars.size()) break;
        NeutronStar* ns = nstars[nstarsFirst + i];
        SetCircularOrbit(ns->pos, ns->velocity, centre, drift, spin);
        ns->pos.y = random_float(-10.5f, 22.25f);
    }

    for (int i = 0; i < nebulaCount; i++) {
        if (nebulaFirst + i >= nebulas.size()) break;
        Nebula* neb = nebulas[nebulaFirst + i];
        SetCircularOrbit(neb->pos, neb->velocity, centre, drift, spin);
        neb->pos.y = random_float(-10.5f, 22.25f);
    }
}
