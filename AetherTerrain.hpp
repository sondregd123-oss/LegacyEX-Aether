// The terrain of The Aether (The-Aether-Team/The-Aether 1.21.1, worldgen/noise_settings/skylands.json and
// density_function/base_3d_noise_aether.json, LGPL-3.0): the same formula, on the blended noise and the random
// numbers newer Java versions use, which this game does not have.
#ifndef AETHER_TERRAIN_HPP
#define AETHER_TERRAIN_HPP

#include <math.h>
#include <stdint.h>

namespace AetherTerrain
{
class Random128 // xoroshiro128++
{
public:
    Random128(uint64_t lo, uint64_t hi) : m_lo(lo), m_hi(hi) {}

    // The random numbers of a name in a world with this seed; lo and hi are the md5 of the name.
    static Random128 named(int64_t seed, uint64_t nameLo, uint64_t nameHi)
    {
        const uint64_t lo = (uint64_t)seed ^ 0x6A09E667F3BCC909ULL;
        Random128 world(mix(lo), mix(lo + 0x9E3779B97F4A7C15ULL));
        const uint64_t a = world.next();
        const uint64_t b = world.next();
        return Random128(a ^ nameLo, b ^ nameHi);
    }

    uint64_t next()
    {
        const uint64_t lo = m_lo;
        uint64_t hi = m_hi;
        const uint64_t result = rotate(lo + hi, 17) + lo;
        hi ^= lo;
        m_lo = rotate(lo, 49) ^ hi ^ (hi << 21);
        m_hi = rotate(hi, 28);
        return result;
    }
    double nextDouble() { return (next() >> 11) * 1.1102230246251565E-16; }
    int nextInt(uint32_t bound)
    {
        uint64_t m = (next() & 0xFFFFFFFFULL) * bound;
        if ((uint32_t)m < bound)
            for (const uint32_t least = (0u - bound) % bound; (uint32_t)m < least;)
                m = (next() & 0xFFFFFFFFULL) * bound;
        return (int)(m >> 32);
    }

private:
    static uint64_t rotate(uint64_t v, int n) { return (v << n) | (v >> (64 - n)); }
    static uint64_t mix(uint64_t v)
    {
        v = (v ^ (v >> 30)) * 0xBF58476D1CE4E5B9ULL;
        v = (v ^ (v >> 27)) * 0x94D049BB133111EBULL;
        return v ^ (v >> 31);
    }

    uint64_t m_lo, m_hi;
};

inline double Lerp(double t, double a, double b) { return a + t * (b - a); }

class Octave
{
public:
    void init(Random128* random)
    {
        m_x = random->nextDouble() * 256.0;
        m_y = random->nextDouble() * 256.0;
        m_z = random->nextDouble() * 256.0;
        for (int i = 0; i < 256; ++i)
            m_p[i] = (unsigned char)i;
        for (int i = 0; i < 256; ++i)
        {
            const int j = i + random->nextInt(256 - i);
            const unsigned char swap = m_p[i];
            m_p[i] = m_p[j];
            m_p[j] = swap;
        }
    }

    double at(double x, double y, double z, double yScale, double yMax) const
    {
        x = wrap(x) + m_x;
        y = wrap(y) + m_y;
        z = wrap(z) + m_z;
        const int ix = (int)floor(x), iy = (int)floor(y), iz = (int)floor(z);
        const double fx = x - ix, fy = y - iy, fz = z - iz;
        const double step = yMax >= 0.0 && yMax < fy ? yMax : fy;
        const double gy = fy - floor(step / yScale + 1.0E-7) * yScale;
        const int a = p(ix), b = p(ix + 1);
        const int aa = p(a + iy), ab = p(a + iy + 1), ba = p(b + iy), bb = p(b + iy + 1);
        const double tx = fade(fx), ty = fade(fy), tz = fade(fz);
        return Lerp(tz,
                    Lerp(ty, Lerp(tx, dot(aa + iz, fx, gy, fz), dot(ba + iz, fx - 1, gy, fz)),
                         Lerp(tx, dot(ab + iz, fx, gy - 1, fz), dot(bb + iz, fx - 1, gy - 1, fz))),
                    Lerp(ty, Lerp(tx, dot(aa + iz + 1, fx, gy, fz - 1), dot(ba + iz + 1, fx - 1, gy, fz - 1)),
                         Lerp(tx, dot(ab + iz + 1, fx, gy - 1, fz - 1), dot(bb + iz + 1, fx - 1, gy - 1, fz - 1))));
    }

private:
    static double wrap(double v) { return v - floor(v / 33554432.0 + 0.5) * 33554432.0; }
    static double fade(double t) { return t * t * t * (t * (t * 6.0 - 15.0) + 10.0); }
    int p(int i) const { return m_p[i & 255]; }
    double dot(int i, double x, double y, double z) const
    {
        static const signed char g[16][3] = {{1, 1, 0},  {-1, 1, 0},  {1, -1, 0}, {-1, -1, 0}, {1, 0, 1},  {-1, 0, 1},
                                             {1, 0, -1}, {-1, 0, -1}, {0, 1, 1},  {0, -1, 1},  {0, 1, -1}, {0, -1, -1},
                                             {1, 1, 0},  {0, -1, 1},  {-1, 1, 0}, {0, -1, -1}};
        const signed char* v = g[p(i) & 15];
        return v[0] * x + v[1] * y + v[2] * z;
    }

    double m_x, m_y, m_z;
    unsigned char m_p[256];
};

// Java's NormalNoise with up to three octaves: two noises laid over each other, each octave seeded by its name.
class ClimateNoise
{
public:
    void init(Random128 random, int firstOctave, int size, double a0, double a1, double a2)
    {
        static const uint64_t names[8][2] = {// md5 of octave_-8 to octave_-1; 0 is not needed
            {0x0EF68EC68504005EULL, 0x48B6BF93A2789640ULL}, {0xF11268128982754FULL, 0x257A1D670430B0AAULL},
            {0xE51C98CE7D1DE664ULL, 0x5F9478A733040C45ULL}, {0, 0},
            {0, 0},                                         {0x53D39C6752DAC858ULL, 0xBCD1C5A80AB65B3EULL},
            {0xB4A24D7A84E7677BULL, 0x023FF9668E89B5C4ULL}, {0xDFFA22B534C5F608ULL, 0xB9B67517D3665CA9ULL}};
        m_amplitude[0] = a0;
        m_amplitude[1] = a1;
        m_amplitude[2] = a2;
        for (int n = 0; n < 2; ++n)
        {
            const uint64_t lo = random.next(), hi = random.next();
            for (int i = 0; i < 3; ++i)
                if (m_amplitude[i] != 0.0)
                {
                    Random128 octave(lo ^ names[firstOctave + 8 + i][0], hi ^ names[firstOctave + 8 + i][1]);
                    m_octave[n][i].init(&octave);
                }
        }
        m_frequency = pow(2.0, firstOctave);
        const int span = a2 != 0.0 ? 2 : 1;
        m_value = pow(2.0, size - 1) / (pow(2.0, size) - 1.0) / 6.0 / (0.1 * (1.0 + 1.0 / (span + 1)));
    }
    double at(double x, double y, double z) const
    {
        const double S = 1.0181268882175227;
        return (one(0, x, y, z) + one(1, x * S, y * S, z * S)) * m_value;
    }

private:
    double one(int n, double x, double y, double z) const
    {
        double sum = 0.0, f = m_frequency, v = 1.0;
        for (int i = 0; i < 3; ++i, f *= 2.0, v /= 2.0)
            if (m_amplitude[i] != 0.0)
                sum += m_amplitude[i] * m_octave[n][i].at(x * f, y * f, z * f, 1.0, 0.0) * v;
        return sum;
    }

    Octave m_octave[2][3];
    double m_amplitude[3], m_frequency, m_value;
};

enum Biome { MEADOW, GROVE, WOODLAND, FOREST };

const int HEIGHT = 128;
const int CELL_XZ = 8;
const int CELL_Y = 4;

class Noise
{
public:
    explicit Noise(int64_t seed)
    {
        Random128 random = Random128::named(seed, 0x1EE555222EF96F14ULL, 0xE2BEDFDBEBE43D33ULL); // minecraft:terrain
        for (int i = 0; i < 16; ++i)
            m_low[i].init(&random);
        for (int i = 0; i < 16; ++i)
            m_high[i].init(&random);
        for (int i = 0; i < 8; ++i)
            m_main[i].init(&random);
        m_temperature.init(Random128::named(seed, 0xE2DCC11F96499D94ULL, 0x9C1471169AC641A7ULL), -8, 6, 1.5, 0.0, 1.0);
        m_vegetation.init(Random128::named(seed, 0xF55172F4B47CCFBEULL, 0x94B7FBB6B07B518CULL), -7, 6, 1.0, 1.0, 0.0);
        m_offset.init(Random128::named(seed, 0x080518CF6AF25384ULL, 0x3F3DFB40A54FEBD5ULL), -3, 4, 1.0, 1.0, 1.0);
    }

    // dimension/the_aether.json: which biome by temperature and vegetation
    Biome biome(int x, int z) const
    {
        const double sx = x * 0.25 + m_offset.at(x * 0.25, 0.0, z * 0.25) * 4.0;
        const double sz = z * 0.25 + m_offset.at(z * 0.25, x * 0.25, 0.0) * 4.0;
        const double t = m_temperature.at(sx, 0.0, sz), v = m_vegetation.at(sx, 0.0, sz);
        if (t < -0.8)
            return MEADOW;
        if (t < 0.0)
            return v < 0.0 ? MEADOW : FOREST;
        if (t < 0.4)
            return v < 0.0 || v > 0.8 ? GROVE : FOREST;
        if (t < 0.94)
            return v < -0.1 ? GROVE : FOREST;
        return v < -0.1 ? MEADOW : v < 0.8 ? WOODLAND : FOREST;
    }

    // Above 0 is ground. The game asks for the corners of 8x4x8 cells only and blends between them.
    double density(int x, int y, int z) const
    {
        double d = -0.13 + blended(x, y, z);
        d = -0.2 + gradient(y, 56, 128, 1.0, 0.0) * (0.2 + d);
        d = -0.1 + gradient(y, 8, 40, 0.0, 1.0) * (0.1 + d);
        return -0.05 + d;
    }

    // ground[x][z][y] of one chunk
    void chunk(int chunkX, int chunkZ, bool ground[16][16][HEIGHT]) const
    {
        const int across = 16 / CELL_XZ + 1, up = HEIGHT / CELL_Y + 1;
        double corner[across][across][up];
        for (int i = 0; i < across; ++i)
            for (int k = 0; k < across; ++k)
                for (int j = 0; j < up; ++j)
                    corner[i][k][j] = density(chunkX * 16 + i * CELL_XZ, j * CELL_Y, chunkZ * 16 + k * CELL_XZ);
        for (int x = 0; x < 16; ++x)
            for (int z = 0; z < 16; ++z)
                for (int y = 0; y < HEIGHT; ++y)
                {
                    const int i = x / CELL_XZ, k = z / CELL_XZ, j = y / CELL_Y;
                    const double tx = (x % CELL_XZ) / (double)CELL_XZ, tz = (z % CELL_XZ) / (double)CELL_XZ;
                    const double ty = (y % CELL_Y) / (double)CELL_Y;
                    double side[2];
                    for (int n = 0; n < 2; ++n)
                        side[n] = Lerp(tx, Lerp(ty, corner[i][k + n][j], corner[i][k + n][j + 1]),
                                       Lerp(ty, corner[i + 1][k + n][j], corner[i + 1][k + n][j + 1]));
                    ground[x][z][y] = Lerp(tz, side[0], side[1]) > 0.0;
                }
    }

private:
    static double gradient(int y, int fromY, int toY, double from, double to)
    {
        const double t = (double)(y - fromY) / (toY - fromY);
        return t <= 0.0 ? from : t >= 1.0 ? to : Lerp(t, from, to);
    }

    double blended(int blockX, int blockY, int blockZ) const
    {
        const double SCALE = 684.412 * 0.25, XZ_FACTOR = 80.0, Y_FACTOR = 160.0, SMEAR = SCALE * 8.0;
        const double x = blockX * SCALE, y = blockY * SCALE, z = blockZ * SCALE;
        const double mx = x / XZ_FACTOR, my = y / Y_FACTOR, mz = z / XZ_FACTOR;
        double main = 0.0, low = 0.0, high = 0.0, f = 1.0;
        for (int i = 0; i < 8; ++i, f /= 2.0)
            main += m_main[i].at(mx * f, my * f, mz * f, SMEAR / Y_FACTOR * f, my * f) / f;
        const double t = (main / 10.0 + 1.0) / 2.0;
        f = 1.0;
        for (int i = 0; i < 16; ++i, f /= 2.0)
        {
            if (t < 1.0)
                low += m_low[i].at(x * f, y * f, z * f, SMEAR * f, y * f) / f;
            if (t > 0.0)
                high += m_high[i].at(x * f, y * f, z * f, SMEAR * f, y * f) / f;
        }
        return (t <= 0.0 ? low : t >= 1.0 ? high : Lerp(t, low, high)) / 512.0 / 128.0;
    }

    Octave m_low[16], m_high[16], m_main[8];
    ClimateNoise m_temperature, m_vegetation, m_offset;
};
}

#endif
