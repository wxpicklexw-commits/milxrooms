#pragma once
#include <GL/glew.h>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

// Procedural, tileable material textures. Nothing is loaded from disk.
namespace tex {

constexpr int LAYERS = 17;
constexpr int SIZE = 512;

enum : int {
    CARPET = 0,
    WALLPAPER = 1,
    CEILING = 2,
    CONCRETE = 3,
    TILE = 4,
    POOLTILE = 5,
    CARDBOARD = 6,
    METAL = 7,
    ASPHALT = 8,
    GRASS = 9,
    SIDING = 10,
    BRICK = 11,
    ROOF = 12,
    WOOD = 13,
    MOLD = 14,
    RUBBER = 15,
    GLASS = 16
};

inline uint32_t hashU(uint32_t x) {
    x ^= x >> 16; x *= 0x7feb352du;
    x ^= x >> 15; x *= 0x846ca68bu;
    x ^= x >> 16;
    return x;
}

// Periodic lattice noise, so every texture tiles without a visible seam.
inline float lattice(int x, int y, int period, int seed) {
    int px = ((x % period) + period) % period;
    int py = ((y % period) + period) % period;
    uint32_t h = hashU((uint32_t)(px * 374761393 + py * 668265263 + seed * 1442695041));
    return (h & 0xFFFFFFu) / 16777215.0f;
}

inline float smoothStep(float t) { return t * t * (3.0f - 2.0f * t); }

inline float noise(float x, float y, int period, int seed) {
    int x0 = (int)std::floor(x), y0 = (int)std::floor(y);
    float fx = x - x0, fy = y - y0;
    float a = lattice(x0, y0, period, seed);
    float b = lattice(x0 + 1, y0, period, seed);
    float c = lattice(x0, y0 + 1, period, seed);
    float d = lattice(x0 + 1, y0 + 1, period, seed);
    float u = smoothStep(fx), v = smoothStep(fy);
    return (a * (1.0f - u) + b * u) * (1.0f - v) + (c * (1.0f - u) + d * u) * v;
}

inline float fbm(float x, float y, int period, int octaves, int seed) {
    float sum = 0.0f, amp = 0.5f;
    int p = period;
    for (int i = 0; i < octaves; ++i) {
        sum += amp * noise(x, y, p, seed + i * 131);
        x *= 2.0f; y *= 2.0f; p *= 2; amp *= 0.5f;
    }
    return sum;
}

inline float clamp01(float v) { return v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v); }
inline float mixf(float a, float b, float t) { return a + (b - a) * t; }

struct RGB { float r, g, b; };

// One material: colour + height (height becomes a normal map).
inline void sampleLayer(int layer, float u, float v, RGB& out, float& height) {
    // uv in [0,1); scale into lattice space.
    const int P = 8;
    float x = u * P, y = v * P;

    switch (layer) {
    case CARPET: {
        float fibre = fbm(x * 26.0f, y * 26.0f, P * 26, 3, 11);
        float coarse = fbm(x * 3.0f, y * 3.0f, P * 3, 4, 23);
        float damp = clamp01((fbm(x * 1.5f, y * 1.5f, P, 3, 61) - 0.52f) * 3.4f);
        float ribA = 0.5f + 0.5f * std::sin(x * 6.2831853f * 15.0f + std::sin(y * 6.2831853f * 2.0f));
        float ribB = 0.5f + 0.5f * std::sin(y * 6.2831853f * 17.0f + std::sin(x * 6.2831853f * 3.0f));
        float pile = 0.90f + (ribA * ribB - 0.25f) * 0.16f;
        float light = (0.92f + fibre * 0.17f + coarse * 0.10f) * pile;
        out = { 0.420f * light, 0.372f * light, 0.240f * light };
        out.r *= 1.0f - damp * 0.22f;
        out.g *= 1.0f - damp * 0.24f;
        out.b *= 1.0f - damp * 0.18f;
        float stain = clamp01((fbm(x * 2.2f + 4.0f, y * 2.2f, P * 2, 4, 97) - 0.58f) * 5.0f);
        float track = clamp01((fbm(x * 0.9f + 11.0f, y * 1.4f, P, 3, 101) - 0.57f) * 3.6f);
        float wear = clamp01((0.64f - fbm(x * 1.1f, y * 1.1f, P, 3, 109)) * 2.8f);
        float darken = clamp01(stain * 0.78f + track * 0.48f + damp * 0.22f);
        out.r *= 1.0f - darken * 0.30f + wear * 0.035f;
        out.g *= 1.0f - darken * 0.34f + wear * 0.025f;
        out.b *= 1.0f - darken * 0.39f + wear * 0.012f;
        height = fibre * 0.58f + coarse * 0.22f + (ribA * ribB) * 0.20f - damp * 0.06f;
        break;
    }
    case WALLPAPER: {
        float grain = fbm(x * 34.0f, y * 34.0f, P * 34, 3, 7);
        float blotch = fbm(x * 2.0f, y * 2.0f, P * 2, 4, 41);
        float streak = 0.990f + 0.010f * std::sin(u * 6.2831853f * 3.0f);
        float base = 0.92f + grain * 0.12f + (blotch - 0.5f) * 0.06f;
        out = { 0.735f * base * streak, 0.678f * base * streak, 0.430f * base * streak };
        float patternA = std::sin(x * 6.2831853f * 5.0f);
        float patternB = std::sin(y * 6.2831853f * 3.0f + std::cos(x * 6.2831853f * 2.0f));
        float damask = clamp01((patternA * patternB - 0.42f) * 2.4f);
        out.r *= 1.0f + damask * 0.020f;
        out.g *= 1.0f + damask * 0.017f;
        out.b *= 1.0f + damask * 0.010f;
        float seam = 1.0f - smoothStep(clamp01(std::min(u * 24.0f - std::floor(u * 24.0f), 1.0f - (u * 24.0f - std::floor(u * 24.0f))) / 0.016f));
        out.r *= 1.0f - seam * 0.055f;
        out.g *= 1.0f - seam * 0.058f;
        out.b *= 1.0f - seam * 0.060f;
        float damp = clamp01((fbm(x * 4.0f, y * 4.0f, P * 4, 3, 133) - 0.62f) * 2.6f);
        float run = clamp01((fbm(x * 3.0f + 7.0f, y * 1.2f, P * 2, 3, 137) - 0.60f) * 4.2f);
        float waterMark = clamp01(damp * 0.72f + run * 0.58f);
        out.r = mixf(out.r, out.r * 0.77f, waterMark);
        out.g = mixf(out.g, out.g * 0.79f, waterMark);
        out.b = mixf(out.b, out.b * 0.72f, waterMark);
        float speck = fbm(x * 90.0f, y * 90.0f, P * 90, 2, 5);
        out.r *= 0.97f + speck * 0.05f;
        out.g *= 0.97f + speck * 0.05f;
        out.b *= 0.97f + speck * 0.05f;
        height = grain * 0.27f + blotch * 0.50f + speck * 0.10f + damask * 0.025f - seam * 0.02f - waterMark * 0.04f;
        break;
    }
    case CEILING: {
        // One texture repeat = one 60 cm acoustic panel with its metal T-bar.
        float pit = fbm(x * 24.0f, y * 24.0f, P * 24, 3, 17);
        float stain = clamp01((fbm(x * 2.5f, y * 2.5f, P * 3, 4, 211) - 0.55f) * 3.0f);
        float base = 0.96f + pit * 0.07f;
        out = { 0.840f * base, 0.832f * base, 0.780f * base };
        out.r = mixf(out.r, 0.70f, stain * 0.40f);
        out.g = mixf(out.g, 0.67f, stain * 0.40f);
        out.b = mixf(out.b, 0.58f, stain * 0.40f);
        // Metal grid on the panel border.
        float eu = std::min(u, 1.0f - u);
        float ev = std::min(v, 1.0f - v);
        float edge = std::min(eu, ev);
        float bar = 1.0f - smoothStep(clamp01(edge / 0.016f));
        out.r = mixf(out.r, 0.470f + pit * 0.10f, bar);
        out.g = mixf(out.g, 0.468f + pit * 0.10f, bar);
        out.b = mixf(out.b, 0.450f + pit * 0.10f, bar);
        height = (1.0f - bar) * 0.5f + pit * 0.30f - bar * 0.35f;
        break;
    }
    case CONCRETE: {
        float mott = fbm(x * 6.0f, y * 6.0f, P * 6, 4, 31);
        float fine = fbm(x * 40.0f, y * 40.0f, P * 40, 3, 53);
        float base = 0.72f + mott * 0.34f + fine * 0.10f;
        out = { 0.352f * base, 0.348f * base, 0.330f * base };
        float crack = fbm(x * 5.0f, y * 5.0f, P * 5, 4, 191);
        float line = 1.0f - smoothStep(clamp01(std::fabs(crack - 0.5f) / 0.012f));
        out.r *= 1.0f - line * 0.45f;
        out.g *= 1.0f - line * 0.45f;
        out.b *= 1.0f - line * 0.45f;
        height = mott * 0.5f + fine * 0.4f - line * 0.4f;
        break;
    }
    case TILE:
    case POOLTILE: {
        // 8 x 8 small tiles per repeat; grout grooves between them.
        const float T = 4.0f;
        float tu = u * T, tv = v * T;
        int ti = (int)std::floor(tu), tj = (int)std::floor(tv);
        float fu = tu - ti, fv = tv - tj;
        float gu = std::min(fu, 1.0f - fu);
        float gv = std::min(fv, 1.0f - fv);
        float grout = 1.0f - smoothStep(clamp01(std::min(gu, gv) / 0.035f));
        float tint = (lattice(ti, tj, (int)T, 3) - 0.5f) * 0.06f;
        float grime = fbm(x * 12.0f, y * 12.0f, P * 12, 3, 71);
        RGB tileCol;
        if (layer == TILE) tileCol = { 0.800f, 0.792f, 0.760f };
        else               tileCol = { 0.775f, 0.845f, 0.855f };
        tileCol.r += tint; tileCol.g += tint; tileCol.b += tint;
        float glossVar = 0.93f + grime * 0.13f;
        float mineral = clamp01((fbm(x * 1.8f, y * 1.8f, P * 2, 3, 419) - 0.56f) * 2.8f);
        tileCol.r *= glossVar * (1.0f - mineral * 0.07f);
        tileCol.g *= glossVar * (1.0f - mineral * 0.065f);
        tileCol.b *= glossVar * (1.0f - mineral * 0.045f);
        RGB groutCol = layer == TILE ? RGB{0.49f, 0.48f, 0.45f} : RGB{0.43f, 0.54f, 0.56f};
        out.r = mixf(tileCol.r, groutCol.r, grout);
        out.g = mixf(tileCol.g, groutCol.g, grout);
        out.b = mixf(tileCol.b, groutCol.b, grout);
        out.r *= 1.0f - grout * 0.08f;
        out.g *= 1.0f - grout * 0.08f;
        out.b *= 1.0f - grout * 0.08f;
        height = (1.0f - grout) * 0.85f + grime * 0.13f - mineral * 0.05f;
        break;
    }
    case CARDBOARD: {
        float corr = 0.5f + 0.5f * std::sin(v * 6.2831853f * 24.0f);
        float fibre = fbm(x * 30.0f, y * 30.0f, P * 30, 3, 13);
        float base = 0.82f + fibre * 0.22f + corr * 0.06f;
        out = { 0.480f * base, 0.366f * base, 0.238f * base };
        float dirt = clamp01((fbm(x * 3.0f, y * 3.0f, P * 3, 3, 157) - 0.55f) * 3.0f);
        out.r *= 1.0f - dirt * 0.20f;
        out.g *= 1.0f - dirt * 0.22f;
        out.b *= 1.0f - dirt * 0.20f;
        height = corr * 0.6f + fibre * 0.4f;
        break;
    }
    case ASPHALT: {
        float agg = fbm(x * 48.0f, y * 48.0f, P * 48, 3, 301);
        float coarse = fbm(x * 7.0f, y * 7.0f, P * 7, 4, 307);
        float base = 0.72f + agg * 0.30f + coarse * 0.12f;
        out = { 0.150f * base, 0.148f * base, 0.145f * base };
        float crack = fbm(x * 4.0f, y * 4.0f, P * 4, 4, 311);
        float line = 1.0f - smoothStep(clamp01(std::fabs(crack - 0.5f) / 0.010f));
        out.r *= 1.0f - line * 0.35f;
        out.g *= 1.0f - line * 0.35f;
        out.b *= 1.0f - line * 0.35f;
        height = agg * 0.8f + coarse * 0.2f - line * 0.3f;
        break;
    }
    case GRASS: {
        float blade = fbm(x * 60.0f, y * 60.0f, P * 60, 3, 331);
        float patch = fbm(x * 3.0f, y * 3.0f, P * 3, 4, 337);
        float base = 0.70f + blade * 0.34f + patch * 0.20f;
        out = { 0.105f * base, 0.150f * base, 0.082f * base };
        float dry = clamp01((fbm(x * 2.2f, y * 2.2f, P * 2, 3, 347) - 0.60f) * 3.0f);
        out.r = mixf(out.r, 0.190f, dry * 0.5f);
        out.g = mixf(out.g, 0.170f, dry * 0.5f);
        out.b = mixf(out.b, 0.090f, dry * 0.5f);
        height = blade * 0.85f + patch * 0.15f;
        break;
    }
    case SIDING: {
        // Horizontal boards, one repeat = 12 boards.
        float row = v * 12.0f;
        float f = row - std::floor(row);
        float groove = 1.0f - smoothStep(clamp01(std::min(f, 1.0f - f) / 0.06f));
        float grain = fbm(x * 40.0f, y * 8.0f, P * 40, 3, 353);
        float base = 0.86f + grain * 0.18f;
        out = { 0.560f * base, 0.545f * base, 0.470f * base };
        out.r *= 1.0f - groove * 0.30f;
        out.g *= 1.0f - groove * 0.30f;
        out.b *= 1.0f - groove * 0.30f;
        float weather = clamp01((fbm(x * 2.0f, y * 2.0f, P * 2, 3, 359) - 0.55f) * 2.4f);
        out.r *= 1.0f - weather * 0.10f;
        out.g *= 1.0f - weather * 0.12f;
        out.b *= 1.0f - weather * 0.14f;
        height = (1.0f - groove) * 0.7f + grain * 0.3f;
        break;
    }
    case BRICK: {
        // 8 bricks per row, 16 rows, every other row offset by half a brick.
        float bu = u * 8.0f;
        float bv = v * 16.0f;
        int row = (int)std::floor(bv);
        float fu = bu - std::floor(bu) + (row % 2 ? 0.5f : 0.0f);
        fu -= std::floor(fu);
        float fv = bv - std::floor(bv);
        float mortarU = 1.0f - smoothStep(clamp01(std::min(fu, 1.0f - fu) / 0.055f));
        float mortarV = 1.0f - smoothStep(clamp01(std::min(fv, 1.0f - fv) / 0.10f));
        float mortar = std::max(mortarU, mortarV);
        float tone = (lattice((int)std::floor(bu), row, 8, 367) - 0.5f) * 0.10f;
        float grain = fbm(x * 30.0f, y * 30.0f, P * 30, 3, 373);
        RGB brick = { 0.330f + tone, 0.160f + tone * 0.6f, 0.120f + tone * 0.4f };
        brick.r *= 0.90f + grain * 0.20f;
        brick.g *= 0.90f + grain * 0.20f;
        brick.b *= 0.90f + grain * 0.20f;
        out.r = mixf(brick.r, 0.420f, mortar);
        out.g = mixf(brick.g, 0.410f, mortar);
        out.b = mixf(brick.b, 0.390f, mortar);
        height = (1.0f - mortar) * 0.8f + grain * 0.2f;
        break;
    }
    case ROOF: {
        // Shingle courses, 10 rows per repeat.
        float rv = v * 10.0f;
        int row = (int)std::floor(rv);
        float fv = rv - std::floor(rv);
        float ru = u * 14.0f + (row % 2 ? 0.5f : 0.0f);
        float fu = ru - std::floor(ru);
        float gap = 1.0f - smoothStep(clamp01(std::min(fv, 1.0f - fv) / 0.08f));
        float tab = 1.0f - smoothStep(clamp01(std::min(fu, 1.0f - fu) / 0.05f));
        float seam = std::max(gap, tab);
        float grit = fbm(x * 50.0f, y * 50.0f, P * 50, 3, 379);
        float base = 0.80f + grit * 0.26f;
        out = { 0.115f * base, 0.110f * base, 0.105f * base };
        out.r *= 1.0f - seam * 0.40f;
        out.g *= 1.0f - seam * 0.40f;
        out.b *= 1.0f - seam * 0.40f;
        height = (1.0f - seam) * 0.75f + grit * 0.25f;
        break;
    }
    case WOOD: {
        float grain = fbm(x * 3.0f, y * 34.0f, P * 34, 4, 383);
        float ring = 0.5f + 0.5f * std::sin((y * 26.0f + grain * 3.0f) * 6.2831853f);
        float knot = clamp01((fbm(x * 5.0f, y * 5.0f, P * 5, 3, 389) - 0.66f) * 5.0f);
        float base = 0.82f + grain * 0.24f + ring * 0.08f;
        out = { 0.300f * base, 0.205f * base, 0.120f * base };
        out.r *= 1.0f - knot * 0.35f;
        out.g *= 1.0f - knot * 0.35f;
        out.b *= 1.0f - knot * 0.35f;
        height = grain * 0.6f + ring * 0.3f - knot * 0.2f;
        break;
    }
    case MOLD: {
        float broad = fbm(x * 1.7f, y * 1.7f, P * 2, 5, 431);
        float colony = clamp01((fbm(x * 7.0f, y * 7.0f, P * 7, 4, 439) - 0.48f) * 3.8f);
        float spore = fbm(x * 78.0f, y * 78.0f, P * 78, 2, 443);
        float edge = clamp01((broad - 0.49f) * 5.0f);
        float mottled = colony * edge;
        float pale = clamp01((spore - 0.70f) * 4.5f);
        out = {0.42f, 0.39f, 0.29f};
        out.r = mixf(out.r, 0.17f + spore * 0.08f, mottled);
        out.g = mixf(out.g, 0.23f + spore * 0.11f, mottled);
        out.b = mixf(out.b, 0.12f + spore * 0.05f, mottled);
        out.r = mixf(out.r, 0.64f, pale * mottled);
        out.g = mixf(out.g, 0.62f, pale * mottled);
        out.b = mixf(out.b, 0.45f, pale * mottled);
        height = broad * 0.38f + colony * 0.52f + spore * 0.10f;
        break;
    }
    case RUBBER: {
        float grain = fbm(x * 48.0f, y * 48.0f, P * 48, 3, 457);
        float rib = 0.5f + 0.5f * std::sin(y * 6.2831853f * 38.0f);
        float diamondA = std::fabs(std::sin(x * 6.2831853f * 8.0f + y * 6.2831853f * 8.0f));
        float diamondB = std::fabs(std::sin(x * 6.2831853f * 8.0f - y * 6.2831853f * 8.0f));
        float tread = smoothStep(clamp01((diamondA * diamondB - 0.42f) * 5.0f));
        float wear = clamp01((fbm(x * 2.4f, y * 2.4f, P * 2, 3, 463) - 0.60f) * 3.5f);
        float shade = 0.72f + grain * 0.18f + rib * 0.035f + tread * 0.10f;
        out = {0.105f * shade, 0.112f * shade, 0.108f * shade};
        out.r = mixf(out.r, 0.19f, wear * 0.28f);
        out.g = mixf(out.g, 0.18f, wear * 0.25f);
        out.b = mixf(out.b, 0.15f, wear * 0.18f);
        height = grain * 0.38f + tread * 0.55f + rib * 0.07f;
        break;
    }
    case GLASS: {
        float haze = fbm(x * 2.0f, y * 2.0f, P * 2, 4, 479);
        float dust = fbm(x * 44.0f, y * 44.0f, P * 44, 2, 487);
        float vertical = 0.5f + 0.5f * std::sin(x * 6.2831853f * 31.0f + haze * 2.0f);
        float streak = clamp01((fbm(x * 6.0f, y * 1.3f, P * 6, 4, 491) - 0.56f) * 3.0f);
        float smudge = clamp01((haze - 0.55f) * 3.2f);
        float base = 0.80f + dust * 0.12f - smudge * 0.16f - streak * 0.10f;
        out = {0.32f * base, 0.43f * base, 0.47f * base};
        out.r += vertical * 0.018f;
        out.g += vertical * 0.026f;
        out.b += vertical * 0.030f;
        height = dust * 0.12f + haze * 0.24f - streak * 0.05f;
        break;
    }
    case METAL:
    default: {
        float brushed = fbm(x * 70.0f, y * 4.0f, P * 70, 3, 29);
        float spot = fbm(x * 4.0f, y * 4.0f, P * 4, 3, 89);
        float base = 0.86f + brushed * 0.20f + spot * 0.10f;
        out = { 0.372f * base, 0.378f * base, 0.382f * base };
        float rust = clamp01((fbm(x * 2.4f, y * 2.4f, P * 2, 4, 199) - 0.62f) * 4.0f);
        out.r = mixf(out.r, 0.310f, rust);
        out.g = mixf(out.g, 0.198f, rust);
        out.b = mixf(out.b, 0.128f, rust);
        height = brushed * 0.6f + spot * 0.3f + rust * 0.15f;
        break;
    }
    }
}

struct Textures {
    GLuint albedo = 0;
    GLuint normal = 0;
    bool ready = false;
};

inline Textures generate() {
    Textures t;
    std::vector<uint8_t> albedoS(LAYERS * SIZE * SIZE * 4);
    std::vector<uint8_t> normalS(LAYERS * SIZE * SIZE * 4);
    std::vector<float> height(SIZE * SIZE);

    for (int layer = 0; layer < LAYERS; ++layer) {
        for (int y = 0; y < SIZE; ++y) {
            for (int x = 0; x < SIZE; ++x) {
                float u = (x + 0.5f) / SIZE;
                float v = (y + 0.5f) / SIZE;
                RGB c{};
                float h = 0.0f;
                sampleLayer(layer, u, v, c, h);
                height[y * SIZE + x] = h;
                size_t idx = ((size_t)layer * SIZE * SIZE + (size_t)y * SIZE + x) * 4;
                albedoS[idx + 0] = (uint8_t)(clamp01(c.r) * 255.0f + 0.5f);
                albedoS[idx + 1] = (uint8_t)(clamp01(c.g) * 255.0f + 0.5f);
                albedoS[idx + 2] = (uint8_t)(clamp01(c.b) * 255.0f + 0.5f);
                albedoS[idx + 3] = 255;
            }
        }

        // Convert the height field into a tangent-space normal map.
        const float strength = 2.2f;
        for (int y = 0; y < SIZE; ++y) {
            for (int x = 0; x < SIZE; ++x) {
                float hl = height[y * SIZE + ((x - 1 + SIZE) % SIZE)];
                float hr = height[y * SIZE + ((x + 1) % SIZE)];
                float hd = height[((y - 1 + SIZE) % SIZE) * SIZE + x];
                float hu = height[((y + 1) % SIZE) * SIZE + x];
                float dx = (hr - hl) * strength;
                float dy = (hu - hd) * strength;
                float len = std::sqrt(dx * dx + dy * dy + 1.0f);
                size_t idx = ((size_t)layer * SIZE * SIZE + (size_t)y * SIZE + x) * 4;
                normalS[idx + 0] = (uint8_t)(clamp01((-dx / len) * 0.5f + 0.5f) * 255.0f + 0.5f);
                normalS[idx + 1] = (uint8_t)(clamp01((-dy / len) * 0.5f + 0.5f) * 255.0f + 0.5f);
                normalS[idx + 2] = (uint8_t)(clamp01((1.0f / len) * 0.5f + 0.5f) * 255.0f + 0.5f);
                normalS[idx + 3] = 255;
            }
        }
    }

    auto upload = [](GLuint& id, const std::vector<uint8_t>& data, bool srgb) {
        glGenTextures(1, &id);
        glBindTexture(GL_TEXTURE_2D_ARRAY, id);
        glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, srgb ? GL_SRGB8_ALPHA8 : GL_RGBA8, SIZE, SIZE, LAYERS, 0,
                     GL_RGBA, GL_UNSIGNED_BYTE, data.data());
        glGenerateMipmap(GL_TEXTURE_2D_ARRAY);
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, GL_REPEAT);
        if (glewIsSupported("GL_EXT_texture_filter_anisotropic")) {
            GLfloat maxAniso = 1.0f;
            glGetFloatv(0x84FF, &maxAniso);
            glTexParameterf(GL_TEXTURE_2D_ARRAY, 0x84FE, std::min(8.0f, maxAniso));
        }
    };

    upload(t.albedo, albedoS, true);
    upload(t.normal, normalS, false);
    glBindTexture(GL_TEXTURE_2D_ARRAY, 0);
    t.ready = true;
    return t;
}

} // namespace tex
