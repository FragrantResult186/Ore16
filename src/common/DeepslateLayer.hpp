#pragma once

#include "Xoroshiro128pp.hpp"
#include <cstdint>

// "minecraft:depth_based_layer" gives nextFloat() < (8 - y) / 8.
class DeepslateLayer
{
public:
    explicit DeepslateLayer(uint64_t worldSeed)
    {
        Xoroshiro128pp world = Xoroshiro128pp::fromSeed(worldSeed);
        uint64_t worldLo = world.nextLong();
        uint64_t worldHi = world.nextLong();
        Xoroshiro128pp named(worldLo ^ 0xf7ab2eecfc5e218cull, worldHi ^ 0xb2d3e1ba8e823528ull); // md5 of the name
        lo_ = named.nextLong();
        hi_ = named.nextLong();
    }

    bool isDeepslate(int x, int y, int z) const
    {
        if (y < 0)
        {
            return true;
        }
        if (y >= 8)
        {
            return false;
        }
        Xoroshiro128pp random(positionHash(x, y, z) ^ lo_, hi_);
        return random.nextFloat() < (8 - y) / 8.0f;
    }

private:
    uint64_t lo_;
    uint64_t hi_;

    static int64_t positionHash(int x, int y, int z)
    {
        int64_t h = (int64_t)(int32_t)((uint32_t)x * 3129871u) ^ (int64_t)z * 116129781 ^ y;
        return (int64_t)((uint64_t)h * (uint64_t)h * 42317861u + (uint64_t)h * 11u) >> 16;
    }
};
