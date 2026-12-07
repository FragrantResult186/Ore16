#include "Checker.hpp"
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace
{
struct Job
{
    uint32_t lower;
    int cx;
    int cz;
    Pos at;
    uint64_t first;
    uint64_t count;
    std::atomic<uint64_t> next{0};
    std::mutex outputLock;
};

void report(Job &job, uint64_t seed, const std::vector<Cell> &cells)
{
    std::lock_guard<std::mutex> lock(job.outputLock);
    printf("%llu %d\n", (unsigned long long)seed, (int)cells.size());
    fflush(stdout);
    FILE *out = fopen((std::to_string(seed) + ".txt").c_str(), "w");
    for (const Cell &c : cells)
    {
        fprintf(out, "%d %d %d %d\n", c[0], c[1], c[2], c[3]);
    }
    fclose(out);
}

void work(Job &job)
{
    Checker checker(job.lower, job.cx, job.cz, job.at);
    std::vector<Cell> cells;
    for (uint64_t i; (i = job.next++) < job.count;)
    {
        uint64_t seed = (job.first + i) << 32 | job.lower;
        if (checker.check(seed, cells))
        {
            report(job, seed, cells);
        }
    }
}

} // namespace

int main(int argc, char **argv)
{
    if (argc < 9)
    {
        fprintf(stderr, "usage: verify <lower> <cx> <cz> <x> <y> <z> <first upper> <count> [threads=12]\n");
        return 1;
    }
    Job job;
    job.lower   = strtoul(argv[1], 0, 10);
    job.cx      = atoi(argv[2]);
    job.cz      = atoi(argv[3]);
    job.at      = {atoi(argv[4]), atoi(argv[5]), atoi(argv[6])};
    job.first   = strtoull(argv[7], 0, 10);
    job.count   = strtoull(argv[8], 0, 10);
    int threads = argc > 9 ? atoi(argv[9]) : 12;

    std::vector<std::thread> pool;
    for (int t = 0; t < threads; t++)
    {
        pool.emplace_back(work, std::ref(job));
    }
    for (auto &t : pool)
    {
        t.join();
    }
    return 0;
}
