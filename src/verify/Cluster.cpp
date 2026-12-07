#include "Cluster.hpp"

namespace
{
constexpr int ALL_VARIANTS = 0xffff;
constexpr int LOW_Y        = -16;
constexpr int HIGH_Y       = 30;

// face-connected ore blocks from `start`
// returns the variants found, bit 2 * type + deepslate
int flood(BlockGrid &grid, const DeepslateLayer &layer, const Cell &start, std::vector<uint8_t> &seen,
          std::vector<Cell> &out)
{
    out.assign(1, start);
    int variants = 0;
    for (size_t head = 0; head < out.size(); head++)
    {
        auto [x, y, z, type] = out[head];
        variants |= 1 << (2 * type + layer.isDeepslate(x, y, z));
        for (const auto &d : NEIGHBOURS)
        {
            uint8_t *n = grid.at(x + d[0], y + d[1], z + d[2]);
            if (!n || *n < ORE || seen[n - grid.cells.data()])
            {
                continue;
            }
            seen[n - grid.cells.data()] = 1;
            out.push_back({x + d[0], y + d[1], z + d[2], *n - ORE});
        }
    }
    return variants;
}

} // namespace

int largestCluster(BlockGrid &grid, const DeepslateLayer &layer, std::vector<Cell> &best)
{
    std::vector<uint8_t> seen(grid.cells.size(), 0);
    std::vector<Cell> cluster;
    best.clear();
    for (int x = grid.x0; x < grid.x0 + SIZE; x++)
    for (int z = grid.z0; z < grid.z0 + SIZE; z++)
    for (int y = LOW_Y; y <= HIGH_Y; y++)
    {
        uint8_t *c = grid.at(x, y, z);
        if (*c < ORE || seen[c - grid.cells.data()])
        {
            continue;
        }
        seen[c - grid.cells.data()] = 1;
        int variants = flood(grid, layer, {x, y, z, *c - ORE}, seen, cluster);
        if (variants == ALL_VARIANTS && cluster.size() > best.size())
        {
            best = cluster;
        }
    }
    return best.size();
}
