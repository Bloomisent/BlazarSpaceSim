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
    void UpdateBuckets(const std::vector<Star*>& stars, const std::vector<NeutronStar*>& nstars, const std::vector<Nebula*>& nebulas, const std::vector<std::variant<GasPlanet*, RockyPlanet*>>& roguePlanets);
    template <typename Func>
    void ForEachNearbyBody(Vector3 centerPos, int maxRadius, Func&& callback) {
        int chunkRadius = static_cast<int>(std::ceil(static_cast<float>(maxRadius) / static_cast<float>(CHUNK_SIZE)));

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

        const float paddedRadius = static_cast<float>(maxRadius) + CHUNK_SIZE;
        const float paddedDistSq = paddedRadius * paddedRadius;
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
