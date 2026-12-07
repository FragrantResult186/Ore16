#include "ChunkSeeds.hpp"
#include "ChunkSolver.hpp"
#include "CornerWindow.hpp"
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <mutex>
#include <thread>
#include <vector>

namespace
{
struct Search
{
    uint32_t core;
    uint64_t first;
    uint64_t count;
    int64_t chunkLimit;
    std::atomic<uint64_t> next{0};
    std::mutex outputLock;
};

void checkLower(Search &search, CornerWindow &window, uint32_t lower)
{
    ChunkSeeds seeds(lower);
    int64_t cx;
    int64_t cz;
    if (!solveChunk(seeds.a(), seeds.b(), search.core ^ lower, cx, cz) ||
        std::llabs(cx) > search.chunkLimit ||
        std::llabs(cz) > search.chunkLimit)
    {
        return;
    }

    window.reset(cx, cz);
    for (int k = 0; k < 4; k++)
    {
        int64_t chunkX = cx + (k & 1);
        int64_t chunkZ = cz + (k >> 1);
        window.addChunk(seeds.population(chunkX, chunkZ), chunkX, chunkZ);
    }

    Pos at;
    double chance = window.bestCluster(at);
    if (chance <= 0)
    {
        return;
    }

    std::lock_guard<std::mutex> lock(search.outputLock);
    printf("%u %lld %lld %d %d %d %.4f\n", lower, (long long)cx, (long long)cz, at.x, at.y, at.z, chance);
    fflush(stdout);
}

void work(Search &search)
{
    CornerWindow window;
    for (uint64_t i; (i = search.next++) < search.count;)
    {
        checkLower(search, window, search.first + i);
    }
}

} // namespace

int main(int argc, char **argv)
{
    if (argc < 4)
    {
        fprintf(stderr, "usage: place <core population seed> <first lower> <count> [max |chunk|=65536] [threads=12]\n");
        return 1;
    }

    Search search;
    search.core       = strtoul(argv[1], 0, 10);
    search.first      = strtoull(argv[2], 0, 10);
    search.count      = strtoull(argv[3], 0, 10);
    search.chunkLimit = argc > 4 ? atoll(argv[4]) : 65536;
    int threads       = argc > 5 ? atoi(argv[5]) : 12;

    std::vector<std::thread> pool;
    for (int t = 0; t < threads; t++)
    {
        pool.emplace_back(work, std::ref(search));
    }
    for (auto &t : pool)
    {
        t.join();
    }
    return 0;
}
