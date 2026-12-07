#pragma once

#include <cstdint>

class Random
{
public:
    explicit Random(uint32_t seed)
    {
        state_[0] = seed;
        for (int i = 1; i < N; i++)
        {
            state_[i] = 1812433253u * (state_[i - 1] ^ (state_[i - 1] >> 30)) + i;
        }
    }

    uint32_t nextUnsigned()
    {
        if (index_ == N)
        {
            twist();
        }
        uint32_t y = state_[index_++];
        y ^= (y >> 11);
        y ^= (y <<  7) & 0x9d2c5680u;
        y ^= (y << 15) & 0xefc60000u;
        y ^= (y >> 18);
        return y;
    }

    int nextInt()
    {
        return nextUnsigned() >> 1;
    }

    int nextInt(int bound)
    {
        if (bound <= 0)
        {
            return 0;
        }
        return nextUnsigned() % bound;
    }

    int nextInt(int min, int max)
    {
        return min + nextInt(max - min);
    }

    int nextIntInclusive(int min, int max)
    {
        return min + nextInt(max - min + 1);
    }

    float nextFloat()
    {
        return nextUnsigned() * (1.0 / 4294967296.0);
    }

    void skip(int n)
    {
        for (int i = 0; i < n; i++)
        {
            nextUnsigned();
        }
    }

private:
    static constexpr int N = 624;

    uint32_t state_[N];
    int index_ = N;

    void twist()
    {
        for (int k = 0; k < N; k++)
        {
            uint32_t y = (state_[k] & 0x80000000u) | (state_[(k + 1) % N] & 0x7fffffffu);
            state_[k]  = state_[(k + 397) % N] ^ (y >> 1) ^ (y & 1 ? 0x9908b0dfu : 0);
        }
        index_ = 0;
    }
};
