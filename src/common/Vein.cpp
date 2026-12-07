#include "Vein.hpp"
#include "FloatMath.hpp"
#include <algorithm>

namespace
{
class SinTable
{
public:
    SinTable()
    {
        for (int i = 0; i < 65536; i++)
        {
            table_[i] = std::sin(i * std::numbers::pi * 2.0 / 65536.0);
        }
    }

    float sin(float x) const
    {
        return table_[(int)(x * 10430.378f) & 0xffff];
    }

    float cos(float x) const
    {
        return table_[(int)(x * 10430.378f + 16384.0f) & 0xffff];
    }

private:
    float table_[65536];
};

const SinTable sinTable;

struct Sphere
{
    float x;
    float y;
    float z;
    float r2;
    float r;
};

// OreFeature::place: spheres along an axis, kept in the same float order as the game
class Vein
{
public:
    Vein(Random &random, Pos origin, int size)
    {
        axis(random, origin, size);
        addSpheres(random, size);
        dropInnerSpheres();
    }

    void blocks(std::vector<Pos> &out) const
    {
        int lo[3];
        int hi[3];
        box(lo, hi);
        out.clear();
        for (int x = lo[0]; x <= hi[0]; x++)
        for (int z = lo[2]; z <= hi[2]; z++)
        {
            if (!nearAxis(x + 0.5f, z + 0.5f))
            {
                continue;
            }
            for (int y = lo[1]; y <= hi[1]; y++)
            {
                if (covers(x + 0.5f, y + 0.5f, z + 0.5f))
                {
                    out.push_back({x, y, z});
                }
            }
        }
    }

private:
    float x1_; // start of the axis
    float y1_;
    float z1_;
    float dx_; // the axis
    float dy_;
    float dz_;
    float ux_; // its unit vector
    float uy_;
    float uz_;
    float vx_; // unit vector of its horizontal part
    float vz_;
    std::vector<Sphere> spheres_;
    float maxR2_ = 0;

    void axis(Random &random, Pos origin, int size)
    {
        float angle = random.nextFloat() * PI;
        float dx = size * 0.125f * sinTable.sin(angle);
        float dz = size * 0.125f * sinTable.cos(angle);
        int r1 = random.nextInt(3);
        int r2 = random.nextInt(3);
        x1_ = (origin.x + dx) + 8.0f;
        z1_ = (origin.z + dz) + 8.0f;
        y1_ = (r1 - 2.0f) + origin.y;
        dx_ = (8.0f - dx) + origin.x - x1_;
        dz_ = (8.0f - dz) + origin.z - z1_;
        dy_ = (r2 - 2.0f) + origin.y - y1_;
        unitVectors();
    }

    void unitVectors()
    {
        float length = std::sqrt(dy_ * dy_ + dx_ * dx_ + dz_ * dz_);
        ux_ = 0;
        uy_ = 0;
        uz_ = 0;
        if (length >= 1e-4f)
        {
            float inverse = 1.0f / length;
            ux_ = dx_ * inverse;
            uy_ = dy_ * inverse;
            uz_ = dz_ * inverse;
        }
        float flat = std::sqrt(ux_ * ux_ + uz_ * uz_);
        vx_ = 0;
        vz_ = 0;
        if (flat >= 1e-4f)
        {
            float inverse = 1.0f / flat;
            vx_ = inverse * ux_;
            vz_ = inverse * uz_;
        }
    }

    void addSpheres(Random &random, int size)
    {
        float inverse = 1.0f / size;
        float step = inverse * PI;
        for (int i = 0; i < size; i++)
        {
            float r = (sinTable.sin(i * step) + 1.0f) * (random.nextFloat() * size) * 0.03125f + 0.5f;
            Sphere s;
            s.x  = dx_ * i * inverse + x1_;
            s.y  = dy_ * i * inverse + y1_;
            s.z  = dz_ * i * inverse + z1_;
            s.r2 = r * r;
            s.r  = std::fabs(r);
            spheres_.push_back(s);
        }
    }

    bool insideLater(size_t i) const
    {
        const Sphere &s = spheres_[i];
        for (size_t j = i + 1; j < spheres_.size(); j++)
        {
            const Sphere &t = spheres_[j];
            if (s.r > t.r)
            {
                continue;
            }
            float ax = t.x - s.x;
            float ay = t.y - s.y;
            float az = t.z - s.z;
            if (s.r + std::sqrt(ay * ay + ax * ax + az * az) < t.r)
            {
                return true;
            }
        }
        return false;
    }

    // spheres inside a later, larger one add no blocks
    void dropInnerSpheres()
    {
        std::vector<Sphere> kept;
        for (size_t i = 0; i < spheres_.size(); i++)
        {
            if (insideLater(i))
            {
                continue;
            }
            kept.push_back(spheres_[i]);
            if (maxR2_ < spheres_[i].r2)
            {
                maxR2_ = spheres_[i].r2;
            }
        }
        spheres_ = std::move(kept);
    }

    void box(int lo[3], int hi[3]) const
    {
        for (int a = 0; a < 3; a++)
        {
            lo[a] =  (1 << 30);
            hi[a] = -(1 << 30);
        }
        for (const Sphere &s : spheres_)
        {
            float center[3] = {s.x, s.y, s.z};
            for (int a = 0; a < 3; a++)
            {
                lo[a] = std::min(lo[a], floorInt(center[a] - s.r));
                hi[a] = std::max(hi[a], floorInt(center[a] + s.r));
            }
        }
    }

    bool nearAxis(float fx, float fz) const
    {
        float t = (fz - z1_) * vz_ + (fx - x1_) * vx_;
        float px = fx - (t * vx_ + x1_);
        float pz = fz - (t * vz_ + z1_);
        return (pz * pz + px * px) <= maxR2_;
    }

    bool covers(float fx, float fy, float fz) const
    {
        float t = uy_ * (fy - y1_) + (fx - x1_) * ux_ + (fz - z1_) * uz_;
        float ex = fx - (t * ux_ + x1_);
        float ey = fy - (t * uy_ + y1_);
        float ez = fz - (t * uz_ + z1_);
        if (ey * ey + ex * ex + ez * ez > maxR2_)
        {
            return false;
        }
        
        for (const Sphere &s : spheres_)
        {
            float ax = fx - s.x;
            float ay = fy - s.y;
            float az = fz - s.z;
            if (ay * ay + ax * ax + az * az < s.r2)
            {
                return true;
            }
        }
        return false;
    }
};

} // namespace

void oreVein(Random &random, Pos origin, int size, std::vector<Pos> &blocks)
{
    Vein(random, origin, size).blocks(blocks);
}
