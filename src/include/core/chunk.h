#pragma once

#include <vector>
#include <variant>

#include <raylib.h>

#include "../../include/types.h"

class ChunkManager {
public:
    std::unordered_map<ChunkCoord, Chunk, ChunkCoordHash> chunks;

    static ChunkCoord WorldToChunk(Vector3 pos);
    static Vector3 ChunkToWorldCorner(ChunkCoord coord);

    // Call once after UpdateStarsGravity()
    void UpdateBuckets(const std::vector<BaseStar*>& stars, const std::vector<NeutronStar*>& nstars, const std::vector<Nebula*>& nebulas);
    template <typename Func>
    void ForEachNearbyBody(Vector3 centerPos, int maxRadius, Func&& callback) {
        // Only use 3D grid neighbor search for tiny radii (like collisions where radius == 1 chunk)
        int chunkRadius = static_cast<int>(std::ceil(maxRadius / CHUNK_SIZE));

        if (chunkRadius <= 2) {
            ChunkCoord center = WorldToChunk(centerPos);
            for (int dx = -chunkRadius; dx <= chunkRadius; ++dx) {
                for (int dy = -chunkRadius; dy <= chunkRadius; ++dy) {
                    for (int dz = -chunkRadius; dz <= chunkRadius; ++dz) {
                        auto it = chunks.find({center.x + dx, center.y + dy, center.z + dz});
                        if (it != chunks.end()) {
                            for (SpatialBody& body : it->second.bodies) callback(body);
                        }
                    }
                }
            }
            return;
        }

        // For large render/label distances, iterate ONLY over non-empty chunks!
        const float paddedDistSq = (maxRadius + CHUNK_SIZE) * (maxRadius + CHUNK_SIZE);
        for (auto& [coord, chunk] : chunks) {
            if (chunk.bodies.empty()) continue;

            Vector3 chunkCenter = {
                (coord.x + 0.5f) * CHUNK_SIZE,
                (coord.y + 0.5f) * CHUNK_SIZE,
                (coord.z + 0.5f) * CHUNK_SIZE
            };

            float dx = chunkCenter.x - centerPos.x;
            float dy = chunkCenter.y - centerPos.y;
            float dz = chunkCenter.z - centerPos.z;
            if ((dx * dx + dy * dy + dz * dz) <= paddedDistSq) {
                for (SpatialBody& body : chunk.bodies) {
                    callback(body);
                }
            }
        }
    }
};
