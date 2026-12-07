#pragma once

#include "ChunkSeeds.hpp"
#include <unordered_map>
#include <vector>

// The normal and the extra cave carver: every chunk within 8 chunks may start tunnels from its population seed.
class Caves
{
public:
    explicit Caves(uint64_t worldSeed) : seeds_((uint32_t)worldSeed) {}

    bool carved(int x, int y, int z);

    struct Ellipsoid
    {
        float x;
        float y; // counted from the bottom of the world
        float z;
        float horizontal;
        float vertical;
        float floor;
        int heightLimit;
    };

private:
    ChunkSeeds seeds_;
    std::unordered_map<uint64_t, std::vector<uint8_t>> chunks_;

    const std::vector<uint8_t> &chunk(int cx, int cz);
    std::vector<Ellipsoid> ellipsoids(int cx, int cz) const;
};
