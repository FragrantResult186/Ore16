#pragma once

#include <cstdint>

class Xoroshiro128pp
{
public:
    Xoroshiro128pp(uint64_t lo, uint64_t hi) : lo_(lo), hi_(hi) {}

    // RandomSupport.upgradeSeedTo128bit
    static Xoroshiro128pp fromSeed(uint64_t seed)
    {
        uint64_t lo = seed ^ 0x6a09e667f3bcc909ull;
        return Xoroshiro128pp(mixStafford13(lo), mixStafford13(lo + 0x9e3779b97f4a7c15ull));
    }

    uint64_t nextLong()
    {
        uint64_t lo = lo_;
        uint64_t hi = hi_ ^ lo;
        uint64_t out = rotl(lo_ + hi_, 17) + lo;
        lo_ = rotl(lo, 49) ^ hi ^ (hi << 21);
        hi_ = rotl(hi, 28);
        return out;
    }

    float nextFloat()
    {
        return (nextLong() >> 40) * 0x1.0p-24f;
    }

private:
    uint64_t lo_;
    uint64_t hi_;

    static uint64_t rotl(uint64_t x, int r)
    {
        return (x << r) | (x >> (64 - r));
    }

    static uint64_t mixStafford13(uint64_t z)
    {
        z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ull;
        z = (z ^ (z >> 27)) * 0x94d049bb133111ebull;
        z = (z ^ (z >> 31));
        return z;
    }
};
