#pragma once

#include "Random.hpp"
#include "World.hpp"
#include <cstdint>
#include <vector>

enum Ore {
    COAL,
    IRON,
    COPPER,
    GOLD,
    REDSTONE,
    LAPIS,
    DIAMOND,
    EMERALD,
    ORE_TYPES,
    BLOB = ORE_TYPES // dirt, gravel, andesite, diorite, granite, tuff
};

enum Distribution {
    UNIFORM,
    TRIANGLE
};

struct Feature
{
    int order;               // BDS places the features in this order
    const char *name;
    int ore;                 // Ore, BLOB for dirt, gravel, andesite ...
    int count;
    Distribution distribution;
    int minY;
    int maxY;
    int size;
    int chance;              // placed in 1 of `chance` chunks (0: always)
    float discard;           // chance to drop a block that touches air
    bool replacesDeepslate;
    bool mountainsOnly;
    uint32_t salt;

    // chunk-local x z, world y
    std::vector<Pos> origins(uint32_t population) const;

    // Should a block that touches air be dropped? Draws once when 0 < discard < 1.
    bool dropsExposed(Random &random) const
    {
        if (discard >= 1.0f)
        {
            return true;
        }
        return discard > 0.0f && random.nextFloat() < discard;
    }
};

// in placement order
const std::vector<Feature> &oreFeatures();
