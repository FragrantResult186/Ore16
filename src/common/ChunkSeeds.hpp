#pragma once

#include "Random.hpp"
#include <cstdint>

// The population seed of chunk (cx, cz) is (cx * a + cz * b) ^ lower, lower = low 32 bits of the world seed.
class ChunkSeeds
{
public:
    explicit ChunkSeeds(uint32_t lower) : lower_(lower)
    {
        Random random(lower);
        a_ = random.nextInt() | 1;
        b_ = random.nextInt() | 1;
    }

    uint32_t lower() const
    {
        return lower_;
    }

    uint32_t a() const
    {
        return a_;
    }

    uint32_t b() const
    {
        return b_;
    }

    uint32_t population(int64_t cx, int64_t cz) const
    {
        return (cx * a_ + cz * b_) ^ lower_;
    }

private:
    uint32_t lower_;
    uint32_t a_;
    uint32_t b_;
};

inline uint32_t decorationSeed(uint32_t population, uint32_t salt)
{
    return ((population >> 2) + (population << 6) + salt + 0x9e3779b9u) ^ population;
}
