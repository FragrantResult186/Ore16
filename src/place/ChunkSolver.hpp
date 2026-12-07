#pragma once

#include <cstdint>

// A small chunk (cx, cz) with cx a + cz b == u (mod 2^32)
bool solveChunk(uint32_t a, uint32_t b, uint32_t u, int64_t &cx, int64_t &cz);
