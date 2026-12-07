#pragma once

#include "Feature.hpp"
#include <cstdint>
#include <vector>

// The veins of the 2x2 chunks around a corner, without terrain, and the chance that one cluster of them
// holds all 16 variants.
class CornerWindow
{
public:
    CornerWindow();

    void reset(int64_t cx, int64_t cz);
    void addChunk(uint32_t population, int64_t chunkX, int64_t chunkZ);

    // the best chance; a block of that cluster in world coordinates in `at`
    double bestCluster(Pos &at);

private:
    std::vector<uint8_t> cells_;   // 0 empty, 1 + Ore or BLOB
    std::vector<Pos> filled_;
    std::vector<Pos> queue_;
    std::vector<Pos> blocks_;
    int64_t x0_ = 0;               // world block of cell 0
    int64_t z0_ = 0;

    uint8_t &cell(const Pos &p);
    void blockDraws(Random &random) const;
    void addFeature(const Feature &f, uint32_t population, int64_t chunkX, int64_t chunkZ);
    void addBlocks(const Feature &f);
    bool isOre(uint8_t c) const;
    void visit(const Pos &p);
    double clusterChance(const Pos &start);
};
