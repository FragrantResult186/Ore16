#pragma once

#include "World.hpp"
#include <cstdint>
#include <vector>

enum : uint8_t {
    AIR,
    STONE,
    DEEPSLATE,
    FLUID,
    FILLER,   // dirt, gravel, andesite ...
    ORE       // ORE + type
};

constexpr int CHUNKS = 3;
constexpr int SIZE   = 16 * CHUNKS;

constexpr int NEIGHBOURS[6][3] = {
    { 1, 0, 0},
    {-1, 0, 0},
    { 0, 1, 0},
    { 0,-1, 0},
    { 0, 0, 1},
    { 0, 0,-1}
};

// the blocks of CHUNKS x CHUNKS chunks
struct BlockGrid
{
    int x0;   // world block of the first column
    int z0;
    std::vector<uint8_t> cells = std::vector<uint8_t>(SIZE * SIZE * HEIGHT, AIR);

    uint8_t *at(int x, int y, int z)
    {
        x -= x0;
        z -= z0;
        if (x < 0 || x >= SIZE || z < 0 || z >= SIZE || y < MIN_Y || y >= MIN_Y + HEIGHT)
        {
            return nullptr;
        }
        return &cells[(x * SIZE + z) * HEIGHT + y - MIN_Y];
    }

    bool touchesAir(int x, int y, int z)
    {
        for (const auto &d : NEIGHBOURS)
        {
            uint8_t *n = at(x + d[0], y + d[1], z + d[2]);
            if (n && *n == AIR)
            {
                return true;
            }
        }
        return false;
    }

    int topSolid(int x, int z)
    {
        int y = MIN_Y + HEIGHT - 1;
        while (y >= MIN_Y && *at(x, y, z) == AIR)
        {
            y--;
        }
        return y;
    }
};
