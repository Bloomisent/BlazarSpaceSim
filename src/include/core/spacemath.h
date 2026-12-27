#pragma once

#include <raylib.h>
#include <cmath>
#include <variant>

#include "../core/chunk.h"
#include "../types.h"

extern SupernovaEffect supernovas[];
extern std::vector<Star*> stars;
extern std::vector<NeutronStar*> nstars;
extern std::vector<Nebula*> nebulas;
extern std::vector<std::variant<GasPlanet*, RockyPlanet*>> roguePlanets;

extern Star* blackhole;

Vector3 GetKeplerPosition(OrbitElements orb, float parentMass, float time);
float SolveEccentricAnomaly(float M, float e);

void RandomizeOrbit(OrbitElements& orbit, float a, float eMin, float eMax, float iRange) ;
void DrawSupernovaFireball(const SupernovaEffect& fx, const Texture2D& sprite, const Camera3D& camera);
void UnbindStar(Star* s, const Star* bh, Vector3 kick);
void Blast(Vector3 origin, float strength, float radius, const Star* bh);
void SpawnSupernova(Vector3 position, float endgoal);
void UpdateSupernovas();

Vector3 GravityPull(Vector3 at, Vector3 from, float mass);
Vector3 ComputeGravityAccel(Vector3 posA, Vector3 posB, float massB, float softeningSq = 25.0f);
void UpdateStarsGravityChunked(const std::vector<Star*>& galacticCores, ChunkManager& chunkManager, float dt);

bool EnterPhase(Star* star, int phase, float massScale);
void EvolveStar(Star* star, Color paleYellow);

void UpdateSystemOrbits(Star_System* system, Star* star, Star* black_hole, float t);

void MergeStars(Star* a, Star* b);
void MergeStars(NeutronStar* a, NeutronStar* b);
void MergeStars(Star* a, NeutronStar* b);
void AbsorbDebris(Star* star, Star_System* system);
void DrawLabel(const char* text, Vector3 worldPos, const Camera3D& camera, Vector3 camForward, float maxDepth, bool bh);

void MakeCore(Star* s, const char* name);
void BuildGalaxy(int n, Vector3 centre, Vector3 drift, float spin, const char* coreName);

bool IsPointInCameraView(Vector3 point, Camera3D camera);
