#pragma once

#include "BiomeMap.hpp"
#include "BlockGrid.hpp"
#include "ChunkSeeds.hpp"
#include "Cluster.hpp"
#include "Feature.hpp"
#include <vector>

// Rebuilds the 2x2 chunks around the stage-1 corner with terrain, caves and biomes for one world seed.
class Checker
{
public:
    Checker(uint32_t lower, int cx, int cz, Pos at);

    // size of the 16-variant cluster (0: none), its blocks in `cells`
    int check(uint64_t seed, std::vector<Cell> &cells);

private:
    ChunkSeeds seeds_;
    int cx_;
    int cz_;
    Pos at_;                        // a block of the stage-1 cluster
    BiomeMap biomes_;
    bool skipAboveLimit_ = false;   // meadow and cherry grove skip veins whose origin is above the build limit
    std::vector<Pos> blocks_;

    bool inCoreBiome();
    std::vector<int> chunkBiomes(int chunkX, int chunkZ);
    std::vector<int> passes(int chunkX, int chunkZ, const std::vector<int> &found);
    void decorate(BlockGrid &grid, int chunkX, int chunkZ);
    bool placesOrigin(const Pos &origin, int pass);
    void placeFeature(BlockGrid &grid, const Feature &feature, uint32_t population, int chunkX, int chunkZ, int pass);
};
