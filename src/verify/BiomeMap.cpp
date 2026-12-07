#include "BiomeMap.hpp"

extern "C" {
#include "generator.h"
}

struct BiomeMap::Impl
{
    Generator generator;
};

BiomeMap::BiomeMap() : impl_(std::make_unique<Impl>())
{
    setupGenerator(&impl_->generator, MC_26_60, 0);
}

BiomeMap::~BiomeMap() = default;

void BiomeMap::setSeed(uint64_t seed)
{
    applySeed(&impl_->generator, DIM_OVERWORLD, seed);
}

int BiomeMap::at(int qx, int qy, int qz)
{
    return getBiomeAt(&impl_->generator, 4, qx, qy, qz);
}
