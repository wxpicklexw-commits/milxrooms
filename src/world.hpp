#pragma once
#include <glm/glm.hpp>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

#include "maps.hpp"
#include "textures.hpp"

struct Box {
    glm::vec3 pos{0.0f};
    glm::vec3 scale{1.0f};
    glm::vec3 color{1.0f};
    int mat = tex::CONCRETE;
    float uv = 1.0f;       // texture repeats per metre
    float rough = 0.9f;
    float metal = 0.0f;
    float emissive = 0.0f;
    bool collide = true;
    bool water = false;
    float rotY = 0.0f;
};

struct Cylinder {
    glm::vec3 pos{0.0f};
    glm::vec3 scale{0.1f, 1.0f, 0.1f};
    glm::vec3 rotation{0.0f};
    glm::vec3 color{1.0f};
    int mat = tex::METAL;
    float uv = 1.0f;
    float rough = 0.7f;
    float metal = 0.0f;
    float emissive = 0.0f;
    bool collide = false;
};

struct Sphere {
    glm::vec3 pos{0.0f};
    glm::vec3 scale{1.0f};
    glm::vec3 color{1.0f};
    int mat = tex::GRASS;
    float uv = 1.0f;
    float rough = 0.9f;
    float metal = 0.0f;
    float emissive = 0.0f;
};

struct Lamp {
    glm::vec3 pos{0.0f};
    glm::vec3 color{1.0f};
    float power = 1.0f;
    float seed = 0.0f;
    bool flicker = false;
};

struct MonsterSpot {
    int kind = 0;
    glm::vec3 pos{0.0f};
};

struct World {
    int map = MAP_BACKROOMS;
    uint32_t seed = 20261212u;
    std::string name = MAP_INFO[MAP_BACKROOMS].name;
    std::vector<Box> boxes;
    std::vector<Box> blockers;
    std::vector<Cylinder> cylinders;
    std::vector<Sphere> spheres;
    std::vector<Lamp> lamps;
    std::vector<glm::vec3> stars;
    glm::vec3 spawn{-22.0f, 1.70f, 0.0f};
    float spawnYaw = 0.0f;
    glm::vec3 exitPos{33.0f, 1.2f, 0.0f};
    float exitRadius = 1.7f;
    glm::vec3 doorPos{33.02f, 0.0f, 0.0f};
    float doorAxis = 0.0f;      // 0 = panels slide along z, 1 = along x
    float doorWidth = 2.96f;
    float doorHeight = 2.46f;
    glm::vec3 fogColor{0.33f, 0.29f, 0.19f};
    float fogDensity = 0.029f;
    float farPlane = 90.0f;
    float waterLevel = -0.16f;
    glm::vec4 waterBounds{12.0f, -7.0f, 26.0f, 7.0f};
    float roomsCeiling = 2.90f;
    float poolCeiling = 3.60f;
    bool hasWater = false;
    std::vector<glm::vec3> partSpots;
    std::vector<glm::vec3> batterySpots;
    std::vector<MonsterSpot> monsterSpots;

    float floorAt(float x, float z) const;
    bool waterAt(float x, float z) const;
    bool inPool(float x) const;
    glm::vec3 fogColorAt(float x) const;
    float fogDensityAt(float x) const;
};

namespace level {

inline uint32_t wrand(uint32_t& s) { s = s * 1664525u + 1013904223u; return s >> 8; }
inline float frand(uint32_t& s) { return (float)(wrand(s) & 0xFFFFFFu) / 16777215.0f; }

inline void add(World& w, glm::vec3 pos, glm::vec3 scale, int mat, glm::vec3 color,
                float uv = 1.0f, float rough = 0.9f, float metal = 0.0f,
                float emissive = 0.0f, bool collide = true) {
    Box b;
    b.pos = pos; b.scale = scale; b.color = color; b.mat = mat; b.uv = uv;
    b.rough = rough; b.metal = metal; b.emissive = emissive;
    b.collide = collide && emissive <= 0.0f;
    w.boxes.push_back(b);
}

// A box with a yaw, for furniture and small props.
inline void addRot(World& w, glm::vec3 pos, glm::vec3 scale, int mat, glm::vec3 color,
                   float rotY, float uv = 1.6f, float rough = 0.85f, float metal = 0.0f,
                   float emissive = 0.0f, bool collide = false) {
    add(w, pos, scale, mat, color, uv, rough, metal, emissive, collide);
    w.boxes.back().rotY = rotY;
}

inline void addCylinder(World& w, glm::vec3 pos, glm::vec3 scale, glm::vec3 rotation,
                        int mat, glm::vec3 color, float uv = 1.0f, float rough = 0.7f,
                        float metal = 0.0f, float emissive = 0.0f, bool collide = false) {
    Cylinder c;
    c.pos = pos;
    c.scale = scale;
    c.rotation = rotation;
    c.mat = mat;
    c.color = color;
    c.uv = uv;
    c.rough = rough;
    c.metal = metal;
    c.emissive = emissive;
    c.collide = collide;
    w.cylinders.push_back(c);
}

inline void addSphere(World& w, glm::vec3 pos, glm::vec3 scale, int mat, glm::vec3 color,
                      float uv = 1.0f, float rough = 0.9f, float metal = 0.0f,
                      float emissive = 0.0f) {
    Sphere s;
    s.pos = pos;
    s.scale = scale;
    s.mat = mat;
    s.color = color;
    s.uv = uv;
    s.rough = rough;
    s.metal = metal;
    s.emissive = emissive;
    w.spheres.push_back(s);
}

// A wall panel between two points; thickness goes into the perpendicular axis.
// Panels that reach the floor get a painted skirting board so the rooms read
// as finished architecture instead of untextured slabs.
inline void wallSeg(World& w, float x0, float z0, float x1, float z1, float y0, float y1,
                    int mat, glm::vec3 color, float uv = 1.0f, float rough = 0.86f) {
    if (y1 <= y0) return;
    glm::vec3 c((x0 + x1) * 0.5f, (y0 + y1) * 0.5f, (z0 + z1) * 0.5f);
    glm::vec3 s(std::max(std::fabs(x1 - x0), 0.14f), y1 - y0, std::max(std::fabs(z1 - z0), 0.14f));
    add(w, c, s, mat, color, uv, rough);
    if (y0 < 0.05f && y1 > 0.6f) {
        glm::vec3 trim(std::max(std::fabs(x1 - x0), 0.14f) + 0.035f, 0.155f,
                       std::max(std::fabs(z1 - z0), 0.14f) + 0.035f);
        add(w, {c.x, 0.078f, c.z}, trim, tex::WOOD,
            glm::vec3(0.72f, 0.68f, 0.57f), 1.8f, 0.55f, 0.0f, 0.0f, false);
    }
}

// A wall along z at a fixed x, with rectangular door openings.
inline void wallAlongZ(World& w, float x, float z0, float z1, float ceilY,
                       std::vector<float> doors, float doorW, float doorH,
                       int mat, glm::vec3 color, float uv = 1.0f, float rough = 0.86f) {
    std::sort(doors.begin(), doors.end());
    float cursor = z0;
    for (float d : doors) {
        float a = d - doorW * 0.5f;
        float b = d + doorW * 0.5f;
        if (a > cursor + 0.02f) wallSeg(w, x, cursor, x, a, 0.0f, ceilY, mat, color, uv, rough);
        // Lintel above the opening.
        if (doorH < ceilY) wallSeg(w, x, a, x, b, doorH, ceilY, mat, color, uv, rough);
        cursor = b;
    }
    if (cursor < z1 - 0.02f) wallSeg(w, x, cursor, x, z1, 0.0f, ceilY, mat, color, uv, rough);
    // Painted casings make every opening read as a real doorway.
    const glm::vec3 trim(0.78f, 0.73f, 0.61f);
    for (float d : doors) {
        if (doorW < 0.2f || doorH < 0.5f) break;
        float a = d - doorW * 0.5f;
        float b = d + doorW * 0.5f;
        add(w, {x, doorH * 0.5f, a}, {0.26f, doorH, 0.10f}, tex::WOOD, trim, 2.4f, 0.55f, 0.0f, 0.0f, false);
        add(w, {x, doorH * 0.5f, b}, {0.26f, doorH, 0.10f}, tex::WOOD, trim, 2.4f, 0.55f, 0.0f, 0.0f, false);
        add(w, {x, doorH + 0.05f, d}, {0.26f, 0.10f, doorW + 0.30f}, tex::WOOD, trim, 2.4f, 0.55f, 0.0f, 0.0f, false);
    }
}

// A wall along x at a fixed z.
inline void wallAlongX(World& w, float z, float x0, float x1, float ceilY,
                       std::vector<float> doors, float doorW, float doorH,
                       int mat, glm::vec3 color, float uv = 1.0f, float rough = 0.86f) {
    std::sort(doors.begin(), doors.end());
    float cursor = x0;
    for (float d : doors) {
        float a = d - doorW * 0.5f;
        float b = d + doorW * 0.5f;
        if (a > cursor + 0.02f) wallSeg(w, cursor, z, a, z, 0.0f, ceilY, mat, color, uv, rough);
        if (doorH < ceilY) wallSeg(w, a, z, b, z, doorH, ceilY, mat, color, uv, rough);
        cursor = b;
    }
    if (cursor < x1 - 0.02f) wallSeg(w, cursor, z, x1, z, 0.0f, ceilY, mat, color, uv, rough);
    const glm::vec3 trim(0.78f, 0.73f, 0.61f);
    for (float d : doors) {
        if (doorW < 0.2f || doorH < 0.5f) break;
        float a = d - doorW * 0.5f;
        float b = d + doorW * 0.5f;
        add(w, {a, doorH * 0.5f, z}, {0.10f, doorH, 0.26f}, tex::WOOD, trim, 2.4f, 0.55f, 0.0f, 0.0f, false);
        add(w, {b, doorH * 0.5f, z}, {0.10f, doorH, 0.26f}, tex::WOOD, trim, 2.4f, 0.55f, 0.0f, 0.0f, false);
        add(w, {d, doorH + 0.05f, z}, {doorW + 0.30f, 0.10f, 0.26f}, tex::WOOD, trim, 2.4f, 0.55f, 0.0f, 0.0f, false);
    }
}

inline void ceilingPanel(World& w, glm::vec3 pos, glm::vec2 size, glm::vec3 color, float strength) {
    // Housing sits just below the slab; the diffuser glows.
    add(w, pos + glm::vec3(0.0f, 0.06f, 0.0f), glm::vec3(size.x, 0.10f, size.y),
        tex::METAL, glm::vec3(0.62f), 1.6f, 0.55f, 0.35f, 0.0f, false);
    add(w, pos, glm::vec3(size.x * 0.94f, 0.04f, size.y * 0.94f),
        tex::TILE, color, 2.0f, 0.55f, 0.0f, strength, false);
}

} // namespace level

// ------------------------------------------------------------ level build --
inline World buildCombinedWorld() {
    using namespace level;
    World w;
    uint32_t rng = 20261212u;

    const glm::vec3 wallCol(1.0f, 0.99f, 0.94f);
    const glm::vec3 poolWallCol(0.96f, 1.0f, 1.0f);

    // ---- Floors -----------------------------------------------------------
    add(w, {-9.0f, -0.12f, 0.0f}, {30.0f, 0.24f, 30.0f}, tex::CARPET,
        glm::vec3(1.0f), 0.42f, 0.95f, 0.0f, 0.0f, false);

    // Pool rooms floor is split around the two basins.
    auto poolFloor = [&](float x0, float x1, float z0, float z1) {
        add(w, {(x0 + x1) * 0.5f, -0.12f, (z0 + z1) * 0.5f},
            {x1 - x0, 0.24f, z1 - z0}, tex::TILE, glm::vec3(1.0f), 0.65f, 0.34f,
            0.0f, 0.0f, false);
    };
    poolFloor(6.0f, 12.0f, -15.0f, 15.0f);
    poolFloor(26.0f, 26.4f, -15.0f, 15.0f);
    poolFloor(26.4f, 28.0f, -15.0f, -0.9f);
    poolFloor(26.4f, 28.0f, 0.9f, 15.0f);
    poolFloor(28.0f, 33.0f, -15.0f, -5.0f);
    poolFloor(28.0f, 33.0f, 5.0f, 15.0f);
    poolFloor(31.5f, 33.0f, -5.0f, 5.0f);
    poolFloor(12.0f, 26.0f, -15.0f, -7.0f);
    poolFloor(12.0f, 26.0f, 7.0f, 15.0f);
    poolFloor(6.0f, 13.0f, 15.0f, 45.0f);
    poolFloor(26.0f, 33.0f, 15.0f, 45.0f);
    poolFloor(13.0f, 14.6f, 15.0f, 45.0f);
    poolFloor(24.4f, 26.0f, 15.0f, 45.0f);
    poolFloor(14.6f, 24.4f, 15.0f, 24.0f);
    poolFloor(14.6f, 24.4f, 39.0f, 45.0f);
    poolFloor(6.0f, 33.0f, 45.0f, 75.0f);

    add(w, {13.5f, -0.60f, 0.0f}, {3.0f, 0.20f, 14.2f}, tex::POOLTILE,
        glm::vec3(1.0f), 0.65f, 0.28f, 0.0f, 0.0f, false);
    add(w, {20.5f, -1.10f, 0.0f}, {11.0f, 0.20f, 14.2f}, tex::POOLTILE,
        glm::vec3(1.0f), 0.65f, 0.28f, 0.0f, 0.0f, false);
    add(w, {25.25f, -0.75f, 0.0f}, {0.50f, 0.50f, 1.80f}, tex::TILE,
        glm::vec3(0.96f, 0.99f, 0.99f), 1.0f, 0.34f);
    add(w, {25.75f, -0.25f, 0.0f}, {0.50f, 0.50f, 1.80f}, tex::TILE,
        glm::vec3(0.96f, 0.99f, 0.99f), 1.0f, 0.34f);
    add(w, {15.08f, -0.75f, 0.0f}, {0.16f, 0.50f, 14.0f}, tex::POOLTILE,
        glm::vec3(1.0f), 0.65f, 0.28f, 0.0f, 0.0f, false);
    add(w, {11.92f, -0.25f, 0.0f}, {0.20f, 0.50f, 14.0f}, tex::POOLTILE,
        glm::vec3(1.0f), 0.65f, 0.28f, 0.0f, 0.0f, false);
    add(w, {26.08f, -0.50f, 0.0f}, {0.20f, 1.00f, 14.0f}, tex::POOLTILE,
        glm::vec3(1.0f), 0.65f, 0.28f, 0.0f, 0.0f, false);
    add(w, {19.0f, -0.50f, -7.08f}, {14.0f, 1.00f, 0.20f}, tex::POOLTILE,
        glm::vec3(1.0f), 0.65f, 0.28f, 0.0f, 0.0f, false);
    add(w, {19.0f, -0.50f, 7.08f}, {14.0f, 1.00f, 0.20f}, tex::POOLTILE,
        glm::vec3(1.0f), 0.65f, 0.28f, 0.0f, 0.0f, false);

    // Deep basin behind the railing (visual only, not reachable).
    add(w, {29.75f, -2.00f, 0.0f}, {3.7f, 0.20f, 10.2f}, tex::POOLTILE,
        glm::vec3(1.0f), 1.35f, 0.28f, 0.0f, 0.0f, false);
    add(w, {27.92f, -0.95f, -3.0f}, {0.22f, 1.90f, 4.0f}, tex::POOLTILE, glm::vec3(1.0f), 1.35f, 0.28f, 0.0f, 0.0f, false);
    add(w, {27.92f, -0.95f, 3.0f}, {0.22f, 1.90f, 4.0f}, tex::POOLTILE, glm::vec3(1.0f), 1.35f, 0.28f, 0.0f, 0.0f, false);
    add(w, {31.58f, -0.95f, 0.0f}, {0.22f, 1.90f, 10.0f}, tex::POOLTILE, glm::vec3(1.0f), 1.35f, 0.28f, 0.0f, 0.0f, false);
    add(w, {29.75f, -0.95f, -5.08f}, {3.6f, 1.90f, 0.22f}, tex::POOLTILE, glm::vec3(1.0f), 1.35f, 0.28f, 0.0f, 0.0f, false);
    add(w, {29.75f, -0.95f, 5.08f}, {3.6f, 1.90f, 0.22f}, tex::POOLTILE, glm::vec3(1.0f), 1.35f, 0.28f, 0.0f, 0.0f, false);
    // Raised coping keeps the deep basin out of reach; it is scenery, not a wade pool.
    add(w, {29.75f, 0.35f, -5.24f}, {4.1f, 0.70f, 0.30f}, tex::TILE, glm::vec3(0.96f, 0.99f, 0.99f), 1.35f, 0.34f);
    add(w, {29.75f, 0.35f, 5.24f}, {4.1f, 0.70f, 0.30f}, tex::TILE, glm::vec3(0.96f, 0.99f, 0.99f), 1.35f, 0.34f);
    add(w, {27.80f, 0.35f, -3.0f}, {0.30f, 0.70f, 4.0f}, tex::TILE, glm::vec3(0.96f, 0.99f, 0.99f), 1.35f, 0.34f);
    add(w, {27.80f, 0.35f, 3.0f}, {0.30f, 0.70f, 4.0f}, tex::TILE, glm::vec3(0.96f, 0.99f, 0.99f), 1.35f, 0.34f);
    add(w, {31.70f, 0.35f, 0.0f}, {0.30f, 0.70f, 10.5f}, tex::TILE, glm::vec3(0.96f, 0.99f, 0.99f), 1.35f, 0.34f);

    add(w, {26.75f, -0.375f, 0.0f}, {0.70f, 0.25f, 1.80f}, tex::TILE, glm::vec3(0.96f, 0.99f, 0.99f), 1.0f, 0.34f);
    add(w, {27.25f, -0.875f, 0.0f}, {0.60f, 0.25f, 1.80f}, tex::TILE, glm::vec3(0.96f, 0.99f, 0.99f), 1.0f, 0.34f);
    add(w, {27.75f, -1.375f, 0.0f}, {0.60f, 0.25f, 1.80f}, tex::TILE, glm::vec3(0.96f, 0.99f, 0.99f), 1.0f, 0.34f);

    // Water surfaces.
    Box water;
    water.pos = {19.0f, w.waterLevel, 0.0f};
    water.scale = {14.0f, 0.03f, 14.0f};
    water.mat = tex::POOLTILE;
    water.water = true;
    water.collide = false;
    w.boxes.push_back(water);

    Box deepWater;
    deepWater.pos = {29.75f, w.waterLevel, 0.0f};
    deepWater.scale = {3.5f, 0.03f, 9.8f};
    deepWater.water = true;
    deepWater.collide = false;
    w.boxes.push_back(deepWater);

    for (int i = 0; i < 3; ++i) {
        float z = -4.8f + i * 4.8f;
        add(w, {12.10f, -0.25f, z}, {0.045f, 0.24f, 0.72f}, tex::POOLTILE,
            glm::vec3(0.42f, 0.78f, 0.88f), 2.0f, 0.25f, 0.15f, 1.8f, false);
        add(w, {25.90f, -0.78f, z}, {0.045f, 0.24f, 0.72f}, tex::POOLTILE,
            glm::vec3(0.42f, 0.78f, 0.88f), 2.0f, 0.25f, 0.15f, 1.8f, false);
        Lamp light;
        light.pos = {12.35f, -0.20f, z};
        light.color = {0.22f, 0.68f, 0.92f};
        light.power = 1.25f;
        light.seed = 13.0f + i * 2.4f;
        light.flicker = false;
        w.lamps.push_back(light);
        light.pos = {25.65f, -0.72f, z};
        light.seed += 5.0f;
        w.lamps.push_back(light);
    }

    for (int i = 0; i < 12; ++i) {
        float x = 13.4f + (i % 6) * 2.0f;
        float z = (i / 6 == 0) ? -6.45f : 6.45f;
        level::add(w, {x, -0.986f, z}, {1.25f, 0.010f, 0.30f}, tex::MOLD,
                   glm::vec3(0.76f, 0.91f, 0.88f), 0.85f, 0.34f, 0.0f, 0.0f, false);
    }
    for (int i = 0; i < 6; ++i) {
        float x = 14.0f + i * 1.9f;
        level::add(w, {x, 0.018f, 20.0f}, {1.35f, 0.012f, 0.72f}, tex::RUBBER,
                   glm::vec3(0.90f), 1.15f, 0.90f, 0.0f, 0.0f, false);
    }
    for (int i = 0; i < 10; ++i) {
        float x = 13.2f + (i % 5) * 2.55f;
        float z = (i / 5 == 0) ? 25.18f : 36.82f;
        level::add(w, {x, -0.70f, z}, {0.95f, 0.018f, 0.28f}, tex::MOLD,
                   glm::vec3(0.82f, 0.94f, 0.92f), 1.0f, 0.30f, 0.0f, 0.0f, false);
    }

    for (int i = 0; i < 5; ++i) {
        float x = 16.0f + i * 1.9f;
        add(w, {x, -0.985f, -6.35f}, {0.72f, 0.018f, 0.10f}, tex::METAL,
            glm::vec3(0.25f, 0.31f, 0.32f), 2.0f, 0.55f, 0.72f, 0.0f, false);
        add(w, {x, -0.985f, 6.35f}, {0.72f, 0.018f, 0.10f}, tex::METAL,
            glm::vec3(0.25f, 0.31f, 0.32f), 2.0f, 0.55f, 0.72f, 0.0f, false);
    }

    // ---- Ceilings ---------------------------------------------------------
    add(w, {-9.0f, w.roomsCeiling + 0.10f, 0.0f}, {30.0f, 0.20f, 30.0f}, tex::CEILING,
        glm::vec3(1.0f), 1.0f / 0.60f, 0.92f, 0.0f, 0.0f, false);
    add(w, {19.5f, w.poolCeiling + 0.10f, 0.0f}, {27.0f, 0.20f, 30.0f}, tex::TILE,
        glm::vec3(0.94f, 0.97f, 0.97f), 1.0f / 0.60f, 0.55f, 0.0f, 0.0f, false);
    add(w, {19.5f, w.poolCeiling + 0.10f, 30.0f}, {27.0f, 0.20f, 30.0f}, tex::TILE,
        glm::vec3(0.94f, 0.97f, 0.97f), 1.0f / 0.60f, 0.55f, 0.0f, 0.0f, false);
    add(w, {19.5f, w.poolCeiling + 0.10f, 60.0f}, {27.0f, 0.20f, 30.0f}, tex::TILE,
        glm::vec3(0.87f, 0.92f, 0.93f), 1.0f / 0.60f, 0.66f, 0.0f, 0.0f, false);

    // ---- Rooms zone walls -------------------------------------------------
    const float CEIL = w.roomsCeiling;
    std::vector<float> none;

    // Outer shell.
    wallAlongZ(w, -24.0f, -15.0f, 15.0f, CEIL, {}, 3.4f, 2.40f, tex::WALLPAPER, wallCol, 1.0f / 2.2f);
    wallAlongX(w, -15.0f, -24.0f, 6.0f, CEIL, none, 0.0f, 0.0f, tex::WALLPAPER, wallCol, 1.0f / 2.2f);
    wallAlongX(w, 15.0f, -24.0f, 6.0f, CEIL, none, 0.0f, 0.0f, tex::WALLPAPER, wallCol, 1.0f / 2.2f);

    const float XS[5] = {-24.0f, -16.5f, -9.0f, -1.5f, 6.0f};
    const float ZS[5] = {-15.0f, -7.5f, 0.0f, 7.5f, 15.0f};

    // Cross walls with doorways lined up on the central hall, so there are long
    // sightlines straight through several openings.
    for (int i = 1; i <= 3; ++i) {
        std::vector<float> doors = {0.0f, -11.0f + (frand(rng) - 0.5f) * 1.6f, 11.0f + (frand(rng) - 0.5f) * 1.6f};
        wallAlongZ(w, XS[i], -15.0f, 15.0f, CEIL, doors, 2.3f, 2.35f,
                   tex::WALLPAPER, wallCol, 1.0f / 2.2f);
    }

    // Side partitions with doorways; the middle band stays open as a wide hall.
    for (int j = 1; j <= 3; j += 2) {
        std::vector<float> doors;
        for (int i = 0; i < 4; ++i) {
            float cellMid = (XS[i] + XS[i + 1]) * 0.5f;
            doors.push_back(cellMid + (frand(rng) - 0.5f) * 2.2f);
        }
        wallAlongX(w, ZS[j], -24.0f, 6.0f, CEIL, doors, 2.2f, 2.35f,
                   tex::WALLPAPER, wallCol, 1.0f / 2.2f);
    }

    // A couple of stub walls so sightlines break up inside cells.
    wallSeg(w, -20.0f, -6.0f, -20.0f, -2.0f, 0.0f, CEIL, tex::WALLPAPER, wallCol, 1.0f / 2.2f);
    wallSeg(w, -5.0f, 2.0f, -5.0f, 6.5f, 0.0f, CEIL, tex::WALLPAPER, wallCol, 1.0f / 2.2f);
    wallSeg(w, -13.0f, 9.0f, -9.0f, 9.0f, 0.0f, CEIL, tex::WALLPAPER, wallCol, 1.0f / 2.2f);

    // Door frames around the biggest openings.
    auto doorFrameZ = [&](float x, float z, float width, float height) {
        add(w, {x, height * 0.5f, z - width * 0.5f}, {0.22f, height + 0.08f, 0.10f}, tex::METAL,
            glm::vec3(0.72f, 0.68f, 0.55f), 2.2f, 0.5f, 0.25f, 0.0f, true);
        add(w, {x, height * 0.5f, z + width * 0.5f}, {0.22f, height + 0.08f, 0.10f}, tex::METAL,
            glm::vec3(0.72f, 0.68f, 0.55f), 2.2f, 0.5f, 0.25f, 0.0f, true);
    };
    doorFrameZ(-9.0f, 3.75f, 2.3f, 2.35f);

    // ---- Pool rooms walls -------------------------------------------------
    const float PCEIL = w.poolCeiling;
    // Divider between the two zones, with one wide doorway.
    wallAlongZ(w, 6.0f, -15.0f, 15.0f, PCEIL, {}, 3.6f, 2.55f,
               tex::TILE, poolWallCol, 1.0f / 2.4f, 0.42f);
    wallAlongZ(w, 33.0f, -15.0f, 15.0f, PCEIL, {}, 3.0f, 2.45f, tex::TILE, poolWallCol, 1.0f / 2.4f, 0.42f);
    wallAlongX(w, -15.0f, 6.0f, 33.0f, PCEIL, none, 0.0f, 0.0f, tex::TILE, poolWallCol, 1.0f / 2.4f, 0.42f);
    wallAlongX(w, 15.0f, 6.0f, 33.0f, PCEIL, {19.5f}, 4.0f, 2.55f, tex::TILE, poolWallCol, 1.0f / 2.4f, 0.42f);
    wallAlongZ(w, 6.0f, 15.0f, 75.0f, PCEIL, none, 0.0f, 0.0f, tex::TILE, poolWallCol, 1.0f / 2.4f, 0.42f);
    wallAlongZ(w, 33.0f, 15.0f, 75.0f, PCEIL, none, 0.0f, 0.0f, tex::TILE, poolWallCol, 1.0f / 2.4f, 0.42f);
    wallAlongX(w, 45.0f, 6.0f, 33.0f, PCEIL, {19.5f}, 4.4f, 2.55f, tex::TILE, poolWallCol, 1.0f / 2.4f, 0.42f);
    wallAlongX(w, 75.0f, 6.0f, 33.0f, PCEIL, none, 0.0f, 0.0f, tex::TILE, poolWallCol, 1.0f / 2.4f, 0.42f);

    add(w, {19.5f, -1.10f, 31.0f}, {13.0f, 0.20f, 12.0f}, tex::POOLTILE,
        glm::vec3(1.0f), 0.65f, 0.28f, 0.0f, 0.0f, false);
    Box annexWater;
    annexWater.pos = {19.5f, w.waterLevel, 31.0f};
    annexWater.scale = {13.0f, 0.03f, 12.0f};
    annexWater.mat = tex::POOLTILE;
    annexWater.water = true;
    annexWater.collide = false;
    w.boxes.push_back(annexWater);

    for (int i = 0; i < 6; ++i) {
        float x = 8.2f + i * 4.4f;
        ceilingPanel(w, {x, PCEIL - 0.12f, 20.5f}, {1.9f, 1.9f}, glm::vec3(0.91f, 0.97f, 1.0f), 1.00f);
        Lamp lamp;
        lamp.pos = {x, PCEIL - 0.26f, 20.5f};
        lamp.color = {0.72f, 0.88f, 1.0f};
        lamp.power = 4.0f;
        lamp.seed = 20.0f + i * 1.7f;
        lamp.flicker = i == 2 || i == 5;
        w.lamps.push_back(lamp);
        ceilingPanel(w, {x, PCEIL - 0.12f, 39.5f}, {1.9f, 1.9f}, glm::vec3(0.91f, 0.97f, 1.0f), 0.92f);
        lamp.pos.z = 39.5f;
        lamp.power = 3.6f;
        lamp.seed += 5.0f;
        lamp.flicker = i == 1 || i == 4;
        w.lamps.push_back(lamp);
    }

    for (int i = 0; i < 3; ++i) {
        float z = 17.0f + i * 12.5f;
        float x = 29.7f;
        level::add(w, {x, 0.96f, z}, {1.75f, 1.92f, 0.72f}, tex::METAL,
                   glm::vec3(0.42f, 0.49f, 0.51f), 2.4f, 0.55f, 0.0f, 0.0f, true);
        level::add(w, {x, 0.96f, z - 0.38f}, {1.28f, 1.48f, 0.05f}, tex::GLASS,
                   glm::vec3(0.58f, 0.70f, 0.74f), 2.4f, 0.16f, 0.18f, 0.0f, false);
        for (int gauge = 0; gauge < 2; ++gauge) {
            float gx = x - 0.42f + gauge * 0.84f;
            level::add(w, {gx, 1.48f, z - 0.42f}, {0.18f, 0.18f, 0.035f}, tex::METAL,
                       glm::vec3(0.76f, 0.80f, 0.80f), 2.0f, 0.35f, 0.12f, 0.0f, false);
            glm::vec3 indicator = gauge == 0 ? glm::vec3(0.20f, 0.82f, 0.46f)
                                                   : glm::vec3(0.95f, 0.54f, 0.14f);
            level::addSphere(w, {gx, 1.50f, z - 0.48f}, {0.11f, 0.11f, 0.07f},
                             tex::METAL, indicator, 2.0f, 0.18f, 0.12f, 0.95f);
            Lamp status;
            status.pos = {gx, 1.50f, z - 0.56f};
            status.color = indicator;
            status.power = 0.48f;
            status.seed = z + gauge;
            status.flicker = gauge == 1 && i == 2;
            w.lamps.push_back(status);
        }
        for (int pipe = 0; pipe < 2; ++pipe) {
            float px = x - 0.48f + pipe * 0.96f;
            level::add(w, {px, 2.28f, z + 0.38f}, {0.12f, 0.16f, 1.65f}, tex::METAL,
                       glm::vec3(0.58f, 0.64f, 0.66f), 2.6f, 0.62f, 0.0f, 0.0f, false);
        }
    }

    for (int i = 0; i < 4; ++i) {
        float x = 8.5f + i * 8.0f;
        add(w, {x, PCEIL * 0.5f, 17.2f}, {0.48f, PCEIL, 0.48f}, tex::TILE,
            glm::vec3(0.94f, 0.98f, 0.99f), 1.0f / 2.4f, 0.42f);
        add(w, {x, PCEIL * 0.5f, 42.8f}, {0.48f, PCEIL, 0.48f}, tex::TILE,
            glm::vec3(0.94f, 0.98f, 0.99f), 1.0f / 2.4f, 0.42f);
    }

    add(w, {19.5f, 0.04f, 24.65f}, {13.0f, 0.08f, 0.30f}, tex::TILE,
        glm::vec3(0.91f, 0.96f, 0.97f), 0.9f, 0.30f);
    add(w, {19.5f, 0.04f, 37.35f}, {13.0f, 0.08f, 0.30f}, tex::TILE,
        glm::vec3(0.91f, 0.96f, 0.97f), 0.9f, 0.30f);

    for (int i = 0; i < 3; ++i) {
        float z = 24.25f + i * 0.50f;
        float top = -0.25f - i * 0.25f;
        add(w, {19.5f, top - 0.125f, z}, {9.8f, 0.25f, 0.50f}, tex::TILE,
            glm::vec3(0.94f, 0.98f, 0.99f), 0.85f, 0.28f);
    }

    for (int i = 0; i < 4; ++i) {
        float z = 37.25f + i * 0.50f;
        float top = -0.75f + i * 0.25f;
        add(w, {19.5f, top - 0.125f, z}, {9.8f, 0.25f, 0.50f}, tex::TILE,
            glm::vec3(0.94f, 0.98f, 0.99f), 0.85f, 0.28f);
    }

    for (int side = 0; side < 2; ++side) {
        float x = side == 0 ? 12.2f : 26.8f;
        add(w, {x, 1.52f, 31.0f}, {0.12f, 0.20f, 1.40f}, tex::METAL,
            glm::vec3(0.75f, 0.82f, 0.84f), 2.6f, 0.65f, 0.8f, 0.0f, false);
        for (int rung = 0; rung < 5; ++rung) {
            add(w, {x, 0.10f + rung * 0.30f, 31.0f}, {0.16f, 0.045f, 0.90f}, tex::METAL,
                glm::vec3(0.78f, 0.84f, 0.85f), 2.6f, 0.68f, 0.0f, 0.0f, false);
        }
    }

    for (int i = 0; i < 4; ++i) {
        float z = 27.0f + i * 2.5f;
        add(w, {19.5f, -0.96f, z}, {10.8f, 0.025f, 0.035f}, tex::METAL,
            glm::vec3(0.24f, 0.30f, 0.31f), 2.0f, 0.55f, 0.68f, 0.0f, false);
    }

    for (int side = 0; side < 2; ++side) {
        float x = side == 0 ? 13.02f : 25.98f;
        add(w, {x, -0.48f, 31.0f}, {0.08f, 0.48f, 11.2f}, tex::POOLTILE,
            glm::vec3(0.54f, 0.67f, 0.70f), 1.0f, 0.22f, 0.16f, 0.0f, false);
        for (int i = 0; i < 3; ++i) {
            float z = 27.5f + i * 3.5f;
            add(w, {x + (side == 0 ? 0.07f : -0.07f), -0.34f, z},
                {0.035f, 0.24f, 0.66f}, tex::METAL,
                glm::vec3(0.46f, 0.82f, 0.92f), 2.0f, 0.30f, 0.18f, 0.0f, false);
            level::addSphere(w, {x + (side == 0 ? 0.16f : -0.16f), -0.28f, z},
                             {0.22f, 0.22f, 0.22f}, tex::GLASS,
                             glm::vec3(0.28f, 0.74f, 0.92f), 1.0f, 0.14f, 0.12f, 0.92f);
            Lamp light;
            light.pos = {x + (side == 0 ? 0.26f : -0.26f), -0.24f, z};
            light.color = {0.25f, 0.72f, 0.98f};
            light.power = 1.05f;
            light.seed = 60.0f + side * 9.0f + i;
            light.flicker = false;
            w.lamps.push_back(light);
        }
    }

    for (int i = 0; i < 8; ++i) {
        float x = 7.8f + i * 3.3f;
        add(w, {x, PCEIL - 0.34f, 30.0f}, {0.12f, 0.22f, 26.0f}, tex::METAL,
            glm::vec3(0.48f, 0.54f, 0.56f), 2.4f, 0.52f, 0.0f, 0.0f, false);
        add(w, {x, PCEIL - 0.34f, 30.0f}, {0.20f, 0.10f, 0.20f}, tex::METAL,
            glm::vec3(0.38f, 0.42f, 0.44f), 2.6f, 0.55f, 0.0f, 0.0f, false);
    }

    for (int i = 0; i < 6; ++i) {
        float z = 18.0f + i * 4.8f;
        add(w, {8.5f, 1.10f, z}, {0.12f, 2.20f, 0.12f}, tex::METAL,
            glm::vec3(0.66f, 0.72f, 0.73f), 2.4f, 0.48f, 0.0f, 0.0f, false);
        add(w, {30.5f, 1.10f, z}, {0.12f, 2.20f, 0.12f}, tex::METAL,
            glm::vec3(0.66f, 0.72f, 0.73f), 2.4f, 0.48f, 0.0f, 0.0f, false);
    }

    for (int i = 0; i < 5; ++i) {
        float x = 14.0f + i * 2.5f;
        add(w, {x, 0.014f, 22.0f + (i % 2) * 1.0f}, {1.20f, 0.008f, 0.42f}, tex::TILE,
            glm::vec3(0.30f, 0.38f, 0.40f), 0.5f, 0.05f, 0.0f, 0.0f, false);
    }

    for (int i = 0; i < 4; ++i) {
        float z = 49.0f + i * 7.8f;
        float x = (i % 2 == 0) ? 10.0f : 29.0f;
        add(w, {x, 2.42f, z}, {0.42f, 0.34f, 0.42f}, tex::METAL,
            glm::vec3(0.40f, 0.46f, 0.48f), 1.8f, 0.62f, 0.52f, 0.0f, false);
        add(w, {x, 2.20f, z}, {0.12f, 0.13f, 4.8f}, tex::METAL,
            glm::vec3(0.35f, 0.40f, 0.42f), 2.0f, 0.6f, 0.65f, 0.0f, false);
    }

    for (int i = 0; i < 5; ++i) {
        float x = 9.0f + i * 5.25f;
        ceilingPanel(w, {x, PCEIL - 0.12f, 51.0f}, {1.55f, 1.55f},
                     glm::vec3(0.78f, 0.87f, 0.90f), 0.62f);
        Lamp l;
        l.pos = {x, PCEIL - 0.28f, 51.0f};
        l.color = {0.56f, 0.73f, 0.82f};
        l.power = 2.1f;
        l.seed = 70.0f + i * 1.9f;
        l.flicker = i == 1 || i == 4;
        w.lamps.push_back(l);
        ceilingPanel(w, {x, PCEIL - 0.12f, 68.0f}, {1.55f, 1.55f},
                     glm::vec3(0.78f, 0.87f, 0.90f), 0.48f);
        l.pos.z = 68.0f;
        l.power = 1.7f;
        l.seed += 8.0f;
        l.flicker = i == 2;
        w.lamps.push_back(l);
    }

    for (int side = 0; side < 2; ++side) {
        float x = side == 0 ? 7.05f : 31.95f;
        for (int pipe = 0; pipe < 3; ++pipe) {
            float y = 2.25f - pipe * 0.30f;
            float px = x + (pipe - 1) * 0.24f;
            level::addCylinder(w, {px, y, 60.0f}, {0.065f, 29.0f, 0.065f},
                               {1.5707963f, 0.0f, 0.0f}, tex::METAL,
                               glm::vec3(0.48f, 0.54f, 0.56f), 2.4f, 0.56f, 0.66f);
            for (int joint = 0; joint < 5; ++joint) {
                float z = 47.0f + joint * 6.0f;
                level::addCylinder(w, {px, y, z}, {0.09f, 0.10f, 0.09f},
                                   {1.5707963f, 0.0f, 0.0f}, tex::METAL,
                                   glm::vec3(0.30f, 0.34f, 0.35f), 2.6f, 0.62f, 0.7f);
            }
        }
    }

    for (int i = 0; i < 3; ++i) {
        float z = 53.0f + i * 8.0f;
        float x = (i % 2 == 0) ? 7.20f : 32.80f;
        add(w, {x, 1.20f, z}, {0.12f, 2.10f, 0.12f}, tex::METAL,
            glm::vec3(0.34f, 0.40f, 0.42f), 2.2f, 0.62f, 0.58f, 0.0f, false);
        add(w, {x + (i % 2 == 0 ? 0.10f : -0.10f), 1.10f, z},
            {0.06f, 1.45f, 1.05f}, tex::METAL,
            glm::vec3(0.43f, 0.48f, 0.49f), 2.4f, 0.48f, 0.42f, 0.0f, false);
        for (int vent = 0; vent < 5; ++vent) {
            add(w, {x + (i % 2 == 0 ? 0.15f : -0.15f), 0.62f + vent * 0.22f, z},
                {0.045f, 0.035f, 0.80f}, tex::METAL,
                glm::vec3(0.18f, 0.21f, 0.22f), 2.6f, 0.55f, 0.35f, 0.0f, false);
        }
    }

    for (int i = 0; i < 8; ++i) {
        float x = 10.0f + (i % 4) * 6.3f;
        float z = 47.6f + (i / 4) * 21.0f;
        addRot(w, {x, 0.014f, z}, {2.0f, 0.010f, 0.72f}, tex::RUBBER,
               glm::vec3(0.90f), 0.0f, 1.2f, 0.92f, 0.0f, 0.0f, false);
        add(w, {x + 1.0f, 0.018f, z + 0.42f}, {0.56f, 0.012f, 0.20f}, tex::MOLD,
            glm::vec3(0.78f, 0.88f, 0.78f), 0.8f, 0.98f, 0.0f, 0.0f, false);
    }

    for (int i = 0; i < 4; ++i) {
        float x = 10.0f + i * 6.3f;
        add(w, {x, 0.014f, 74.35f}, {0.88f, 0.010f, 0.16f}, tex::METAL,
            glm::vec3(0.32f, 0.36f, 0.36f), 2.4f, 0.55f, 0.7f, 0.0f, false);
    }

    w.partSpots = {
        {8.6f, 0.30f, -12.4f}, {10.2f, 0.30f, 12.6f}, {14.0f, 0.30f, -12.8f},
        {24.0f, 0.30f, 12.8f}, {30.6f, 0.30f, -12.6f}, {31.0f, 0.30f, 12.4f},
        {19.5f, 0.30f, 21.5f}, {23.5f, -0.70f, 34.5f}
    };
    w.batterySpots = {
        {8.4f, 0.28f, -9.2f}, {27.2f, 0.28f, 9.4f}, {13.2f, 0.0f, 0.0f},
        {10.0f, 0.28f, 40.0f}
    };
    w.monsterSpots = {
        {0, {10.0f, 0.0f, -10.0f}}, {1, {24.0f, 0.0f, 10.0f}},
        {0, {30.0f, 0.0f, -12.0f}}, {1, {9.0f, 0.0f, 12.0f}},
        {1, {22.0f, -1.0f, 33.0f}},
        {0, {15.0f, 0.0f, 63.0f}}
    };

    // Exit vestibule beyond the east wall; the way out.
    add(w, {34.4f, -0.12f, 0.0f}, {2.8f, 0.24f, 3.8f}, tex::TILE, glm::vec3(1.0f), 1.35f, 0.34f, 0.0f, 0.0f, false);
    add(w, {34.4f, PCEIL + 0.10f, 0.0f}, {2.8f, 0.20f, 3.8f}, tex::TILE,
        glm::vec3(0.94f, 0.97f, 0.97f), 1.0f / 0.60f, 0.55f, 0.0f, 0.0f, false);
    add(w, {34.35f, PCEIL * 0.5f, -1.9f}, {2.9f, PCEIL, 0.18f}, tex::TILE, poolWallCol, 1.0f / 2.4f, 0.42f);
    add(w, {34.35f, PCEIL * 0.5f, 1.9f}, {2.9f, PCEIL, 0.18f}, tex::TILE, poolWallCol, 1.0f / 2.4f, 0.42f);
    add(w, {35.75f, PCEIL * 0.5f, 0.0f}, {0.20f, PCEIL, 3.8f}, tex::TILE, poolWallCol, 1.0f / 2.4f, 0.42f);
    // White metal door frame.
    add(w, {32.95f, 1.24f, -1.58f}, {0.26f, 2.48f, 0.12f}, tex::METAL, glm::vec3(0.95f), 2.0f, 0.32f, 0.5f);
    add(w, {32.95f, 1.24f, 1.58f}, {0.26f, 2.48f, 0.12f}, tex::METAL, glm::vec3(0.95f), 2.0f, 0.32f, 0.5f);
    add(w, {32.95f, 2.47f, 0.0f}, {0.26f, 0.12f, 3.24f}, tex::METAL, glm::vec3(0.95f), 2.0f, 0.32f, 0.5f, 0.0f, false);

    // Doorway trim between the halls.
    add(w, {6.0f, 2.62f, 0.0f}, {0.34f, 0.14f, 3.6f}, tex::METAL, glm::vec3(0.9f), 2.0f, 0.35f, 0.4f, 0.0f, false);
    add(w, {6.0f, 1.28f, -1.8f}, {0.30f, 2.60f, 0.10f}, tex::METAL, glm::vec3(0.9f), 2.0f, 0.35f, 0.4f, 0.0f, true);
    add(w, {6.0f, 1.28f, 1.8f}, {0.30f, 2.60f, 0.10f}, tex::METAL, glm::vec3(0.9f), 2.0f, 0.35f, 0.4f, 0.0f, true);

    // Columns.
    const glm::vec2 cols[4] = {{13.5f, -12.0f}, {24.5f, -12.0f}, {13.5f, 12.0f}, {24.5f, 12.0f}};
    for (auto& c : cols) {
        addCylinder(w, {c.x, PCEIL * 0.5f, c.y}, {0.75f, PCEIL, 0.75f}, glm::vec3(0.0f),
                    tex::TILE, glm::vec3(0.96f, 0.99f, 0.99f), 1.0f / 2.4f, 0.4f, 0.0f, 0.0f, true);
        add(w, {c.x, 0.06f, c.y}, {0.92f, 0.12f, 0.92f}, tex::TILE,
            glm::vec3(0.9f, 0.95f, 0.95f), 1.0f / 2.4f, 0.35f);
    }

    for (int i = 0; i <= 4; ++i) {
        if (i == 2) continue;
        float z = -4.6f + i * 2.3f;
        addCylinder(w, {27.55f, 0.55f, z}, {0.07f, 1.10f, 0.07f}, glm::vec3(0.0f),
                    tex::METAL, glm::vec3(0.92f, 0.94f, 0.95f), 3.0f, 0.25f, 0.85f, 0.0f, true);
    }
    addCylinder(w, {27.55f, 1.06f, -2.9f}, {0.07f, 3.7f, 0.07f}, {1.5707963f, 0.0f, 0.0f},
                tex::METAL, glm::vec3(0.92f, 0.94f, 0.95f), 3.0f, 0.25f, 0.85f, 0.0f, true);
    addCylinder(w, {27.55f, 1.06f, 2.9f}, {0.07f, 3.7f, 0.07f}, {1.5707963f, 0.0f, 0.0f},
                tex::METAL, glm::vec3(0.92f, 0.94f, 0.95f), 3.0f, 0.25f, 0.85f, 0.0f, true);

    for (int i = 0; i < 2; ++i) {
        float z = -3.4f + i * 0.62f;
        addCylinder(w, {11.55f, 0.30f, z}, {0.06f, 1.20f, 0.06f}, glm::vec3(0.0f),
                    tex::METAL, glm::vec3(0.9f), 3.0f, 0.22f, 0.9f, 0.0f, true);
    }
    for (int i = 0; i < 4; ++i) {
        addCylinder(w, {11.55f, -0.15f + i * 0.32f, -3.09f}, {0.05f, 0.68f, 0.05f},
                    {1.5707963f, 0.0f, 0.0f}, tex::METAL,
                    glm::vec3(0.9f), 3.0f, 0.22f, 0.9f, 0.0f, false);
    }

    // Drain grates.
    for (int i = 0; i < 4; ++i) {
        add(w, {14.0f + i * 3.4f, -0.49f, -5.5f}, {0.34f, 0.02f, 0.34f}, tex::METAL,
            glm::vec3(0.35f), 4.0f, 0.55f, 0.7f, 0.0f, false);
    }

    // ---- Props ------------------------------------------------------------
    struct Crate { glm::vec3 pos; glm::vec3 size; };
    const Crate crates[] = {
        {{-20.6f, 0.42f, -12.6f}, {0.85f, 0.84f, 0.80f}},
        {{-20.0f, 0.40f, -13.4f}, {0.70f, 0.80f, 0.65f}},
        {{-20.3f, 1.24f, -12.9f}, {0.62f, 0.62f, 0.58f}},
        {{-13.6f, 0.35f, 6.4f}, {0.72f, 0.70f, 0.60f}},
        {{2.2f, 0.42f, -10.5f}, {0.80f, 0.84f, 0.72f}},
        {{-17.2f, 0.30f, 13.6f}, {0.60f, 0.60f, 0.55f}},
    };
    for (auto& c : crates) {
        add(w, c.pos, c.size, tex::CARDBOARD, glm::vec3(1.0f), 1.6f, 0.92f);
    }

    // A few metal pipes hugging the ceiling of the yellow rooms.
    for (int i = 0; i < 3; ++i) {
        add(w, {-20.0f, CEIL - 0.16f, -5.0f + i * 0.34f}, {7.5f, 0.09f, 0.09f}, tex::METAL,
            glm::vec3(0.55f), 2.0f, 0.45f, 0.55f, 0.0f, false);
    }
    // Wall-mounted electrical box.
    add(w, {-24.0f + 0.16f, 1.55f, 2.5f}, {0.16f, 0.46f, 0.34f}, tex::METAL,
        glm::vec3(0.8f), 2.4f, 0.45f, 0.4f);
    add(w, {-24.0f + 0.10f, 1.55f, 2.5f}, {0.10f, 0.34f, 0.24f}, tex::METAL,
        glm::vec3(0.45f), 2.4f, 0.5f, 0.5f, 0.0f, false);

    // Bench in the pool hall.
    add(w, {9.2f, 0.22f, -9.0f}, {2.4f, 0.16f, 0.55f}, tex::TILE,
        glm::vec3(0.92f, 0.96f, 0.96f), 1.0f / 1.2f, 0.35f);
    for (int i = 0; i < 2; ++i) {
        add(w, {8.4f + i * 1.6f, 0.12f, -9.0f}, {0.16f, 0.24f, 0.45f}, tex::TILE,
            glm::vec3(0.9f, 0.94f, 0.94f), 1.0f / 1.2f, 0.35f);
    }

    // Fallen ceiling tile on the carpet.
    add(w, {-6.5f, 0.012f, -11.2f}, {0.58f, 0.02f, 0.58f}, tex::CEILING,
        glm::vec3(0.9f), 1.0f / 0.60f, 0.95f, 0.0f, 0.0f, false);

    // ---- Lighting ---------------------------------------------------------
    // Yellow rooms: 16 warm fluorescent panels.
    for (int ix = 0; ix < 4; ++ix) {
        for (int iz = 0; iz < 4; ++iz) {
            float x = -20.25f + ix * 7.5f;
            float z = -11.25f + iz * 7.5f;
            ceilingPanel(w, {x, CEIL - 0.10f, z}, {1.35f, 1.35f}, glm::vec3(1.0f, 0.94f, 0.78f), 0.80f);
            Lamp l;
            l.pos = {x, CEIL - 0.22f, z};
            l.color = {1.0f, 0.90f, 0.70f};
            l.power = 3.1f;
            l.seed = frand(rng) * 10.0f;
            l.flicker = (ix * 4 + iz) % 5 == 0;
            w.lamps.push_back(l);
        }
    }

    // Pool hall: bright cool panels on a wide grid.
    for (int ix = 0; ix < 6; ++ix) {
        for (int iz = 0; iz < 3; ++iz) {
            float x = 9.0f + ix * 4.4f;
            float z = -10.0f + iz * 10.0f;
            ceilingPanel(w, {x, PCEIL - 0.12f, z}, {1.9f, 1.9f}, glm::vec3(0.93f, 0.98f, 1.0f), 1.10f);
            Lamp l;
            l.pos = {x, PCEIL - 0.26f, z};
            l.color = {0.80f, 0.92f, 1.0f};
            l.power = 4.6f;
            l.seed = frand(rng) * 10.0f;
            l.flicker = (ix + iz) % 7 == 0;
            w.lamps.push_back(l);
        }
    }

    // ---- Set dressing -----------------------------------------------------
    // Furniture helpers place each part in local space, then rotate it around
    // the prop centre so chairs and tables are not all axis aligned.
    auto chair = [&](float cx, float cz, float rot) {
        auto put = [&](float lx, float lz, float y, glm::vec3 size, int mat,
                       glm::vec3 col, float rough, float metal, bool solid = false) {
            float c = std::cos(rot), s = std::sin(rot);
            glm::vec3 p(cx + lx * c + lz * s, y, cz - lx * s + lz * c);
            addRot(w, p, size, mat, col, rot, 1.8f, rough, metal, 0.0f, solid);
        };
        const glm::vec3 fabric(0.125f, 0.118f, 0.112f);
        const glm::vec3 steel(0.17f, 0.17f, 0.18f);
        put(0.0f, 0.0f, 0.47f, {0.52f, 0.07f, 0.50f}, tex::CARPET, fabric, 0.95f, 0.0f);
        put(0.0f, 0.24f, 0.77f, {0.52f, 0.54f, 0.08f}, tex::CARPET, fabric, 0.95f, 0.0f, true);
        put(0.0f, 0.0f, 0.28f, {0.06f, 0.30f, 0.06f}, tex::METAL, steel, 0.4f, 0.6f);
        put(0.0f, 0.0f, 0.08f, {0.62f, 0.05f, 0.07f}, tex::METAL, steel, 0.4f, 0.6f);
        put(0.0f, 0.0f, 0.08f, {0.07f, 0.05f, 0.62f}, tex::METAL, steel, 0.4f, 0.6f);
    };
    auto table = [&](float cx, float cz, float rot) {
        auto put = [&](float lx, float lz, float y, glm::vec3 size, bool solid = false) {
            float c = std::cos(rot), s = std::sin(rot);
            glm::vec3 p(cx + lx * c + lz * s, y, cz - lx * s + lz * c);
            addRot(w, p, size, tex::WOOD, glm::vec3(0.58f, 0.50f, 0.38f), rot, 1.6f, 0.72f,
                   0.0f, 0.0f, solid);
        };
        put(0.0f, 0.0f, 0.74f, {1.55f, 0.07f, 0.82f}, true);
        put(-0.66f, -0.30f, 0.36f, {0.07f, 0.70f, 0.07f});
        put(0.66f, -0.30f, 0.36f, {0.07f, 0.70f, 0.07f});
        put(-0.66f, 0.30f, 0.36f, {0.07f, 0.70f, 0.07f});
        put(0.66f, 0.30f, 0.36f, {0.07f, 0.70f, 0.07f});
    };
    auto wetSign = [&](float x, float z, float rot) {
        addRot(w, {x, 0.32f, z}, {0.36f, 0.60f, 0.10f}, tex::TILE,
               glm::vec3(0.95f, 0.78f, 0.16f), rot, 1.6f, 0.45f, 0.0f, 0.10f);
        addRot(w, {x, 0.40f, z}, {0.30f, 0.10f, 0.12f}, tex::METAL,
               glm::vec3(0.16f), rot, 1.6f, 0.5f, 0.2f);
    };
    auto plant = [&](float x, float z) {
        add(w, {x, 0.24f, z}, {0.36f, 0.44f, 0.36f}, tex::TILE,
            glm::vec3(0.44f, 0.25f, 0.16f), 1.6f, 0.72f);
        add(w, {x, 0.78f, z}, {0.08f, 0.86f, 0.08f}, tex::WOOD,
            glm::vec3(0.40f, 0.30f, 0.18f), 1.6f, 0.9f);
        add(w, {x, 1.16f, z + 0.06f}, {0.74f, 0.16f, 0.58f}, tex::GRASS,
            glm::vec3(0.24f, 0.42f, 0.18f), 1.4f, 0.92f);
        add(w, {x - 0.12f, 1.34f, z - 0.08f}, {0.58f, 0.14f, 0.46f}, tex::GRASS,
            glm::vec3(0.20f, 0.36f, 0.15f), 1.4f, 0.92f);
        add(w, {x + 0.10f, 1.50f, z}, {0.38f, 0.12f, 0.36f}, tex::GRASS,
            glm::vec3(0.28f, 0.46f, 0.20f), 1.4f, 0.92f);
    };

    // Office cells: a workstation, spare chairs and storage.
    table(-19.4f, -2.1f, 0.10f);
    chair(-19.4f, -3.35f, 3.14f);
    chair(-13.1f, -5.0f, 2.30f);
    table(-12.2f, 10.6f, 0.18f);
    chair(-12.3f, 9.35f, 3.30f);
    chair(-13.5f, 11.3f, 1.10f);

    auto cabinet = [&](float x, float z, int face) {
        add(w, {x, 0.68f, z}, {0.52f, 1.34f, 0.62f}, tex::METAL,
            glm::vec3(0.46f, 0.47f, 0.46f), 2.4f, 0.55f, 0.35f);
        for (int d = 0; d < 3; ++d) {
            add(w, {x + face * 0.275f, 0.26f + d * 0.38f, z}, {0.03f, 0.30f, 0.52f}, tex::METAL,
                glm::vec3(0.30f, 0.31f, 0.31f), 2.4f, 0.5f, 0.4f, 0.0f, false);
            add(w, {x + face * 0.30f, 0.42f + d * 0.38f, z}, {0.03f, 0.035f, 0.26f}, tex::METAL,
                glm::vec3(0.60f, 0.60f, 0.58f), 3.0f, 0.3f, 0.8f, 0.0f, false);
        }
    };
    cabinet(-23.66f, -12.6f, 1);
    cabinet(5.66f, -10.2f, -1);

    // Water coolers.
    for (int i = 0; i < 2; ++i) {
        float x = i == 0 ? -23.45f : 5.48f;
        float z = i == 0 ? 5.2f : 8.4f;
        add(w, {x, 0.48f, z}, {0.36f, 0.96f, 0.36f}, tex::TILE,
            glm::vec3(0.86f, 0.88f, 0.88f), 2.0f, 0.35f);
        add(w, {x, 1.18f, z}, {0.26f, 0.44f, 0.26f}, tex::POOLTILE,
            glm::vec3(0.52f, 0.76f, 0.86f), 2.0f, 0.15f);
    }

    wetSign(-17.4f, 1.2f, 0.18f);
    wetSign(-6.4f, -6.8f, -0.12f);
    wetSign(7.4f, 2.5f, 1.10f);
    plant(-23.3f, -6.6f);
    plant(7.1f, 13.3f);
    plant(32.2f, -13.4f);

    // Wall clock in the yellow rooms.
    add(w, {-23.88f, 2.46f, 0.0f}, {0.06f, 0.82f, 0.82f}, tex::METAL,
        glm::vec3(0.20f), 2.4f, 0.45f, 0.5f, 0.0f, false);
    add(w, {-23.84f, 2.46f, 0.0f}, {0.05f, 0.68f, 0.68f}, tex::TILE,
        glm::vec3(0.90f, 0.89f, 0.83f), 2.4f, 0.35f, 0.0f, 0.0f, false);
    add(w, {-23.80f, 2.55f, 0.0f}, {0.02f, 0.22f, 0.035f}, tex::METAL,
        glm::vec3(0.10f), 4.0f, 0.4f, 0.2f, 0.0f, false);
    add(w, {-23.79f, 2.46f, 0.16f}, {0.02f, 0.035f, 0.20f}, tex::METAL,
        glm::vec3(0.10f), 4.0f, 0.4f, 0.2f, 0.0f, false);

    // Wall vents and an electrical riser.
    for (int i = 0; i < 2; ++i) {
        float z = i == 0 ? -3.6f : 9.6f;
        add(w, {-23.87f, 2.25f, z}, {0.08f, 0.46f, 0.72f}, tex::METAL,
            glm::vec3(0.55f), 2.6f, 0.5f, 0.45f, 0.0f, false);
        add(w, {-23.82f, 2.25f, z}, {0.04f, 0.32f, 0.56f}, tex::METAL,
            glm::vec3(0.12f), 2.6f, 0.5f, 0.3f, 0.0f, false);
    }
    add(w, {5.88f, 2.28f, -12.2f}, {0.06f, 0.44f, 0.66f}, tex::METAL,
        glm::vec3(0.52f), 2.6f, 0.5f, 0.45f, 0.0f, false);
    add(w, {5.83f, 2.28f, -12.2f}, {0.04f, 0.30f, 0.50f}, tex::METAL,
        glm::vec3(0.12f), 2.6f, 0.5f, 0.3f, 0.0f, false);

    // Exit signage and emergency lights.
    add(w, {5.90f, 2.66f, 0.0f}, {0.06f, 0.20f, 0.66f}, tex::TILE,
        glm::vec3(0.24f, 1.0f, 0.44f), 1.6f, 0.4f, 0.0f, 1.15f);
    add(w, {32.84f, 2.66f, 0.0f}, {0.06f, 0.20f, 0.66f}, tex::TILE,
        glm::vec3(0.24f, 1.0f, 0.44f), 1.6f, 0.4f, 0.0f, 1.15f);
    for (int i = 0; i < 3; ++i) {
        bool pool = i == 2;
        float x = pool ? 32.84f : -23.87f;
        float y = pool ? 3.05f : 2.34f;
        float z = pool ? -13.0f : (i == 0 ? -11.0f : 11.0f);
        add(w, {x, y, z}, {0.10f, 0.20f, 0.36f}, tex::TILE,
            glm::vec3(1.0f, 0.26f, 0.14f), 2.0f, 0.4f, 0.0f, 0.85f);
        Lamp e;
        e.pos = {x + (pool ? -0.2f : 0.25f), y, z};
        e.color = {1.0f, 0.24f, 0.13f};
        e.power = 1.35f;
        e.seed = 4.0f + i * 2.7f;
        e.flicker = false;
        w.lamps.push_back(e);
    }

    // Cable trays and hangers under the yellow ceiling.
    for (int i = 0; i < 2; ++i) {
        float z = i == 0 ? -4.9f : 4.9f;
        add(w, {-9.0f, CEIL - 0.24f, z}, {29.0f, 0.08f, 0.32f}, tex::METAL,
            glm::vec3(0.36f), 2.2f, 0.5f, 0.55f, 0.0f, false);
        for (float x = -22.0f; x <= 4.0f; x += 6.5f) {
            add(w, {x, CEIL - 0.10f, z}, {0.035f, 0.22f, 0.035f}, tex::METAL,
                glm::vec3(0.30f), 3.0f, 0.4f, 0.6f, 0.0f, false);
        }
    }

    // Pool hall ducts with joint bands.
    for (int i = 0; i < 2; ++i) {
        float x = i == 0 ? 6.55f : 32.35f;
        add(w, {x, PCEIL - 0.30f, 0.0f}, {0.42f, 0.36f, 28.4f}, tex::METAL,
            glm::vec3(0.84f), 1.8f, 0.4f, 0.5f, 0.0f, false);
        for (float z = -12.0f; z <= 12.0f; z += 6.0f) {
            add(w, {x, PCEIL - 0.30f, z}, {0.46f, 0.41f, 0.07f}, tex::METAL,
                glm::vec3(0.56f), 2.6f, 0.5f, 0.55f, 0.0f, false);
        }
    }

    // Lane divider ropes with floats on the shallow basin.
    for (int lane = 0; lane < 2; ++lane) {
        float z = lane == 0 ? -3.6f : 3.6f;
        add(w, {19.0f, w.waterLevel - 0.01f, z}, {11.8f, 0.025f, 0.025f}, tex::METAL,
            glm::vec3(0.36f), 2.0f, 0.4f, 0.3f, 0.0f, false);
        for (int i = 0; i < 7; ++i) {
            float x = 13.7f + i * 1.75f;
            glm::vec3 c = (i % 2) ? glm::vec3(0.88f, 0.88f, 0.84f) : glm::vec3(0.72f, 0.16f, 0.13f);
            add(w, {x, w.waterLevel + 0.015f, z}, {0.15f, 0.09f, 0.15f}, tex::POOLTILE,
                c, 2.4f, 0.35f, 0.0f, 0.0f, false);
        }
    }

    // Locker row, bench and showers in the pool wing.
    for (int i = 0; i < 6; ++i) {
        float x = 7.3f + i * 0.55f;
        add(w, {x, 0.96f, 14.62f}, {0.50f, 1.90f, 0.40f}, tex::METAL,
            glm::vec3(0.60f, 0.70f, 0.72f), 2.2f, 0.42f, 0.5f, 0.0f, true);
        add(w, {x, 0.98f, 14.40f}, {0.44f, 1.48f, 0.04f}, tex::METAL,
            glm::vec3(0.46f, 0.56f, 0.58f), 2.2f, 0.38f, 0.55f, 0.0f, false);
        add(w, {x + 0.14f, 1.02f, 14.36f}, {0.035f, 0.20f, 0.05f}, tex::METAL,
            glm::vec3(0.12f), 3.0f, 0.4f, 0.7f, 0.0f, false);
    }
    add(w, {8.9f, 0.47f, 13.55f}, {2.6f, 0.08f, 0.46f}, tex::WOOD,
        glm::vec3(0.62f, 0.52f, 0.38f), 1.6f, 0.7f);
    for (int i = 0; i < 2; ++i) {
        add(w, {7.9f + i * 2.0f, 0.22f, 13.55f}, {0.10f, 0.42f, 0.38f}, tex::METAL,
            glm::vec3(0.28f), 2.4f, 0.5f, 0.5f);
    }
    for (int i = 0; i < 3; ++i) {
        float x = 15.6f + i * 1.05f;
        add(w, {x, 2.52f, -14.72f}, {0.07f, 1.80f, 0.07f}, tex::METAL,
            glm::vec3(0.72f), 2.4f, 0.35f, 0.7f, 0.0f, false);
        add(w, {x, 1.62f, -14.55f}, {0.32f, 0.07f, 0.32f}, tex::METAL,
            glm::vec3(0.85f), 2.4f, 0.3f, 0.8f, 0.0f, false);
        add(w, {x, 0.015f, -14.10f}, {0.34f, 0.02f, 0.34f}, tex::METAL,
            glm::vec3(0.30f), 3.0f, 0.5f, 0.6f, 0.0f, false);
    }

    // Lifeguard chair.
    for (int dx = -1; dx <= 1; dx += 2) {
        for (int dz = -1; dz <= 1; dz += 2) {
            addCylinder(w, {7.6f + dx * 0.48f, 1.10f, -13.6f + dz * 0.42f},
                        {0.08f, 2.20f, 0.08f}, glm::vec3(0.0f),
                        tex::METAL, glm::vec3(0.80f), 2.6f, 0.35f, 0.8f, 0.0f, true);
        }
    }
    add(w, {7.6f, 2.20f, -13.6f}, {1.20f, 0.10f, 1.05f}, tex::WOOD,
        glm::vec3(0.86f), 1.8f, 0.6f);
    add(w, {7.6f, 2.55f, -13.9f}, {0.70f, 0.08f, 0.50f}, tex::WOOD,
        glm::vec3(0.86f), 1.8f, 0.6f);
    add(w, {7.6f, 2.86f, -14.10f}, {0.70f, 0.60f, 0.08f}, tex::WOOD,
        glm::vec3(0.86f), 1.8f, 0.6f);

    // Wet patches on the pool deck.
    for (int i = 0; i < 4; ++i) {
        const glm::vec2 puddles[4] = {{7.0f, 5.5f}, {9.8f, -11.0f}, {30.4f, 9.6f}, {25.8f, 12.4f}};
        add(w, {puddles[i].x, 0.012f, puddles[i].y},
            {2.0f - i * 0.2f, 0.008f, 1.2f + i * 0.1f}, tex::TILE,
            glm::vec3(0.16f, 0.20f, 0.21f), 1.6f, 0.06f, 0.0f, 0.0f, false);
    }

    // Pool wall clock and another bench.
    add(w, {32.88f, 3.02f, -11.5f}, {0.06f, 0.86f, 0.86f}, tex::METAL,
        glm::vec3(0.25f), 2.4f, 0.45f, 0.5f, 0.0f, false);
    add(w, {32.84f, 3.02f, -11.5f}, {0.05f, 0.70f, 0.70f}, tex::TILE,
        glm::vec3(0.92f, 0.94f, 0.94f), 2.4f, 0.35f, 0.0f, 0.0f, false);
    add(w, {32.80f, 3.10f, -11.5f}, {0.02f, 0.24f, 0.035f}, tex::METAL,
        glm::vec3(0.10f), 4.0f, 0.4f, 0.2f, 0.0f, false);
    add(w, {32.79f, 3.02f, -11.32f}, {0.02f, 0.035f, 0.22f}, tex::METAL,
        glm::vec3(0.10f), 4.0f, 0.4f, 0.2f, 0.0f, false);
    add(w, {30.9f, 0.22f, 13.0f}, {2.2f, 0.16f, 0.55f}, tex::TILE,
        glm::vec3(0.92f, 0.96f, 0.96f), 1.2f, 0.35f);
    for (int i = 0; i < 2; ++i) {
        add(w, {30.3f + i * 1.4f, 0.12f, 13.0f}, {0.16f, 0.24f, 0.45f}, tex::TILE,
            glm::vec3(0.9f, 0.94f, 0.94f), 1.2f, 0.35f);
    }


    for (int i = 0; i < 9; ++i) {
        float x = -21.0f + i * 3.0f;
        float z = (i % 2 == 0) ? -14.72f : 14.72f;
        add(w, {x, 1.44f, z}, {0.10f, 2.88f, 0.10f}, tex::WOOD,
            glm::vec3(0.48f, 0.43f, 0.31f), 2.0f, 0.88f, 0.0f, 0.0f, false);
        add(w, {x, 0.16f, z}, {0.20f, 0.30f, 0.16f}, tex::WOOD,
            glm::vec3(0.35f, 0.30f, 0.22f), 2.0f, 0.9f, 0.0f, 0.0f, false);
    }

    const glm::vec3 dampWall(0.54f, 0.49f, 0.36f);
    const glm::vec3 darkWall(0.31f, 0.29f, 0.23f);
    for (int i = 0; i < 12; ++i) {
        float x = -22.5f + (i % 4) * 7.2f;
        float z = (i / 4) * 7.0f - 10.0f;
        float width = 0.45f + frand(rng) * 0.85f;
        float height = 0.35f + frand(rng) * 0.95f;
        add(w, {x, 0.18f + height * 0.5f, z}, {width, height, 0.018f},
            tex::WALLPAPER, (i % 3 == 0) ? darkWall : dampWall, 1.0f, 1.0f, 0.0f, 0.0f, false);
    }

    for (int i = 0; i < 7; ++i) {
        float x = -20.0f + i * 4.0f;
        float z = (i % 2 == 0) ? -6.9f : 6.9f;
        add(w, {x, CEIL - 0.035f, z}, {0.72f, 0.035f, 0.72f}, tex::CEILING,
            glm::vec3(0.62f, 0.59f, 0.50f), 1.0f / 0.60f, 1.0f, 0.0f, 0.0f, false);
        add(w, {x + 0.16f, CEIL - 0.10f, z - 0.10f}, {0.08f, 0.12f, 0.08f}, tex::METAL,
            glm::vec3(0.22f), 2.0f, 0.9f, 0.45f, 0.0f, false);
    }

    for (int i = 0; i < 5; ++i) {
        float x = 8.0f + i * 4.8f;
        add(w, {x, 0.018f, -7.35f}, {3.8f, 0.012f, 0.34f}, tex::POOLTILE,
            glm::vec3(0.52f, 0.69f, 0.72f), 1.4f, 0.22f, 0.0f, 0.0f, false);
        add(w, {x, 0.018f, 7.35f}, {3.8f, 0.012f, 0.34f}, tex::POOLTILE,
            glm::vec3(0.52f, 0.69f, 0.72f), 1.4f, 0.22f, 0.0f, 0.0f, false);
    }

    for (int i = 0; i < 6; ++i) {
        float x = 8.0f + i * 4.5f;
        float z = (i % 2 == 0) ? -14.45f : 14.45f;
        add(w, {x, 2.70f, z}, {1.30f, 0.12f, 0.30f}, tex::METAL,
            glm::vec3(0.64f, 0.70f, 0.71f), 2.2f, 0.48f, 0.62f, 0.0f, false);
        for (int slat = 0; slat < 5; ++slat) {
            add(w, {x - 0.48f + slat * 0.24f, 2.70f, z + (z < 0.0f ? 0.17f : -0.17f)},
                {0.035f, 0.08f, 0.025f}, tex::METAL, glm::vec3(0.20f),
                2.0f, 0.7f, 0.45f, 0.0f, false);
        }
    }

    for (int i = 0; i < 8; ++i) {
        float x = 8.0f + i * 3.1f;
        float z = (i % 2 == 0) ? -10.0f : 10.0f;
        add(w, {x, PCEIL - 0.20f, z}, {0.10f, 0.12f, 1.65f}, tex::METAL,
            glm::vec3(0.48f, 0.55f, 0.57f), 2.0f, 0.58f, 0.62f, 0.0f, false);
        Lamp l;
        l.pos = {x, PCEIL - 0.32f, z};
        l.color = {0.70f, 0.86f, 0.94f};
        l.power = 2.2f;
        l.seed = frand(rng) * 13.0f;
        l.flicker = i == 2 || i == 6;
        w.lamps.push_back(l);
    }

    w.map = MAP_BACKROOMS;
    w.name = MAP_INFO[MAP_BACKROOMS].name;
    w.spawn = {-50.0f, 1.70f, -9.5f};
    w.spawnYaw = 0.0f;
    w.exitPos = {34.4f, 1.2f, 0.0f};
    w.exitRadius = 1.0f;
    w.doorPos = {33.02f, 0.0f, 0.0f};
    w.doorAxis = 0.0f;
    w.doorWidth = 2.96f;
    w.doorHeight = 2.46f;
    w.fogColor = {0.33f, 0.29f, 0.19f};
    w.fogDensity = 0.029f;
    w.farPlane = 90.0f;
    w.hasWater = true;
    w.partSpots = {
        {-20.4f, 0.30f, -11.8f}, {-13.1f, 0.30f, -10.4f},
        {-6.0f, 0.30f, -12.7f},  {2.6f, 0.30f, -12.3f},
        {-21.2f, 0.30f, 4.2f},   {-13.4f, 0.30f, 2.9f},
        {-4.1f, 0.30f, 11.2f},   {3.4f, 0.30f, 4.3f},
    };
    w.batterySpots = {
        {-22.0f, 0.28f, -9.4f}, {-7.2f, 0.28f, 6.2f}, {15.0f, 0.28f, -12.2f},
    };
    w.monsterSpots = {
        {0, {-7.0f, 0.0f, -4.0f}}, {1, {2.0f, 0.0f, -11.0f}},
        {0, {-18.0f, 0.0f, 10.5f}}, {1, {14.0f, 0.0f, -11.0f}},
    };
    return w;
}

// ------------------------------------------------------------ map builders --

inline World buildBackrooms(uint32_t seed = 20261212u) {
    World w = buildCombinedWorld();
    w.seed = seed;
    uint32_t mazeRng = seed ^ 0x9E3779B9u;
    if (mazeRng == 0u) mazeRng = 1u;
    std::vector<Box> boxes;
    boxes.reserve(w.boxes.size());
    for (const auto& b : w.boxes) {
        if (b.pos.x <= 5.5f && !b.water) boxes.push_back(b);
    }
    w.boxes.swap(boxes);

    std::vector<Lamp> lamps;
    lamps.reserve(w.lamps.size());
    for (const auto& l : w.lamps) {
        if (l.pos.x <= 5.5f) lamps.push_back(l);
    }
    w.lamps.swap(lamps);

    std::vector<Cylinder> cylinders;
    cylinders.reserve(w.cylinders.size());
    for (const auto& cylinder : w.cylinders) {
        if (cylinder.pos.x <= 5.5f) cylinders.push_back(cylinder);
    }
    w.cylinders.swap(cylinders);

    std::vector<Sphere> spheres;
    spheres.reserve(w.spheres.size());
    for (const auto& sphere : w.spheres) {
        if (sphere.pos.x <= 5.5f) spheres.push_back(sphere);
    }
    w.spheres.swap(spheres);

    for (int side = 0; side < 2; ++side) {
        float z = side == 0 ? -12.8f : 12.8f;
        level::addCylinder(w, {-39.0f, w.roomsCeiling - 0.11f, z},
                           {0.085f, 29.0f, 0.085f}, {0.0f, 0.0f, 1.5707963f},
                           tex::METAL, glm::vec3(0.34f, 0.35f, 0.31f), 2.2f, 0.62f, 0.52f);
        for (int clamp = 0; clamp < 6; ++clamp) {
            float x = -52.0f + clamp * 5.2f;
            level::addCylinder(w, {x, w.roomsCeiling - 0.11f, z},
                               {0.13f, 0.09f, 0.13f}, glm::vec3(0.0f),
                               tex::METAL, glm::vec3(0.22f, 0.23f, 0.21f), 2.4f, 0.70f, 0.55f);
        }
    }

    level::wallAlongZ(w, 6.0f, -15.0f, 15.0f, w.roomsCeiling, {}, 3.2f, 2.45f,
                      tex::WALLPAPER, glm::vec3(1.0f, 0.99f, 0.94f), 1.0f / 2.2f);
    level::add(w, {6.0f, 1.22f, -1.66f}, {0.16f, 2.44f, 0.12f}, tex::METAL,
               glm::vec3(0.50f, 0.48f, 0.42f), 2.0f, 0.55f, 0.35f, 0.0f, false);
    level::add(w, {6.0f, 1.22f, 1.66f}, {0.16f, 2.44f, 0.12f}, tex::METAL,
               glm::vec3(0.50f, 0.48f, 0.42f), 2.0f, 0.55f, 0.35f, 0.0f, false);
    level::add(w, {6.0f, 2.46f, 0.0f}, {0.16f, 0.12f, 3.44f}, tex::METAL,
               glm::vec3(0.50f, 0.48f, 0.42f), 2.0f, 0.55f, 0.35f, 0.0f, false);

    const int mazeColumns = 8;
    const int mazeRows = 8;
    const float mazeLeft = -24.0f;
    const float mazeRight = 6.0f;
    const float mazeBack = -15.0f;
    const float mazeFront = 15.0f;
    const float cellWidth = (mazeRight - mazeLeft) / (float)mazeColumns;
    const float cellDepth = (mazeFront - mazeBack) / (float)mazeRows;
    const float doorHeight = 2.24f;

    for (int ix = 1; ix < mazeColumns; ++ix) {
        float x = mazeLeft + ix * cellWidth + (level::frand(mazeRng) - 0.5f) * 0.30f;
        for (int iz = 0; iz < mazeRows; ++iz) {
            if (ix == 2 || ix == 4 || ix == 6) continue;
            if (level::frand(mazeRng) < 0.16f) continue;
            float z0 = mazeBack + iz * cellDepth;
            float z1 = z0 + cellDepth;
            float door = z0 + cellDepth * (0.5f + (level::frand(mazeRng) - 0.5f) * 0.30f);
            float width = 1.42f + level::frand(mazeRng) * 0.48f;
            float tone = 0.955f + level::frand(mazeRng) * 0.045f;
            level::wallAlongZ(w, x, z0 + 0.08f, z1 - 0.08f, w.roomsCeiling,
                              {door}, width, doorHeight, tex::WALLPAPER,
                              glm::vec3(tone, tone * 0.985f, tone * 0.90f), 0.50f);
        }
    }

    for (int iz = 1; iz < mazeRows; ++iz) {
        float z = mazeBack + iz * cellDepth + (level::frand(mazeRng) - 0.5f) * 0.30f;
        for (int ix = 0; ix < mazeColumns; ++ix) {
            if (iz == 2 || iz == 4 || iz == 6) continue;
            if (level::frand(mazeRng) < 0.16f) continue;
            float x0 = mazeLeft + ix * cellWidth;
            float x1 = x0 + cellWidth;
            float door = x0 + cellWidth * (0.5f + (level::frand(mazeRng) - 0.5f) * 0.30f);
            float width = 1.42f + level::frand(mazeRng) * 0.48f;
            float tone = 0.955f + level::frand(mazeRng) * 0.045f;
            level::wallAlongX(w, z, x0 + 0.08f, x1 - 0.08f, w.roomsCeiling,
                              {door}, width, doorHeight, tex::WALLPAPER,
                              glm::vec3(tone, tone * 0.985f, tone * 0.90f), 0.50f);
        }
    }

    for (int ix = 0; ix < mazeColumns; ++ix) {
        for (int iz = 0; iz < mazeRows; ++iz) {
            float cx = mazeLeft + (ix + 0.5f) * cellWidth;
            float cz = mazeBack + (iz + 0.5f) * cellDepth;
            float roll = level::frand(mazeRng);
            if (roll < 0.42f) {
                Lamp lamp;
                lamp.pos = {cx + (level::frand(mazeRng) - 0.5f) * 0.65f,
                            w.roomsCeiling - 0.18f,
                            cz + (level::frand(mazeRng) - 0.5f) * 0.65f};
                float warmth = 0.88f + level::frand(mazeRng) * 0.12f;
                lamp.color = {1.0f, warmth, warmth * 0.73f};
                lamp.power = 2.15f + level::frand(mazeRng) * 0.85f;
                lamp.seed = level::frand(mazeRng) * 31.0f;
                lamp.flicker = level::frand(mazeRng) < 0.24f;
                w.lamps.push_back(lamp);
            }
            if (roll > 0.68f) {
                float px = cx + (level::frand(mazeRng) < 0.5f ? -1.10f : 1.10f);
                float pz = cz + (level::frand(mazeRng) - 0.5f) * 1.25f;
                float width = 0.42f + level::frand(mazeRng) * 0.42f;
                float height = 0.28f + level::frand(mazeRng) * 0.46f;
                level::addRot(w, {px, height * 0.5f, pz}, {width, height, width * 0.82f},
                              tex::CARDBOARD, glm::vec3(0.72f, 0.64f, 0.47f),
                              (level::frand(mazeRng) - 0.5f) * 0.18f, 1.35f, 0.96f, 0.0f, 0.0f, true);
            }
            if (level::frand(mazeRng) < 0.34f) {
                float sx = 0.55f + level::frand(mazeRng) * 0.75f;
                float sz = 0.35f + level::frand(mazeRng) * 0.62f;
                level::add(w, {cx + (level::frand(mazeRng) - 0.5f) * 1.10f, 0.014f,
                               cz + (level::frand(mazeRng) - 0.5f) * 1.10f},
                           {sx, 0.010f, sz}, tex::MOLD,
                           glm::vec3(0.48f, 0.47f, 0.34f), 1.1f, 0.98f, 0.0f, 0.0f, false);
            }
        }
    }

    level::addRot(w, {-7.65f, 0.78f, 0.0f}, {2.20f, 0.12f, 1.08f}, tex::WOOD,
                  glm::vec3(0.31f, 0.27f, 0.20f), 0.06f, 1.7f, 0.82f, 0.0f, 0.0f, true);
    for (int leg = 0; leg < 4; ++leg) {
        float lx = (leg % 2 == 0) ? -0.96f : 0.96f;
        float lz = (leg < 2) ? -0.42f : 0.42f;
        level::addRot(w, {-7.65f + lx, 0.38f, lz}, {0.07f, 0.72f, 0.07f},
                      tex::METAL, glm::vec3(0.17f, 0.18f, 0.17f), 0.06f, 2.2f, 0.56f, 0.55f, 0.0f, false);
    }
    level::add(w, {-7.65f, 1.10f, -0.18f}, {0.76f, 0.56f, 0.08f}, tex::METAL,
               glm::vec3(0.12f, 0.15f, 0.15f), 1.0f, 0.24f, 0.20f, 0.0f, false);
    level::add(w, {-7.65f, 1.10f, -0.23f}, {0.66f, 0.46f, 0.018f}, tex::GLASS,
               glm::vec3(0.25f, 0.39f, 0.34f), 1.0f, 0.16f, 0.08f, 0.18f, false);
    level::addRot(w, {-9.05f, 0.52f, 0.95f}, {0.58f, 1.04f, 0.58f}, tex::CARPET,
                  glm::vec3(0.16f, 0.15f, 0.13f), 0.0f, 1.4f, 0.96f, 0.0f, 0.0f, true);

    for (int shelf = 0; shelf < 4; ++shelf) {
        float y = 0.34f + shelf * 0.53f;
        level::add(w, {-22.15f, y, 10.8f}, {1.35f, 0.045f, 0.72f},
                   tex::METAL, glm::vec3(0.19f, 0.20f, 0.18f), 2.4f, 0.62f, 0.55f, 0.0f, false);
    }
    level::add(w, {-22.15f, 1.10f, 10.8f}, {1.48f, 2.20f, 0.10f},
               tex::METAL, glm::vec3(0.27f, 0.28f, 0.25f), 2.0f, 0.72f, 0.45f, 0.0f, true);
    for (int box = 0; box < 3; ++box) {
        level::addRot(w, {-22.15f + box * 0.38f, 0.24f, 12.35f},
                      {0.58f, 0.48f, 0.52f}, tex::CARDBOARD,
                      glm::vec3(0.75f, 0.67f, 0.49f), (box - 1) * 0.08f, 1.4f, 0.95f, 0.0f, 0.0f, true);
    }

    level::add(w, {-3.0f, w.roomsCeiling - 0.055f, 10.8f}, {1.65f, 0.05f, 1.65f},
               tex::METAL, glm::vec3(0.045f, 0.048f, 0.043f), 2.0f, 0.95f, 0.0f, 0.0f, false);
    level::addCylinder(w, {-3.25f, 2.20f, 10.55f}, {0.035f, 1.18f, 0.035f},
                       glm::vec3(0.12f, 0.0f, 0.28f), tex::METAL,
                       glm::vec3(0.07f, 0.075f, 0.065f), 2.0f, 0.88f, 0.42f);
    level::addCylinder(w, {-2.75f, 2.48f, 10.95f}, {0.028f, 0.78f, 0.028f},
                       glm::vec3(-0.16f, 0.0f, -0.22f), tex::METAL,
                       glm::vec3(0.08f, 0.085f, 0.075f), 2.0f, 0.88f, 0.42f);

    for (int chair = 0; chair < 5; ++chair) {
        float x = -3.35f + chair * 0.82f;
        level::addRot(w, {x, 0.48f, -10.8f}, {0.56f, 0.10f, 0.56f},
                      tex::WOOD, glm::vec3(0.28f, 0.24f, 0.18f), 0.0f, 1.4f, 0.82f, 0.0f, 0.0f, true);
        level::addRot(w, {x, 0.91f, -11.04f}, {0.54f, 0.78f, 0.10f},
                      tex::WOOD, glm::vec3(0.28f, 0.24f, 0.18f), 0.0f, 1.4f, 0.82f, 0.0f, 0.0f, false);
    }

    level::wallAlongZ(w, -10.25f, -3.75f, -2.25f, w.roomsCeiling, {-3.0f}, 0.92f, 2.12f,
                      tex::WALLPAPER, glm::vec3(0.88f, 0.86f, 0.76f), 0.50f);
    level::wallAlongX(w, -2.25f, -12.75f, -10.25f, w.roomsCeiling, {}, 0.0f, 0.0f,
                      tex::WALLPAPER, glm::vec3(0.88f, 0.86f, 0.76f), 0.50f);
    level::add(w, {-11.55f, 0.48f, -3.12f}, {0.48f, 0.96f, 0.42f}, tex::METAL,
               glm::vec3(0.18f, 0.19f, 0.17f), 2.0f, 0.72f, 0.48f, 0.0f, true);
    level::add(w, {-11.55f, 1.05f, -3.34f}, {0.28f, 0.08f, 0.12f}, tex::METAL,
               glm::vec3(0.55f, 0.43f, 0.28f), 2.0f, 0.42f, 0.35f, 0.12f, false);
    Lamp hiddenLamp;
    hiddenLamp.pos = {-11.65f, 2.72f, -3.12f};
    hiddenLamp.color = {0.72f, 0.77f, 0.56f};
    hiddenLamp.power = 0.72f;
    hiddenLamp.seed = 19.4f;
    hiddenLamp.flicker = true;
    w.lamps.push_back(hiddenLamp);

    for (int i = 0; i < 10; ++i) {
        float x = -22.4f + (i % 5) * 5.0f;
        float z = (i / 5 == 0) ? -13.9f : 13.9f;
        level::add(w, {x, 0.012f, z}, {1.15f + (i % 3) * 0.45f, 0.008f, 0.42f},
                   tex::CONCRETE, glm::vec3(0.48f, 0.43f, 0.32f), 1.2f, 0.28f, 0.0f, 0.0f, false);
    }

    level::add(w, {-39.0f, -0.12f, 0.0f}, {30.0f, 0.24f, 30.0f}, tex::CARPET,
               glm::vec3(0.82f, 0.76f, 0.58f), 1.0f / 2.0f, 0.0f, 0.0f, 0.0f, false);
    level::add(w, {-39.0f, w.roomsCeiling + 0.10f, 0.0f}, {30.0f, 0.20f, 30.0f}, tex::CEILING,
               glm::vec3(0.91f, 0.89f, 0.80f), 1.0f / 0.60f, 0.0f, 0.0f, 0.0f, false);
    level::wallAlongZ(w, -54.0f, -15.0f, 15.0f, w.roomsCeiling, {}, 0.0f, 0.0f,
                      tex::WALLPAPER, glm::vec3(0.96f, 0.91f, 0.76f), 1.0f / 2.2f);
    level::wallAlongX(w, -15.0f, -54.0f, -24.0f, w.roomsCeiling, {}, 0.0f, 0.0f,
                      tex::WALLPAPER, glm::vec3(0.96f, 0.91f, 0.76f), 1.0f / 2.2f);
    level::wallAlongX(w, 15.0f, -54.0f, -24.0f, w.roomsCeiling, {}, 0.0f, 0.0f,
                      tex::WALLPAPER, glm::vec3(0.96f, 0.91f, 0.76f), 1.0f / 2.2f);
    level::wallAlongZ(w, -39.0f, -15.0f, 15.0f, w.roomsCeiling, {-7.5f, 7.5f}, 2.6f, 2.32f,
                      tex::WALLPAPER, glm::vec3(0.95f, 0.90f, 0.75f), 1.0f / 2.0f);
    level::wallAlongX(w, 0.0f, -54.0f, -24.0f, w.roomsCeiling, {-46.5f, -31.5f}, 2.6f, 2.32f,
                      tex::WALLPAPER, glm::vec3(0.95f, 0.90f, 0.75f), 1.0f / 2.0f);
    level::wallAlongZ(w, -47.0f, -15.0f, -2.2f, w.roomsCeiling, {-9.5f}, 2.0f, 2.25f,
                      tex::WALLPAPER, glm::vec3(0.96f, 0.91f, 0.76f), 1.0f / 2.0f);
    level::wallAlongZ(w, -31.0f, 2.2f, 15.0f, w.roomsCeiling, {8.5f}, 2.0f, 2.25f,
                      tex::WALLPAPER, glm::vec3(0.96f, 0.91f, 0.76f), 1.0f / 2.0f);

    for (int ix = 0; ix < 4; ++ix) {
        for (int iz = 0; iz < 3; ++iz) {
            float x = -50.0f + ix * 7.0f;
            float z = -10.0f + iz * 10.0f;
            level::add(w, {x, w.roomsCeiling - 0.06f, z}, {1.45f, 0.08f, 1.45f}, tex::CEILING,
                       glm::vec3(0.82f, 0.78f, 0.66f), 1.0f / 0.60f, 0.0f, 0.18f);
            Lamp l;
            l.pos = {x, w.roomsCeiling - 0.18f, z};
            l.color = {1.0f, 0.86f, 0.62f};
            l.power = 2.8f + ((ix + iz) % 3) * 0.35f;
            l.seed = ix * 1.7f + iz * 3.1f;
            l.flicker = (ix + iz) % 3 == 0;
            w.lamps.push_back(l);
        }
    }

    for (int i = 0; i < 7; ++i) {
        float x = -51.0f + i * 4.0f;
        level::add(w, {x, 0.014f, -13.2f}, {2.0f + (i % 2) * 0.7f, 0.008f, 0.72f},
                   tex::CARPET, glm::vec3(0.36f, 0.31f, 0.22f), 1.0f / 1.8f, 0.0f, 0.0f, 0.0f, false);
        level::add(w, {x + 1.1f, w.roomsCeiling - 0.28f, 13.2f}, {0.10f, 0.12f, 2.8f},
                   tex::METAL, glm::vec3(0.40f, 0.38f, 0.31f), 2.2f, 0.45f, 0.0f, 0.0f, false);
    }

    for (int i = 0; i < 4; ++i) {
        float x = -51.0f + i * 7.0f;
        level::add(w, {x, 0.92f, -13.65f}, {1.65f, 1.84f, 0.42f}, tex::METAL,
                   glm::vec3(0.28f, 0.29f, 0.27f), 2.0f, 0.62f, 0.45f, 0.0f, true);
        level::add(w, {x, 0.92f, -13.41f}, {1.47f, 1.62f, 0.035f}, tex::METAL,
                   glm::vec3(0.42f, 0.43f, 0.40f), 2.0f, 0.58f, 0.32f, 0.0f, false);
        for (int shelf = 0; shelf < 3; ++shelf) {
            level::add(w, {x, 0.40f + shelf * 0.47f, -13.36f}, {1.38f, 0.035f, 0.22f},
                       tex::METAL, glm::vec3(0.19f, 0.20f, 0.19f), 2.6f, 0.62f, 0.0f, 0.0f, false);
        }
    }

    for (int i = 0; i < 5; ++i) {
        float x = -50.0f + i * 5.6f;
        level::add(w, {x, 2.78f, -2.0f}, {4.8f, 0.16f, 0.36f}, tex::METAL,
                   glm::vec3(0.38f, 0.39f, 0.36f), 2.2f, 0.65f, 0.58f, 0.0f, false);
        level::add(w, {x, 2.78f, 2.4f}, {4.8f, 0.16f, 0.22f}, tex::METAL,
                   glm::vec3(0.38f, 0.39f, 0.36f), 2.2f, 0.65f, 0.58f, 0.0f, false);
        for (int clamp = 0; clamp < 3; ++clamp) {
            float cx = x - 1.6f + clamp * 1.6f;
            level::add(w, {cx, 2.86f, -2.0f}, {0.10f, 0.20f, 0.58f}, tex::METAL,
                       glm::vec3(0.20f, 0.21f, 0.20f), 2.2f, 0.55f, 0.7f, 0.0f, false);
        }
    }

    for (int i = 0; i < 6; ++i) {
        float x = -51.0f + i * 4.8f;
        level::add(w, {x, 0.015f, -5.6f + (i % 3) * 4.6f},
                   {1.4f + (i % 2) * 0.8f, 0.010f, 0.72f},
                   tex::CONCRETE, glm::vec3(0.27f, 0.25f, 0.20f), 0.6f, 0.12f, 0.0f, 0.0f, false);
    }

    for (int i = 0; i < 3; ++i) {
        float x = -50.0f + i * 10.0f;
        level::add(w, {x, 0.86f, 11.6f}, {1.25f, 1.72f, 0.48f}, tex::WOOD,
                   glm::vec3(0.30f, 0.24f, 0.16f), 1.7f, 0.72f, 0.0f, 0.0f, true);
        level::add(w, {x, 0.88f, 11.32f}, {1.05f, 1.50f, 0.035f}, tex::METAL,
                   glm::vec3(0.22f, 0.23f, 0.22f), 2.0f, 0.6f, 0.4f, 0.0f, false);
        level::add(w, {x, 1.78f, 11.27f}, {0.18f, 0.045f, 0.035f}, tex::METAL,
                   glm::vec3(0.76f, 0.62f, 0.34f), 2.0f, 0.38f, 0.0f, 0.0f, false);
    }

    const glm::vec3 ceilingDark(0.045f, 0.048f, 0.043f);

    level::addRot(w, {-29.3f, 0.78f, 8.2f}, {2.5f, 0.12f, 1.18f}, tex::WOOD,
                  glm::vec3(0.34f, 0.29f, 0.21f), 0.08f, 1.6f, 0.78f, 0.0f, 0.0f, true);
    for (int leg = 0; leg < 4; ++leg) {
        float sx = (leg % 2 == 0) ? -1.08f : 1.08f;
        float sz = (leg < 2) ? -0.44f : 0.44f;
        level::addRot(w, {-29.3f + sx, 0.38f, 8.2f + sz}, {0.075f, 0.72f, 0.075f},
                      tex::METAL, glm::vec3(0.18f, 0.19f, 0.18f), 0.08f, 2.4f, 0.52f, 0.58f, 0.0f, false);
    }
    level::addRot(w, {-29.1f, 1.12f, 7.85f}, {0.78f, 0.62f, 0.10f}, tex::METAL,
                  glm::vec3(0.11f, 0.15f, 0.16f), 0.08f, 1.0f, 0.18f, 0.18f, 0.0f, false);
    level::addRot(w, {-29.1f, 1.10f, 7.78f}, {0.67f, 0.49f, 0.018f}, tex::GLASS,
                  glm::vec3(0.33f, 0.60f, 0.52f), 0.08f, 1.0f, 0.15f, 0.12f, 0.62f, false);
    level::add(w, {-29.1f, 0.92f, 8.2f}, {0.12f, 0.18f, 0.12f}, tex::METAL,
               glm::vec3(0.20f, 0.21f, 0.20f), 2.0f, 0.46f, 0.64f, 0.0f, false);

    level::add(w, {-31.0f, 0.54f, 8.9f}, {0.72f, 0.12f, 0.72f}, tex::CARPET,
               glm::vec3(0.18f, 0.17f, 0.15f), 1.8f, 0.96f);
    level::add(w, {-31.0f, 1.08f, 9.20f}, {0.72f, 0.92f, 0.10f}, tex::CARPET,
               glm::vec3(0.15f, 0.14f, 0.12f), 1.8f, 0.96f);
    level::addCylinder(w, {-31.0f, 0.30f, 8.9f}, {0.09f, 0.46f, 0.09f}, glm::vec3(0.0f),
                       tex::METAL, glm::vec3(0.16f, 0.17f, 0.16f), 2.0f, 0.48f, 0.58f);
    for (int leg = 0; leg < 4; ++leg) {
        float sx = (leg % 2 == 0) ? -0.27f : 0.27f;
        float sz = (leg < 2) ? -0.27f : 0.27f;
        level::addCylinder(w, {-31.0f + sx, 0.26f, 8.9f + sz}, {0.055f, 0.48f, 0.055f},
                           glm::vec3(0.0f), tex::METAL, glm::vec3(0.15f, 0.16f, 0.15f), 2.0f, 0.48f, 0.58f);
    }
    level::add(w, {-30.45f, 0.91f, 8.12f}, {0.64f, 0.035f, 0.28f}, tex::CARDBOARD,
               glm::vec3(0.60f, 0.50f, 0.34f), 1.8f, 0.94f);
    level::addCylinder(w, {-28.20f, 0.94f, 8.35f}, {0.075f, 0.18f, 0.075f}, glm::vec3(0.0f),
                       tex::METAL, glm::vec3(0.08f, 0.10f, 0.11f), 2.0f, 0.30f, 0.35f);
    level::addSphere(w, {-28.20f, 1.08f, 8.35f}, {0.10f, 0.11f, 0.10f}, tex::GLASS,
                     glm::vec3(0.92f, 0.78f, 0.54f), 2.0f, 0.18f, 0.05f, 0.65f);

    for (int cabinet = 0; cabinet < 2; ++cabinet) {
        float x = -25.7f;
        float z = 4.3f + cabinet * 3.0f;
        level::add(w, {x, 1.08f, z}, {0.62f, 2.16f, 1.08f}, tex::METAL,
                   glm::vec3(0.27f, 0.29f, 0.27f), 2.0f, 0.68f, 0.42f, 0.0f, true);
        for (int shelf = 0; shelf < 4; ++shelf) {
            level::add(w, {x - 0.33f, 0.32f + shelf * 0.48f, z},
                       {0.025f, 0.035f, 0.86f}, tex::METAL,
                       glm::vec3(0.12f, 0.13f, 0.12f), 2.4f, 0.58f, 0.5f, 0.0f, false);
        }
        level::add(w, {x - 0.34f, 1.72f, z - 0.30f}, {0.025f, 0.10f, 0.08f},
                   tex::METAL, glm::vec3(0.72f, 0.58f, 0.36f), 2.0f, 0.36f, 0.0f, 0.0f, false);
    }

    for (int crate = 0; crate < 3; ++crate) {
        float x = -33.2f + crate * 1.05f;
        level::addRot(w, {x, 0.42f, 12.0f - (crate % 2) * 0.85f},
                      {0.86f, 0.84f, 0.78f}, tex::CARDBOARD,
                      glm::vec3(0.84f, 0.78f, 0.61f), (crate - 1) * 0.12f, 1.4f, 0.96f, 0.0f, 0.0f, true);
        level::addRot(w, {x, 0.86f, 12.0f - (crate % 2) * 0.85f},
                      {0.88f, 0.035f, 0.80f}, tex::CARDBOARD,
                      glm::vec3(0.74f, 0.66f, 0.49f), (crate - 1) * 0.12f, 1.4f, 0.96f, 0.0f, 0.0f, false);
    }


    const glm::vec3 dampTint(0.88f, 0.92f, 0.82f);
    for (int i = 0; i < 10; ++i) {
        float x = -52.0f + (i % 5) * 5.4f;
        float z = (i / 5 == 0) ? -12.2f : 12.2f;
        float width = 1.2f + (i % 3) * 0.55f;
        level::add(w, {x, 0.014f, z}, {width, 0.010f, 0.92f + (i % 2) * 0.38f},
                   tex::MOLD, dampTint, 0.8f, 0.96f, 0.0f, 0.0f, false);
    }

    for (int i = 0; i < 5; ++i) {
        float x = -49.0f + i * 5.8f;
        level::add(w, {x, 0.018f, -5.8f + (i % 2) * 11.6f},
                   {2.8f, 0.012f, 1.65f}, tex::RUBBER,
                   glm::vec3(0.88f), 1.25f, 0.88f, 0.0f, 0.0f, false);
    }

    for (int i = 0; i < 8; ++i) {
        float z = -12.8f + i * 3.6f;
        float y = 0.46f + (i % 3) * 0.54f;
        float height = 0.42f + (i % 4) * 0.28f;
        float x = (i % 2 == 0) ? -53.86f : -24.12f;
        level::add(w, {x, y, z}, {0.025f, height, 0.75f + (i % 3) * 0.36f},
                   tex::MOLD, dampTint, 1.0f, 0.98f, 0.0f, 0.0f, false);
    }

    for (int i = 0; i < 6; ++i) {
        float x = -50.5f + i * 4.4f;
        level::add(w, {x, 0.015f, -0.4f + (i % 2) * 1.1f},
                   {0.82f, 0.009f, 0.12f}, tex::METAL,
                   glm::vec3(0.30f, 0.31f, 0.28f), 2.2f, 0.62f, 0.62f, 0.0f, false);
    }
    const glm::vec3 wireDark(0.075f, 0.078f, 0.070f);
    const glm::vec3 holes[3] = {{-44.5f, 3.02f, -7.0f}, {-32.0f, 3.02f, 7.2f}, {-50.5f, 3.02f, 3.2f}};
    for (int i = 0; i < 3; ++i) {
        level::add(w, holes[i], {1.10f, 0.035f, 1.10f}, tex::METAL,
                   ceilingDark, 2.0f, 0.92f, 0.0f, 0.0f, false);
        level::add(w, {holes[i].x + 0.18f, 2.38f, holes[i].z - 0.16f},
                   {0.025f, 1.18f, 0.025f}, tex::METAL, wireDark, 2.0f, 0.92f, 0.0f, 0.0f, false);
        level::add(w, {holes[i].x - 0.12f, 2.02f, holes[i].z + 0.16f},
                   {0.025f, 0.46f, 0.025f}, tex::METAL, wireDark, 2.0f, 0.92f, 0.0f, 0.0f, false);
        level::add(w, {holes[i].x + 0.18f, 1.74f, holes[i].z - 0.16f},
                   {0.12f, 0.05f, 0.12f}, tex::METAL,
                   glm::vec3(0.60f, 0.18f, 0.055f), 2.0f, 0.42f, 0.0f, 0.28f, false);
    }

    w.map = MAP_BACKROOMS;
    w.name = MAP_INFO[MAP_BACKROOMS].name;
    w.spawn = {-50.0f, 1.70f, -9.5f};
    w.spawnYaw = 0.0f;
    w.exitPos = {4.65f, 1.2f, 0.0f};
    w.exitRadius = 1.25f;
    w.doorPos = {6.0f, 0.0f, 0.0f};
    w.doorAxis = 0.0f;
    w.doorWidth = 3.0f;
    w.doorHeight = 2.45f;
    w.fogColor = {0.33f, 0.29f, 0.19f};
    w.fogDensity = 0.029f;
    w.farPlane = 90.0f;
    w.hasWater = false;
    w.partSpots = {
        {-50.2f, 0.30f, -10.5f}, {-44.0f, 0.30f, -8.8f},
        {-35.6f, 0.30f, -11.6f}, {-28.5f, 0.30f, 9.8f},
        {-18.375f, 0.30f, -13.125f}, {-14.625f, 0.30f, -5.625f},
        {-7.125f, 0.30f, -13.125f}, {0.375f, 0.30f, -13.125f}
    };
    w.batterySpots = {
        {-48.0f, 0.28f, 8.0f}, {-30.5f, 0.28f, -7.0f}, {-10.875f, 0.28f, 1.875f}
    };
    w.monsterSpots.clear();
    const glm::vec3 safeMonsterCells[] = {
        {-18.375f, 0.0f, -5.625f}, {-14.625f, 0.0f, 9.375f},
        {-7.125f, 0.0f, 5.625f}, {0.375f, 0.0f, -5.625f},
        {-18.375f, 0.0f, 13.125f}, {0.375f, 0.0f, 9.375f}
    };
    uint32_t monsterRng = seed ^ 0xA511E9B3u;
    if (monsterRng == 0u) monsterRng = 7u;
    int monsterOrder[6] = {0, 1, 2, 3, 4, 5};
    for (int i = 0; i < 4; ++i) {
        int pick = i + (int)(level::wrand(monsterRng) % (uint32_t)(6 - i));
        std::swap(monsterOrder[i], monsterOrder[pick]);
        w.monsterSpots.push_back({i % 2, safeMonsterCells[monsterOrder[i]]});
    }
    return w;
}

// The pool map keeps the pool wing while the backrooms map is maze-only.
inline World buildPoolrooms() {
    World w;
    w.map = MAP_POOL;
    w.name = MAP_INFO[MAP_POOL].name;
    w.hasWater = true;
    w.spawn = {17.0f, 1.70f, 23.8f};
    w.spawnYaw = -1.5707963f;
    w.exitPos = {76.5f, 1.2f, 0.0f};
    w.exitRadius = 1.35f;
    w.doorPos = {80.0f, 0.0f, 0.0f};
    w.doorAxis = 0.0f;
    w.doorWidth = 3.6f;
    w.doorHeight = 2.65f;
    w.fogColor = {0.105f, 0.100f, 0.066f};
    w.fogDensity = 0.0085f;
    w.farPlane = 150.0f;
    w.waterLevel = 0.0f;
    w.waterBounds = {-36.0f, -14.0f, 36.0f, 22.0f};
    w.roomsCeiling = 11.0f;
    w.poolCeiling = 11.0f;

    const glm::vec3 tileTint(0.58f, 0.57f, 0.45f);
    const glm::vec3 basinTint(0.34f, 0.45f, 0.39f);
    const glm::vec3 trimTint(0.28f, 0.30f, 0.25f);
    const float wallUV = 0.40f;
    const float floorUV = 0.40f;
    const float ceilUV = 1.666667f;

    auto slab = [&](float x0, float z0, float x1, float z1, float top,
                    int material, glm::vec3 tint, float uv, float rough) {
        if (x1 <= x0 || z1 <= z0) return;
        level::add(w, {(x0 + x1) * 0.5f, top - 0.12f, (z0 + z1) * 0.5f},
                   {x1 - x0, 0.24f, z1 - z0}, material, tint, uv, rough, 0.0f, 0.0f, false);
    };

    slab(-46.0f, -26.0f, 80.0f, -14.0f, 0.0f, tex::TILE, tileTint, floorUV, 0.42f);
    slab(-46.0f, 14.0f, 80.0f, 18.0f, 0.0f, tex::TILE, tileTint, floorUV, 0.42f);
    slab(-46.0f, 22.0f, 80.0f, 26.0f, 0.0f, tex::TILE, tileTint, floorUV, 0.42f);
    slab(-46.0f, 18.0f, -36.0f, 22.0f, 0.0f, tex::TILE, tileTint, floorUV, 0.42f);
    slab(36.0f, 18.0f, 80.0f, 22.0f, 0.0f, tex::TILE, tileTint, floorUV, 0.42f);
    slab(-46.0f, -14.0f, -36.0f, 14.0f, 0.0f, tex::TILE, tileTint, floorUV, 0.42f);
    slab(34.0f, -14.0f, 80.0f, 14.0f, 0.0f, tex::TILE, tileTint, floorUV, 0.42f);
    slab(-36.0f, 18.0f, 36.0f, 22.0f, -1.2f, tex::TILE, tileTint, floorUV, 0.42f);

    level::add(w, {0.0f, -0.60f, 18.0f}, {72.0f, 1.20f, 0.30f},
               tex::TILE, tileTint, wallUV, 0.46f, 0.0f, 0.0f, true);
    level::add(w, {0.0f, -0.60f, 22.0f}, {72.0f, 1.20f, 0.30f},
               tex::TILE, tileTint, wallUV, 0.46f, 0.0f, 0.0f, true);
    level::add(w, {-36.0f, -0.60f, 20.0f}, {0.30f, 1.20f, 4.0f},
               tex::TILE, tileTint, wallUV, 0.46f, 0.0f, 0.0f, true);
    level::add(w, {36.0f, -0.60f, 20.0f}, {0.30f, 1.20f, 4.0f},
               tex::TILE, tileTint, wallUV, 0.46f, 0.0f, 0.0f, true);

    for (int i = 0; i < 34; ++i) {
        float x0 = -34.0f + i * 2.0f;
        float x1 = x0 + 2.0f;
        float x = (x0 + x1) * 0.5f;
        float t = (x + 34.0f) / 68.0f;
        float floorY = -0.80f - 2.60f * t;
        level::add(w, {x, floorY - 0.07f, 0.0f}, {2.02f, 0.14f, 28.0f},
                   tex::POOLTILE, basinTint, floorUV, 0.34f, 0.0f, 0.0f, false);

        float wallHeight = -floorY;
        level::add(w, {x, floorY * 0.5f, -14.0f}, {2.02f, wallHeight, 0.22f},
                   tex::TILE, tileTint, wallUV, 0.46f, 0.0f, 0.0f, false);
        level::add(w, {x, floorY * 0.5f, 14.0f}, {2.02f, wallHeight, 0.22f},
                   tex::TILE, tileTint, wallUV, 0.46f, 0.0f, 0.0f, false);
    }
    level::add(w, {34.0f, -1.70f, 0.0f}, {0.22f, 3.40f, 28.0f},
               tex::TILE, tileTint, wallUV, 0.46f, 0.0f, 0.0f, false);

    for (int i = 0; i < 8; ++i) {
        float x0 = -36.0f + i * 0.25f;
        float x1 = x0 + 0.25f;
        float y = -0.80f * ((x0 + x1) * 0.5f + 36.0f) / 2.0f;
        slab(x0, -14.0f, x1, 14.0f, y, tex::POOLTILE, basinTint, floorUV, 0.38f);
    }

    level::wallAlongX(w, -26.0f, -46.0f, 80.0f, 11.0f, {}, 0.0f, 0.0f,
                      tex::TILE, tileTint, wallUV, 0.48f);
    level::wallAlongX(w, 26.0f, -46.0f, 80.0f, 11.0f, {}, 0.0f, 0.0f,
                      tex::TILE, tileTint, wallUV, 0.48f);
    level::wallAlongZ(w, -46.0f, -26.0f, 26.0f, 11.0f, {}, 0.0f, 0.0f,
                      tex::TILE, tileTint, wallUV, 0.48f);
    level::wallAlongZ(w, 80.0f, -26.0f, 26.0f, 11.0f, {0.0f}, 3.6f, 2.65f,
                      tex::TILE, tileTint, wallUV, 0.48f);

    level::add(w, {17.0f, 11.12f, 0.0f}, {126.0f, 0.24f, 52.0f},
               tex::CEILING, glm::vec3(0.88f, 0.84f, 0.70f),
               ceilUV, 0.94f, 0.0f, 0.0f, false);

    const glm::vec3 columnTint(0.62f, 0.60f, 0.47f);
    const glm::vec3 columns[3] = {
        {-40.0f, 5.5f, -19.0f},
        {-40.0f, 5.5f, 0.0f},
        {0.0f, 5.5f, -20.0f}
    };
    for (const auto& p : columns) {
        level::add(w, p, {1.2f, 11.0f, 1.2f}, tex::TILE,
                   columnTint, wallUV, 0.40f, 0.0f, 0.0f, true);
    }
    float basinSupportFloor = -0.80f - 2.60f * ((30.0f + 34.0f) / 68.0f);
    level::add(w, {30.0f, (11.0f + basinSupportFloor) * 0.5f, -5.0f},
               {1.2f, 11.0f - basinSupportFloor, 1.2f}, tex::TILE,
               columnTint, wallUV, 0.40f, 0.0f, 0.0f, true);

    for (int ix = 0; ix < 5; ++ix) {
        float x = -34.0f + ix * 25.5f;
        for (int iz = 0; iz < 3; ++iz) {
            float z = -18.0f + iz * 18.0f;
            level::add(w, {x, 10.88f, z}, {1.70f, 0.12f, 0.56f},
                       tex::METAL, trimTint, 1.0f, 0.66f, 0.28f, 0.0f, false);
            level::add(w, {x, 10.77f, z}, {1.34f, 0.035f, 0.12f},
                       tex::GLASS, glm::vec3(0.98f, 0.88f, 0.67f),
                       1.0f, 0.16f, 0.0f, 3.0f, false);
            Lamp lamp;
            lamp.pos = {x, 10.55f, z};
            lamp.color = {1.0f, 0.86f, 0.62f};
            lamp.power = 24.0f;
            lamp.seed = 21.0f + ix * 3.7f + iz * 8.1f;
            lamp.flicker = ((ix + iz * 2) % 7) == 4;
            w.lamps.push_back(lamp);
        }
    }

    for (int rung = 0; rung < 5; ++rung) {
        float y = 0.20f + rung * 0.38f;
        level::add(w, {25.0f, y, 14.6f}, {2.0f, 0.055f, 0.055f},
                   tex::METAL, glm::vec3(0.46f, 0.49f, 0.43f), 2.0f, 0.28f, 0.76f, 0.0f, false);
    }
    for (float x : {-0.55f, 0.55f}) {
        level::add(w, {25.0f + x, 0.70f, 14.0f}, {0.055f, 1.60f, 0.055f},
                   tex::METAL, glm::vec3(0.40f, 0.43f, 0.38f), 2.0f, 0.28f, 0.76f, 0.0f, false);
    }

    Box water;
    water.pos = {0.0f, 0.0f, 0.0f};
    water.scale = {68.0f, 0.03f, 28.0f};
    water.mat = tex::POOLTILE;
    water.color = glm::vec3(1.0f);
    water.uv = 0.40f;
    water.rough = 0.12f;
    water.collide = false;
    water.water = true;
    w.boxes.push_back(water);

    Box lazyRiver;
    lazyRiver.pos = {0.0f, 0.0f, 20.0f};
    lazyRiver.scale = {72.0f, 0.03f, 4.0f};
    lazyRiver.mat = tex::POOLTILE;
    lazyRiver.color = glm::vec3(1.0f);
    lazyRiver.uv = 0.40f;
    lazyRiver.rough = 0.12f;
    lazyRiver.collide = false;
    lazyRiver.water = true;
    w.boxes.push_back(lazyRiver);

    auto addBlocker = [&](glm::vec3 pos, glm::vec3 size) {
        Box b;
        b.pos = pos;
        b.scale = size;
        b.collide = true;
        w.blockers.push_back(b);
    };
    addBlocker({0.0f, 0.48f, -14.0f}, {68.0f, 0.96f, 0.48f});
    addBlocker({0.0f, 0.48f, 14.0f}, {68.0f, 0.96f, 0.48f});
    addBlocker({34.0f, 0.48f, 0.0f}, {0.48f, 0.96f, 28.0f});

    w.partSpots = {
        {-40.0f, 0.30f, -20.0f}, {-28.0f, 0.30f, 20.0f},
        {-5.0f, 0.30f, 22.0f}, {20.0f, 0.30f, 22.0f},
        {42.0f, 0.30f, 20.0f}, {68.0f, 0.30f, -20.0f},
        {62.0f, 0.30f, 12.0f}, {4.0f, -1.70f, 0.0f}
    };
    w.batterySpots = {
        {-41.0f, 0.28f, 8.0f}, {42.0f, 0.28f, 20.0f},
        {2.0f, -1.80f, 0.0f}
    };
    w.monsterSpots = {
        {0, {-23.0f, 0.0f, 3.0f}},
        {1, {18.0f, -2.2f, 3.0f}},
        {0, {54.0f, 0.0f, -18.0f}}
    };
    return w;
}
inline World buildNeighborhood();   // defined in neighborhood.hpp

inline World buildWorld(int map, uint32_t seed = 20261212u) {
    if (map == MAP_POOL) return buildPoolrooms();
    if (map == MAP_NEIGHBORHOOD) return buildNeighborhood();
    return buildBackrooms(seed);
}

#include "neighborhood.hpp"

// ------------------------------------------------------------ world queries --
inline float World::floorAt(float x, float z) const {
    if (map != MAP_POOL) return 0.0f;
    if (x > -36.0f && x < 36.0f && z > 18.0f && z < 22.0f) return -1.2f;
    if (x >= -34.0f && x <= 34.0f && z >= -14.0f && z <= 14.0f) {
        float t = std::clamp((x + 34.0f) / 68.0f, 0.0f, 1.0f);
        return -0.80f - 2.60f * t;
    }
    if (x >= -36.0f && x < -34.0f && z >= -14.0f && z <= 14.0f) {
        return -0.80f * std::clamp((x + 36.0f) / 2.0f, 0.0f, 1.0f);
    }
    return 0.0f;
}

inline bool World::waterAt(float x, float z) const {
    if (map != MAP_POOL || !hasWater) return false;
    bool basin = x >= -34.0f && x <= 34.0f && z >= -14.0f && z <= 14.0f;
    bool lazyRiver = x > -36.0f && x < 36.0f && z > 18.0f && z < 22.0f;
    return basin || lazyRiver;
}

inline bool World::inPool(float x) const {
    return map == MAP_POOL;
}

inline glm::vec3 World::fogColorAt(float x) const {
    if (map == MAP_NEIGHBORHOOD) return fogColor;
    if (map == MAP_POOL) return {0.105f, 0.100f, 0.066f};
    return {0.33f, 0.29f, 0.19f};
}

inline float World::fogDensityAt(float x) const {
    if (map == MAP_NEIGHBORHOOD) return fogDensity;
    if (map == MAP_POOL) return 0.0085f;
    return 0.029f;
}
