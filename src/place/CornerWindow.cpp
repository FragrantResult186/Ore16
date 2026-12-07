#include "CornerWindow.hpp"
#include "ChunkSeeds.hpp"
#include "Vein.hpp"
#include <algorithm>

namespace
{
constexpr int LOW_Y       = -8;   // all 8 ores can only meet between these heights
constexpr int HIGH_Y      = 22;
constexpr int SURFACE     = 96;   // terrain is ignored: every block below counts as stone
constexpr int GRID        = 64;
constexpr int GRID_Y      = HIGH_Y - LOW_Y + 1;
constexpr uint8_t VISITED = 0x80;

bool inside(const Pos &p)
{
    return p.x >= 0 && p.x < GRID   &&
           p.y >= 0 && p.y < GRID_Y &&
           p.z >= 0 && p.z < GRID;
}

bool reachesWindow(const Feature &f, int y)
{
    int margin = f.size / 16 + 4;
    return y >= LOW_Y - margin && y <= HIGH_Y + margin;
}

int lastReaching(const Feature &f, const std::vector<Pos> &origins)
{
    int last = -1;
    for (int i = 0; i < (int)origins.size(); i++)
    {
        if (reachesWindow(f, origins[i].y))
        {
            last = i;
        }
    }
    return last;
}

} // namespace

CornerWindow::CornerWindow() : cells_(GRID * GRID_Y * GRID, 0) {}

void CornerWindow::reset(int64_t cx, int64_t cz)
{
    for (const Pos &p : filled_)
    {
        cell(p) = 0;
    }
    filled_.clear();
    x0_ = cx * 16 - 8;
    z0_ = cz * 16 - 8;
}

void CornerWindow::addChunk(uint32_t population, int64_t chunkX, int64_t chunkZ)
{
    for (const Feature &feature : oreFeatures())
    {
        addFeature(feature, population, chunkX, chunkZ);
    }
}

double CornerWindow::bestCluster(Pos &at)
{
    double best = 0;
    for (const Pos &start : filled_)
    {
        if (!isOre(cell(start)))
        {
            continue;
        }
        double chance = clusterChance(start);
        if (chance > best)
        {
            best = chance;
            at = {(int)(x0_ + start.x), start.y + LOW_Y, (int)(z0_ + start.z)};
        }
    }
    return best;
}

uint8_t &CornerWindow::cell(const Pos &p)
{
    return cells_[(p.x * GRID_Y + p.y) * GRID + p.z];
}

// one draw per block that would replace stone
void CornerWindow::blockDraws(Random &random) const
{
    for (const Pos &b : blocks_)
    {
        if (b.y >= MIN_Y && b.y < SURFACE)
        {
            random.nextUnsigned();
        }
    }
}

void CornerWindow::addFeature(const Feature &f, uint32_t population, int64_t chunkX, int64_t chunkZ)
{
    std::vector<Pos> origins = f.origins(population);
    int last = lastReaching(f, origins);
    if (last < 0)
    {
        return;
    }

    bool drawsPerBlock = f.discard > 0.0f && f.discard < 1.0f;
    Random random(decorationSeed(population, f.salt));

    for (int i = 0; i <= last; i++)
    {
        const Pos &p = origins[i];
        if (p.y >= MIN_Y + HEIGHT)
        {
            continue; // above the build limit: skipped without draws
        }
        bool reaches = reachesWindow(f, p.y);
        if (!reaches && !drawsPerBlock)
        {
            random.skip(3 + f.size);
            continue;
        }
        oreVein(random, {(int)(chunkX * 16 + p.x), p.y, (int)(chunkZ * 16 + p.z)}, f.size, blocks_);
        if (drawsPerBlock)
        {
            blockDraws(random);
        }
        if (reaches)
        {
            addBlocks(f);
        }
    }
}

// Earlier blocks win, as stone is replaced only once. Blobs other than tuff never replace deepslate, so at
// y 0..7 they may or may not be there: they are left out rather than allowed to cut the cluster.
void CornerWindow::addBlocks(const Feature &f)
{
    for (const Pos &b : blocks_)
    {
        Pos p = {(int)(b.x - x0_), b.y - LOW_Y, (int)(b.z - z0_)};
        if (!inside(p) || cell(p) || (!f.replacesDeepslate && b.y < 8))
        {
            continue;
        }
        cell(p) = 1 + f.ore;
        filled_.push_back(p);
    }
}

bool CornerWindow::isOre(uint8_t c) const
{
    return c && !(c & VISITED) && c != 1 + BLOB;
}

void CornerWindow::visit(const Pos &p)
{
    if (!inside(p) || !isOre(cell(p)))
    {
        return;
    }
    cell(p) |= VISITED;
    queue_.push_back(p);
}

// deepslate at y 0..7 taken as chance (8 - y) / 8
double CornerWindow::clusterChance(const Pos &start)
{
    double noDeepslate[ORE_TYPES];
    double noStone[ORE_TYPES];
    std::fill(noDeepslate, noDeepslate + ORE_TYPES, 1.0);
    std::fill(noStone, noStone + ORE_TYPES, 1.0);
    int types = 0;
    queue_.clear();
    visit(start);

    for (size_t head = 0; head < queue_.size(); head++)
    {
        Pos p = queue_[head];
        int type = (cell(p) & ~VISITED) - 1;
        int y = p.y + LOW_Y;
        double deepslate = y < 0 ? 1.0 : y >= 8 ? 0.0 : (8 - y) / 8.0;
        types |= 1 << type;
        noDeepslate[type] *= 1.0 - deepslate;
        noStone[type] *= deepslate;
        visit({p.x + 1, p.y, p.z});
        visit({p.x - 1, p.y, p.z});
        visit({p.x, p.y + 1, p.z});
        visit({p.x, p.y - 1, p.z});
        visit({p.x, p.y, p.z + 1});
        visit({p.x, p.y, p.z - 1});
    }

    if (types != (1 << ORE_TYPES) - 1)
    {
        return 0;
    }
    double chance = 1.0;
    for (int t = 0; t < ORE_TYPES; t++)
    {
        chance *= 1.0 - noDeepslate[t] - noStone[t];
    }
    return chance;
}
