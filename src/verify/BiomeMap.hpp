#pragma once

extern "C" {
#include "biomes.h"
}

#include <cstdint>
#include <memory>

// cubiomes' generator, kept in its own file: its lerp clashes with C++20's std::lerp
class BiomeMap
{
public:
    BiomeMap();
    ~BiomeMap();

    void setSeed(uint64_t seed);

    // biome at quart (4x4x4) coordinates
    int at(int qx, int qy, int qz);

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
