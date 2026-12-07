#include "Terrain.hpp"
#include "Caves.hpp"
#include "chunk_sampler.hpp"
#include "DeepslateLayer.hpp"

namespace
{
uint8_t block(mc::BlockType type, int x, int y, int z, Caves &caves, const DeepslateLayer &layer)
{
    if (type == mc::BlockType::AIR)
    {
        return AIR;
    }
    if (type != mc::BlockType::STONE)
    {
        return FLUID;
    }
    if (y >= -60 && caves.carved(x, y, z)) // bedrock below -60
    {
        return AIR;
    }
    return layer.isDeepslate(x, y, z) ? DEEPSLATE : STONE;
}

void buildChunk(mc::Chunk &chunk, BlockGrid &grid, int x0, int z0, Caves &caves, const DeepslateLayer &layer)
{
    for (int x = 0; x < 16; x++)
    for (int z = 0; z < 16; z++)
    for (int y = MIN_Y; y < MIN_Y + HEIGHT; y++)
    {
        *grid.at(x0 + x, y, z0 + z) = block(chunk.getBlock(x, y, z).type, x0 + x, y, z0 + z, caves, layer);
    }
}

} // namespace

void buildTerrain(uint64_t seed, int cx, int cz, BlockGrid &grid)
{
    mc::ChunkSampler sampler(seed, 4 * CHUNKS * CHUNKS);
    Caves caves(seed);
    DeepslateLayer layer(seed);
    for (int i = 0; i < CHUNKS; i++)
    for (int j = 0; j < CHUNKS; j++)
    {
        buildChunk(sampler.getChunk(cx + i, cz + j), grid, grid.x0 + i * 16, grid.z0 + j * 16, caves, layer);
    }
}

void addSurface(BlockGrid &grid, int depth)
{
    for (int x = grid.x0; x < grid.x0 + SIZE; x++)
    for (int z = grid.z0; z < grid.z0 + SIZE; z++)
    {
        int top = grid.topSolid(x, z);
        for (int y = top; y > top - depth && y >= MIN_Y; y--)
        {
            uint8_t *c = grid.at(x, y, z);
            if (*c == STONE)
            {
                *c = FILLER;
            }
        }
    }
}
