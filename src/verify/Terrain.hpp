#pragma once

#include "BlockGrid.hpp"
#include <cstdint>

// stone, deepslate, fluid and air with the caves carved, from chunk (cx, cz) on
void buildTerrain(uint64_t seed, int cx, int cz, BlockGrid &grid);

// dirt, grass, snow ... over the stone
void addSurface(BlockGrid &grid, int depth);
