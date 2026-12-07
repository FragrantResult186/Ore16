#include "Feature.hpp"
#include "ChunkSeeds.hpp"
#include <algorithm>
#include <string>

namespace
{
uint32_t nameSalt(const std::string &name)
{
    uint32_t h = 2216829733u;
    for (char c : name)
    {
        h = h * 435 ^ (uint8_t)c;
    }
    return h;
}

std::vector<Feature> makeFeatures()
{
    std::vector<Feature> features =
    {   // order, identifier, ore, count, distribution, minY, maxY, size, chance, discard, replacesDeepslate, mountainsOnly
        { 0, "mountains_underground_coal_ore_feature",           COAL,     20, UNIFORM,   128, 256, 17, 0, 0.5f, true,  true},
        { 7, "overworld_underground_coal_ore_lower_feature",     COAL,     20, TRIANGLE,    0, 192, 17, 0, 0.5f, true,  false},
        { 9, "overworld_underground_coal_ore_upper_feature",     COAL,     30, UNIFORM,   136, 320, 17, 0, 0.0f, true,  false},
        { 1, "overworld_underground_iron_ore_middle_feature",    IRON,     10, TRIANGLE,  -24,  56, 10, 0, 0.0f, true,  false},
        {18, "overworld_underground_iron_ore_small_feature",     IRON,     10, UNIFORM,   -64,  72,  4, 0, 0.0f, true,  false},
        {19, "overworld_underground_iron_ore_upper_feature",     IRON,     90, TRIANGLE,   80, 384, 10, 0, 0.0f, true,  false},
        { 8, "overworld_underground_copper_ore_feature",         COPPER,   16, TRIANGLE,  -16, 112, 10, 0, 0.0f, true,  false},
        { 2, "overworld_underground_gold_ore_feature",           GOLD,      4, TRIANGLE,  -64,  32,  9, 0, 0.5f, true,  false},
        {15, "overworld_underground_gold_ore_lower_feature",     GOLD,      1, UNIFORM,   -64, -48,  9, 2, 0.5f, true,  false},
        {13, "overworld_underground_redstone_ore_lower_feature", REDSTONE,  8, TRIANGLE,  -96, -32,  8, 0, 0.0f, true,  false},
        {22, "overworld_underground_redstone_ore_feature",       REDSTONE,  4, UNIFORM,   -64,  15,  8, 0, 0.0f, true,  false},
        {20, "overworld_underground_lapis_ore_buried_feature",   LAPIS,     4, UNIFORM,   -64,  64,  7, 0, 1.0f, true,  false},
        {21, "overworld_underground_lapis_ore_feature",          LAPIS,     2, TRIANGLE,  -32,  32,  7, 0, 0.0f, true,  false},
        {25, "overworld_underground_emerald_ore_feature",        EMERALD, 100, TRIANGLE,  -16, 480,  3, 0, 0.0f, true,  false},
        { 5, "overworld_underground_diamond_ore_buried_feature", DIAMOND,   4, TRIANGLE, -144,  16,  8, 0, 1.0f, true,  false},
        {10, "overworld_underground_diamond_ore_feature",        DIAMOND,   7, TRIANGLE, -144,  16,  4, 0, 0.5f, true,  false},
        {23, "overworld_underground_diamond_ore_feature_square", DIAMOND,   2, UNIFORM,   -64,  -4,  4, 0, 0.5f, true,  false},
        {24, "overworld_underground_diamond_ore_large_feature",  DIAMOND,   1, TRIANGLE, -144,  16, 12, 9, 0.7f, true,  false},
        {14, "overworld_underground_dirt_feature",               BLOB,      7, UNIFORM,     0, 160, 33, 0, 0.0f, false, false},
        { 6, "overworld_underground_gravel_ore_feature",         BLOB,     14, UNIFORM,   -64, 320, 33, 0, 0.0f, true,  false},
        { 3, "overworld_underground_andesite_lower_feature",     BLOB,      2, UNIFORM,     0,  60, 64, 0, 0.0f, false, false},
        { 4, "overworld_underground_andesite_upper_feature",     BLOB,      1, UNIFORM,    64, 128, 64, 6, 0.0f, false, false},
        {11, "overworld_underground_diorite_lower_feature",      BLOB,      2, UNIFORM,     0,  60, 64, 0, 0.0f, false, false},
        {12, "overworld_underground_diorite_upper_feature",      BLOB,      1, UNIFORM,    64, 128, 64, 6, 0.0f, false, false},
        {16, "overworld_underground_granite_lower_feature",      BLOB,      2, UNIFORM,     0,  60, 64, 0, 0.0f, false, false},
        {17, "overworld_underground_granite_upper_feature",      BLOB,      1, UNIFORM,    64, 128, 64, 6, 0.0f, false, false},
        {26, "overworld_underground_tuff_feature",               BLOB,      2, UNIFORM,   -64,   0, 64, 0, 0.0f, true,  false},
    };
    // sort by BDS order
    std::sort(features.begin(), features.end(), [](const Feature &a, const Feature &b) {
        return a.order < b.order;
    });
    // assign a salt
    for (Feature &f : features)
    {
        f.salt = nameSalt(std::string("minecraft:") + f.name);
    }
    return features;
}

} // namespace

const std::vector<Feature> &oreFeatures()
{
    static const std::vector<Feature> features = makeFeatures();
    return features;
}

std::vector<Pos> Feature::origins(uint32_t population) const
{
    Random random(decorationSeed(population, salt));
    std::vector<Pos> out;
    if (chance && random.nextInt(chance) != 0)
    {
        return out;
    }
    for (int i = 0; i < count; i++)
    {
        Pos p;
        p.z = random.nextInt(16);
        if (distribution == UNIFORM)
        {
            p.y = random.nextInt(minY, maxY);
        }
        else // TRIANGLE
        {
            int range = maxY - minY;
            int half = range / 2;
            p.y  = random.nextIntInclusive(0, half) + minY;
            p.y += random.nextIntInclusive(0, range - half);
        }
        p.x = random.nextInt(16);
        out.push_back(p);
    }
    return out;
}
