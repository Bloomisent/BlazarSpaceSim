#pragma  once

#include <raylib.h>
#include <vector>

#include "../../include/types.h"
#include "../../include/config.h"
#include "../../include/core/chunk.h"

float random_float(float min, float max);
Vector3 random_pos();
Color random_color();
void generate_random_name(char* out_name, int max_len);
void RandomizeOrbit(OrbitElements& orbit, float a, float eMin, float eMax, float iRange) ;
void DrawSupernovaFireball(const SupernovaEffect& fx, const Texture2D& sprite, const Camera3D& camera);
void UnbindStar(BaseStar* s, const BaseStar* bh, Vector3 kick);
void Blast(Vector3 origin, float strength, float radius, std::vector<NeutronStar*>& nstars, std::vector<BaseStar*>& stars, const BaseStar* bh);
void SpawnSupernova(Vector3 position, float endgoal);
void UpdateSupernovas();

//  N-body gravity

// Acceleration on `at` caused by a body of `mass` located at `from`.
Vector3 GravityPull(Vector3 at, Vector3 from, float mass);
Vector3 ComputeGravityAccel(Vector3 posA, Vector3 posB, float massB, float softeningSq = 25.0f);
void UpdateStarsGravityChunked(std::vector<BaseStar*>& stars, std::vector<NeutronStar*>& nstars, const std::vector<BaseStar*>& galacticCores, ChunkManager& chunkManager, float dt);
void UpdateStarsGravity(std::vector<BaseStar*>& stars, std::vector<NeutronStar*>& nstars, float dt);

//  Stellar evolution

// Enters a new life phase once; returns true only on the frame it happens.
bool EnterPhase(BaseStar* star, int phase, float massScale);
void EvolveStar(BaseStar* star, Color paleYellow);

//  Orbit updates

void UpdateSystemOrbits(Star_System* system, BaseStar* star, BaseStar* black_hole, float t);

//  Collisions

void MergeStars(BaseStar* a, BaseStar* b);
void MergeStars(NeutronStar* a, NeutronStar* b);
void MergeStars(BaseStar* a, NeutronStar* b);
void AbsorbDebris(BaseStar* star, Star_System* system);
void DrawLabel(const char* text, Vector3 worldPos, const Camera3D& camera, Vector3 camForward, float maxDepth, bool bh);

// Galaxies

void MakeCore(BaseStar* s, const char* name);

// First star in the block becomes the core; the rest orbit it. spin = +1 or -1.
void BuildGalaxy(std::vector<BaseStar*>& stars, std::vector<NeutronStar*>& nstars, int first, int count, Vector3 centre, Vector3 drift, float spin, const char* coreName);

// Utilities

bool IsPointInCameraView(Vector3 point, Camera3D camera);
