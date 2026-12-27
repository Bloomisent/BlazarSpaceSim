#include <raylib.h>

#include "../../include/core/chunk.h"

ChunkCoord ChunkManager::WorldToChunk(Vector3 pos) {
    return ChunkCoord{
        static_cast<int32_t>(std::floor(pos.x / CHUNK_SIZE)),
        static_cast<int32_t>(std::floor(pos.y / CHUNK_SIZE)),
        static_cast<int32_t>(std::floor(pos.z / CHUNK_SIZE))
    };
}

Vector3 ChunkManager::ChunkToWorldCorner(ChunkCoord coord) {
    return Vector3{
        static_cast<float>(coord.x) * CHUNK_SIZE,
        static_cast<float>(coord.y) * CHUNK_SIZE,
        static_cast<float>(coord.z) * CHUNK_SIZE
    };
}

// Call once after UpdateStarsGravity()
void ChunkManager::UpdateBuckets(const std::vector<Star*>& stars, const std::vector<NeutronStar*>& nstars, const std::vector<Nebula*>& nebulas, const std::vector<std::variant<GasPlanet*, RockyPlanet*>>& roguePlanets) {
    // Clear vectors but keep allocated capacity to avoid frame stutter
    for (auto& [coord, chunk] : chunks) {
        chunk.bodies.clear();
    }

    for (Star* s : stars) {
        if (s && !s->dead) chunks[WorldToChunk(s->pos)].bodies.push_back(s);
    }
    for (NeutronStar* ns : nstars) {
        if (ns && !ns->dead) chunks[WorldToChunk(ns->pos)].bodies.push_back(ns);
    }
    for (Nebula* nb : nebulas) {
        if (nb && !nb->dead) chunks[WorldToChunk(nb->pos)].bodies.push_back(nb);
    }
    for (std::variant<GasPlanet*, RockyPlanet*> planet : roguePlanets) {
        std::visit([&](auto* planetPtr){
            if (planetPtr && !planetPtr->dead) {
                chunks[WorldToChunk(planetPtr->pos)].bodies.push_back(planetPtr);
            }
        }, planet);
    }

    for (auto it = chunks.begin(); it != chunks.end(); ) {
        if (it->second.bodies.empty()) it = chunks.erase(it);
        else ++it;
    }
}
