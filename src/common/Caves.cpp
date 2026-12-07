#include "Caves.hpp"
#include "FloatMath.hpp"
#include "World.hpp"
#include <algorithm>

namespace
{
using Ellipsoid = Caves::Ellipsoid;

struct Carver
{
    int skipChance;
    int heightLimit;
};

struct Shape
{
    float horizontal;
    float vertical;
    float floor;
};

struct Tunnel
{
    float x;
    float y;
    float z;
    float yaw;
    float pitch;
    float yawSpeed;
    float pitchSpeed;
};

float range(Random &random, float lo, float hi)
{
    return lo + (hi - lo) * random.nextFloat();
}

void step(Tunnel &t, Random &random, float pitchFactor)
{
    float cosPitch = std::cos(t.pitch);
    t.x = std::cos(t.yaw) * cosPitch + t.x;
    t.y = std::sin(t.pitch) + t.y;
    t.z = std::sin(t.yaw) * cosPitch + t.z;
    float f[6];
    for (float &v : f)
    {
        v = random.nextFloat();
    }
    float pitch  = t.pitch * pitchFactor + t.pitchSpeed * 0.1f;
    float yaw    = t.yaw + t.yawSpeed * 0.1f;
    t.pitchSpeed = t.pitchSpeed * 0.90f + (f[0] - f[1]) * f[2] * 2.0f;
    t.yawSpeed   = t.yawSpeed   * 0.75f + (f[3] - f[4]) * f[5] * 4.0f;
    t.pitch = pitch;
    t.yaw = yaw;
}

void tunnel(Random &outer, Tunnel t, float thickness, int index, int count, const Shape &shape, int heightLimit,
            std::vector<Ellipsoid> &out)
{
    Random random(outer.nextInt()); // set tunnel seed
    int branch = random.nextInt(count / 2) + count / 4;
    float pitchFactor = random.nextInt(6) == 0 ? 0.92f : 0.7f;
    
    for (int i = index; i < count; ++i)
    {
        float radius = std::sin(i * PI / count) * thickness + 1.5f;
        step(t, random, pitchFactor);

        if (thickness > 1.0f && i == branch)
        {
            for (float side : {-1.5707964f, 1.5707964f})
            {
                Tunnel child     = t;
                child.yaw        = t.yaw + side;
                child.pitch      = t.pitch / 3.0f;
                child.yawSpeed   = 0.0f;
                child.pitchSpeed = 0.0f;
                tunnel(random, child, random.nextFloat() * 0.5f + 0.5f, branch, count, shape, heightLimit, out);
            }
            return;
        }

        if (random.nextInt(4) != 0)
        {
            out.push_back({t.x, t.y, t.z, radius, radius, shape.floor, heightLimit});
        }
    }
}

Ellipsoid room(Random &random, float x, float y, float z, const Shape &shape, int heightLimit)
{
    float thickness = random.nextFloat() * 6.0f + 1.0f;
    Random shapeRandom(random.nextInt()); // set room seed
    float yScale = range(shapeRandom, 0.1f, 0.9f);
    int count = 112 - shapeRandom.nextInt(28);
    float radius = std::sin(count / 2 * PI / count) * thickness + 1.5f;
    return {x, y, z, radius * shape.horizontal, yScale * radius * shape.vertical, shape.floor, heightLimit};
}

void tunnels(Random &random, float x, float y, float z, int count, const Shape &shape, int heightLimit,
             std::vector<Ellipsoid> &out)
{
    for (int i = 0; i < count; ++i)
    {
        Tunnel t;
        t.x = x;
        t.y = y;
        t.z = z;
        t.yaw = random.nextFloat() * PI * 2.0f;
        t.pitch = (random.nextFloat() + -0.5f) * 2.0f * 0.125f;
        t.yawSpeed   = 0.0f;
        t.pitchSpeed = 0.0f;
        float thickness = random.nextFloat() * 2.0f;
        thickness = random.nextFloat() + thickness;
        if (random.nextInt(10) == 0)
        {
            float a = random.nextFloat();
            float b = random.nextFloat();
            thickness *= b * a * 3.0f + 1.0f;
        }
        tunnel(random, t, thickness, 0, 112 - random.nextInt(28), shape, heightLimit, out);
    }
}

void cave(Random &random, int cx, int cz, const Carver &carver, std::vector<Ellipsoid> &out)
{
    float z = random.nextInt(16) + cz * 16;
    float y = random.nextInt(carver.heightLimit) + 8;
    float x = random.nextInt(16) + cx * 16;
    Shape shape;
    shape.horizontal = range(random,  0.7f,  1.4f);
    shape.vertical   = range(random,  0.8f,  1.3f);
    shape.floor      = range(random, -1.0f, -0.4f);
    int count = 1;
    if (random.nextInt(4) == 0)
    {
        out.push_back(room(random, x, y, z, shape, carver.heightLimit));
        count = random.nextInt(4) + 1;
    }
    tunnels(random, x, y, z, count, shape, carver.heightLimit, out);
}

bool reaches(const Ellipsoid &e, int cx, int cz)
{
    float reach = e.horizontal + e.horizontal + 16.0f;
    float px = floorInt(e.x);
    float pz = floorInt(e.z);
    float centerX = cx * 16 + 8;
    float centerZ = cz * 16 + 8;
    return !(centerX - reach > px || px > centerX + reach || centerZ - reach > pz || pz > centerZ + reach);
}

// CaveFeature::carveEllipsoid, clipped to chunk (cx, cz); the mask is indexed by y from the bottom
void carve(std::vector<uint8_t> &mask, int cx, int cz, const Ellipsoid &e)
{
    if (!reaches(e, cx, cz))
    {
        return;
    }
    int top  = std::min(HEIGHT - 2, e.heightLimit);
    int high = floorInt(e.vertical + e.y);
    int low  = floorInt(e.y - e.vertical) - 1;
    int maxY = high >= top ? top : std::max(high, 0) + 1;
    int minY = low > maxY ? maxY : std::max(low, 1);
    int minX = std::max(0, floorInt(e.x - e.horizontal) - cx * 16 - 1);
    int minZ = std::max(0, floorInt(e.z - e.horizontal) - cz * 16 - 1);
    int maxX = std::min(floorInt(e.x + e.horizontal) - cx * 16, 15) + 1;
    int maxZ = std::min(floorInt(e.z + e.horizontal) - cz * 16, 15) + 1;
    for (int x = minX; x < maxX; ++x)
    {
        float dx = (cx * 16 + x + 0.5f - e.x) / e.horizontal;
        dx *= dx;
        for (int z = minZ; z < maxZ; ++z)
        {
            float dz = (cz * 16 + z + 0.5f - e.z) / e.horizontal;
            dz *= dz;
            if (!(dx + dz < 1.0f))
            {
                continue;
            }
            for (int y = maxY; y > minY; --y)
            {
                float dy = (y - 1 + 0.5f - e.y) / e.vertical;
                if (dy > e.floor && dy * dy + dx + dz < 1.0f)
                {
                    mask[(x * 16 + z) * HEIGHT + y] = 1;
                }
            }
        }
    }
}

} // namespace

std::vector<Ellipsoid> Caves::ellipsoids(int cx, int cz) const
{
    static const Carver carvers[] = {{33, 236}, {66, 103}};
    std::vector<Ellipsoid> out;
    for (const Carver &carver : carvers)
    {
        Random random(seeds_.population(cx, cz));
        int count = random.nextInt(random.nextInt(random.nextInt(40) + 1) + 1);
        if (random.nextInt(carver.skipChance) != 0)
        {
            continue;
        }
        for (int i = 0; i < count; ++i)
        {
            cave(random, cx, cz, carver, out);
        }
    }
    return out;
}

const std::vector<uint8_t> &Caves::chunk(int cx, int cz)
{
    uint64_t key = (uint64_t)(uint32_t)cx << 32 | (uint32_t)cz;
    auto it      = chunks_.find(key);
    if (it != chunks_.end())
    {
        return it->second;
    }
    std::vector<uint8_t> mask(16 * 16 * HEIGHT, 0);
    for (int ox = cx - 8; ox <= cx + 8; ++ox)
    for (int oz = cz - 8; oz <= cz + 8; ++oz)
    {
        for (const Ellipsoid &e : ellipsoids(ox, oz))
        {
            carve(mask, cx, cz, e);
        }
    }   
    return chunks_[key] = std::move(mask);
}

bool Caves::carved(int x, int y, int z)
{
    int index = y - MIN_Y;
    if (index < 0 || index >= HEIGHT)
    {
        return false;
    }
    return chunk(x >> 4, z >> 4)[((x & 15) * 16 + (z & 15)) * HEIGHT + index] != 0;
}
