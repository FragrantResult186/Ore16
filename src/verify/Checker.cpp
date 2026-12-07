#include "Checker.hpp"
#include "Terrain.hpp"
#include "Vein.hpp"
#include <algorithm>

namespace
{
constexpr int SURFACE_DEPTH = 3;   // dirt, grass, snow over the stone

bool mountainBiome(int id)
{
    return id == meadow       ||
           id == cherry_grove ||
           id == grove        ||
           id == snowy_slopes ||
           id == jagged_peaks ||
           id == frozen_peaks ||
           id == stony_peaks;
}

bool emeraldBiome(int id)
{
    return mountainBiome(id)      ||
           id == windswept_hills  ||
           id == windswept_forest ||
           id == windswept_gravelly_hills;
}

// ores replace only stone (and deepslate if the feature allows); the discard draw comes per replaceable block
void placeBlock(BlockGrid &grid, const Feature &feature, Random &random, const Pos &b)
{
    uint8_t *c = grid.at(b.x, b.y, b.z);
    if (!c || !(*c == STONE || (*c == DEEPSLATE && feature.replacesDeepslate)))
    {
        return;
    }
    if (feature.dropsExposed(random) && grid.touchesAir(b.x, b.y, b.z))
    {
        return;
    }
    *c = feature.ore == BLOB ? FILLER : ORE + feature.ore;
}

} // namespace

Checker::Checker(uint32_t lower, int cx, int cz, Pos at) : seeds_(lower), cx_(cx), cz_(cz), at_(at) {}

int Checker::check(uint64_t seed, std::vector<Cell> &cells)
{
    biomes_.setSeed(seed);
    if (!inCoreBiome())
    {
        return 0;
    }
    BlockGrid grid{cx_ * 16, cz_ * 16};
    buildTerrain(seed, cx_, cz_, grid);
    int corner = biomes_.at((cx_ * 16 + 16) >> 2, 0, (cz_ * 16 + 16) >> 2);
    int depth = SURFACE_DEPTH;
    if (corner == windswept_hills || corner == windswept_gravelly_hills)
    {
        depth = 0;
    }
    addSurface(grid, depth);
    skipAboveLimit_ = corner == meadow || corner == cherry_grove;
    for (int k = 0; k < 4; k++)
    {
        decorate(grid, cx_ + (k & 1), cz_ + (k >> 1));
    }
    return largestCluster(grid, DeepslateLayer(seed), cells);
}

// the core chunk's veins keep together with the decoration of these biomes
bool Checker::inCoreBiome()
{
    int biome = biomes_.at(at_.x >> 2, at_.y >> 2, at_.z >> 2);
    return biome == meadow || biome == cherry_grove;
}

std::vector<int> Checker::chunkBiomes(int chunkX, int chunkZ)
{
    std::vector<int> found;
    for (int qx = 0; qx < 4; qx++)
    for (int qz = 0; qz < 4; qz++)
    for (int qy = MIN_Y / 4; qy < (MIN_Y + HEIGHT) / 4; qy++)
    {
        int id = biomes_.at(chunkX * 4 + qx, qy, chunkZ * 4 + qz);
        if (std::find(found.begin(), found.end(), id) == found.end())
        {
            found.push_back(id);
        }
    }
    return found;
}

// BiomeDecorationSystem::decorateBiome: a chunk with one biome is decorated once (pass -1); a chunk with
// several once per biome, starting with the biome at its corner, each pass placing only the veins whose
// origin lies in that biome.
std::vector<int> Checker::passes(int chunkX, int chunkZ, const std::vector<int> &found)
{
    if (found.size() == 1)
    {
        return {-1};
    }
    int first = biomes_.at(chunkX * 4, 1, chunkZ * 4);
    std::vector<int> order = {first};
    for (int id : found)
    {
        if (id != first)
        {
            order.push_back(id);
        }
    }
    return order;
}

void Checker::decorate(BlockGrid &grid, int chunkX, int chunkZ)
{
    uint32_t population = seeds_.population(chunkX, chunkZ);
    std::vector<int> found = chunkBiomes(chunkX, chunkZ);
    for (int pass : passes(chunkX, chunkZ, found))
    {
        int biome = pass < 0 ? found[0] : pass;
        for (const Feature &feature : oreFeatures())
        {
            if (feature.mountainsOnly && !mountainBiome(biome))
            {
                continue;
            }
            if (feature.ore == EMERALD && !emeraldBiome(biome))
            {
                continue;
            }
            placeFeature(grid, feature, population, chunkX, chunkZ, pass);
        }
    }
}

bool Checker::placesOrigin(const Pos &origin, int pass)
{
    if (skipAboveLimit_ && origin.y >= MIN_Y + HEIGHT)
    {
        return false;
    }
    if (pass < 0)
    {
        return true;
    }
    if (origin.y < MIN_Y || origin.y >= MIN_Y + HEIGHT)
    {
        return false;
    }
    return biomes_.at(origin.x >> 2, origin.y >> 2, origin.z >> 2) == pass;
}

void Checker::placeFeature(BlockGrid &grid, const Feature &feature, uint32_t population, int chunkX, int chunkZ, int pass)
{
    Random random(decorationSeed(population, feature.salt));
    for (const Pos &p : feature.origins(population))
    {
        Pos origin = {chunkX * 16 + p.x, p.y, chunkZ * 16 + p.z};
        if (!placesOrigin(origin, pass))
        {
            continue;
        }
        oreVein(random, origin, feature.size, blocks_);
        for (const Pos &b : blocks_)
        {
            placeBlock(grid, feature, random, b);
        }
    }
}
