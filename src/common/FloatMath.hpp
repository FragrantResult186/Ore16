#pragma once

#include <cmath>
#include <numbers>

constexpr float PI = std::numbers::pi_v<float>;

inline int floorInt(float v)
{
    return (int)std::floor(v);
}
