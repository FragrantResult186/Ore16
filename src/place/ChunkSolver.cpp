#include "ChunkSolver.hpp"
#include <cmath>
#include <utility>

namespace
{
struct Vector
{
    int64_t x;
    int64_t z;

    __int128 dot(const Vector &o) const
    {
        return (__int128)x * o.x + (__int128)z * o.z;
    }
};

// Gauss reduction of the lattice basis v1, v2
void reduceBasis(Vector &v1, Vector &v2)
{
    for (;;)
    {
        if (v1.dot(v1) < v2.dot(v2))
        {
            std::swap(v1, v2);
        }
        __int128 n2  = v2.dot(v2);
        __int128 dot = v1.dot(v2);
        int64_t k    = (dot >= 0 ? dot + n2 / 2 : dot - n2 / 2) / n2;
        if (k == 0)
        {
            return;
        }
        v1.x -= k * v2.x;
        v1.z -= k * v2.z;
    }
}

} // namespace

// A particular solution moved to the nearest lattice point of the reduced basis of the solutions of
// cx a + cz b == 0 (Babai rounding).
bool solveChunk(uint32_t a, uint32_t b, uint32_t u, int64_t &cx, int64_t &cz)
{
    const int64_t M   = 1LL << 32;
    uint64_t aInverse = a;
    for (int i = 0; i < 5; i++)
    {
        aInverse *= 2 - a * aInverse;
    }
    aInverse &= 0xffffffffu;
    Vector v1 = {M, 0};
    Vector v2 = {(int64_t)((M - b * aInverse % M) % M), 1};
    reduceBasis(v1, v2);
    int64_t p = u * aInverse % M;
    double det = (double)v1.x * v2.z - (double)v1.z * v2.x;
    int64_t k1 = std::llround( v2.z * (double)p / det);
    int64_t k2 = std::llround(-v1.z * (double)p / det);
    cx = p - k1 * v1.x - k2 * v2.x;
    cz =   - k1 * v1.z - k2 * v2.z;
    return (uint32_t)(cx * a + cz * b) == u;
}
