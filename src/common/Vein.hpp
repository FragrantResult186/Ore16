#pragma once

#include "Random.hpp"
#include "World.hpp"
#include <vector>

// The game shapes veins in world float coordinates: far from 0, 0 the same chunk-local origin gives other blocks.
void oreVein(Random &random, Pos origin, int size, std::vector<Pos> &blocks);
