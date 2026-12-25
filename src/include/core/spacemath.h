#pragma once

#include <raylib.h>
#include <cmath>

#include "../core/chunk.h"
#include "../types.h"

extern SupernovaEffect supernovas[];
extern std::vector<BaseStar*> stars;
extern std::vector<NeutronStar*>  nstars;
extern std::vector<Nebula*> nebulas;

extern BaseStar* blackhole;

Vector3 GetKeplerPosition(OrbitElements orb, float parentMass, float time);
float SolveEccentricAnomaly(float M, float e);

void RandomizeOrbit(OrbitElements& orbit, float a, float eMin, float eMax, float iRange) ;
void DrawSupernovaFireball(const SupernovaEffect& fx, const Texture2D& sprite, const Camera3D& camera);
void UnbindStar(BaseStar* s, const BaseStar* bh, Vector3 kick);
void Blast(Vector3 origin, float strength, float radius, std::vector<NeutronStar*>& nstars, std::vector<BaseStar*>& stars, const BaseStar* bh);
void SpawnSupernova(Vector3 position, float endgoal);
void UpdateSupernovas();

Vector3 GravityPull(Vector3 at, Vector3 from, float mass);
Vector3 ComputeGravityAccel(Vector3 posA, Vector3 posB, float massB, float softeningSq = 25.0f);
void UpdateStarsGravityChunked(std::vector<BaseStar*>& stars, std::vector<NeutronStar*>& nstars, const std::vector<BaseStar*>& galacticCores, ChunkManager& chunkManager, float dt);
void UpdateStarsGravity(std::vector<BaseStar*>& stars, std::vector<NeutronStar*>& nstars, float dt);

bool EnterPhase(BaseStar* star, int phase, float massScale);
void EvolveStar(BaseStar* star, Color paleYellow);

void UpdateSystemOrbits(Star_System* system, BaseStar* star, BaseStar* black_hole, float t);

void MergeStars(BaseStar* a, BaseStar* b);
void MergeStars(NeutronStar* a, NeutronStar* b);
void MergeStars(BaseStar* a, NeutronStar* b);
void AbsorbDebris(BaseStar* star, Star_System* system);
void DrawLabel(const char* text, Vector3 worldPos, const Camera3D& camera, Vector3 camForward, float maxDepth, bool bh);

void MakeCore(BaseStar* s, const char* name);
void BuildGalaxy(std::vector<BaseStar*>& stars, std::vector<NeutronStar*>& nstars, int first, int count, Vector3 centre, Vector3 drift, float spin, const char* coreName);

bool IsPointInCameraView(Vector3 point, Camera3D camera);
