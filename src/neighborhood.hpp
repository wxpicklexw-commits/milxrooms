#pragma once
#include "world.hpp"

// Level 03: the Neighborhood. A 300 m street at true scale: houses with porches
// and garages, parked cars, trees, fences, streetlights, power lines and a night
// sky. No imported meshes or textures; every prop is built from boxes.
inline World buildNeighborhood() {
    using namespace level;
    World w;
    uint32_t rng = 8081u;

    const float ROAD = 9.0f;
    const float LEN = 300.0f;

    w.map = MAP_NEIGHBORHOOD;
    w.name = MAP_INFO[MAP_NEIGHBORHOOD].name;
    w.spawn = {0.0f, 1.70f, -138.0f};
    w.spawnYaw = 1.5707963f;   // faces +z, down the street
    w.exitPos = {0.0f, 1.2f, 149.0f};
    w.exitRadius = 1.0f;
    w.doorPos = {0.0f, 0.0f, 148.4f};
    w.doorAxis = 1.0f;
    w.doorWidth = 3.6f;
    w.doorHeight = 3.0f;
    w.fogColor = {0.07f, 0.10f, 0.16f};
    w.fogDensity = 0.012f;
    w.farPlane = 200.0f;
    w.hasWater = false;

    const glm::vec3 white(1.0f);

    // ---- ground -----------------------------------------------------------
    add(w, {0.0f, -0.10f, 0.0f}, {ROAD, 0.20f, LEN}, tex::ASPHALT, white, 1.0f / 6.0f, 0.95f, 0.0f, 0.0f, false);
    add(w, {-(ROAD * 0.5f + 1.25f), 0.0f, 0.0f}, {2.5f, 0.06f, LEN}, tex::CONCRETE, white, 1.0f / 2.6f, 0.90f, 0.0f, 0.0f, false);
    add(w, {ROAD * 0.5f + 1.25f, 0.0f, 0.0f}, {2.5f, 0.06f, LEN}, tex::CONCRETE, white, 1.0f / 2.6f, 0.90f, 0.0f, 0.0f, false);
    add(w, {-(ROAD * 0.5f + 15.2f), -0.02f, 0.0f}, {27.0f, 0.04f, LEN}, tex::GRASS, white, 1.0f / 4.5f, 0.98f, 0.0f, 0.0f, false);
    add(w, {ROAD * 0.5f + 15.2f, -0.02f, 0.0f}, {27.0f, 0.04f, LEN}, tex::GRASS, white, 1.0f / 4.5f, 0.98f, 0.0f, 0.0f, false);
    for (int sx = -1; sx <= 1; sx += 2) {
        add(w, {sx * (ROAD * 0.5f + 0.11f), 0.07f, 0.0f}, {0.22f, 0.14f, LEN}, tex::CONCRETE,
            glm::vec3(0.85f), 1.0f / 2.6f, 0.88f, 0.0f, 0.0f, false);
    }
    for (float z = -144.0f; z < 144.0f; z += 12.0f) {
        add(w, {0.0f, 0.012f, z}, {0.16f, 0.02f, 4.2f}, tex::CONCRETE,
            glm::vec3(0.78f, 0.76f, 0.58f), 2.0f, 0.85f, 0.0f, 0.0f, false);
    }

    // Crosswalk close to the spawn point, so the street reads at first sight.
    for (int i = 0; i < 6; ++i) {
        add(w, {0.0f, 0.014f, -134.0f + i * 1.05f}, {8.6f, 0.02f, 0.55f}, tex::CONCRETE,
            glm::vec3(0.92f, 0.90f, 0.76f), 2.4f, 0.8f, 0.0f, 0.0f, false);
    }

    // Road furniture.
    add(w, {2.9f, 0.016f, -100.0f}, {0.68f, 0.02f, 0.68f}, tex::METAL, glm::vec3(0.24f), 2.0f, 0.6f, 0.5f, 0.0f, false);
    add(w, {-2.9f, 0.016f, 24.0f}, {0.68f, 0.02f, 0.68f}, tex::METAL, glm::vec3(0.24f), 2.0f, 0.6f, 0.5f, 0.0f, false);
    for (int i = 0; i < 3; ++i) {
        float z = -110.0f + i * 96.0f;
        add(w, {4.58f, 0.02f, z}, {0.46f, 0.02f, 0.82f}, tex::METAL, glm::vec3(0.20f), 2.4f, 0.5f, 0.55f, 0.0f, false);
        add(w, {-4.58f, 0.02f, z + 31.0f}, {0.46f, 0.02f, 0.82f}, tex::METAL, glm::vec3(0.20f), 2.4f, 0.5f, 0.55f, 0.0f, false);
    }

    // ---- houses -----------------------------------------------------------
    const int sidingMats[4] = {tex::SIDING, tex::SIDING, tex::CONCRETE, tex::SIDING};
    const glm::vec3 sidingCols[4] = {
        {0.92f, 0.90f, 0.84f}, {0.80f, 0.76f, 0.68f},
        {0.62f, 0.64f, 0.62f}, {0.64f, 0.70f, 0.74f},
    };
    int houseIndex = 0;
    for (float z = -132.0f; z <= 132.0f; z += 30.0f, ++houseIndex) {
        for (int sx = -1; sx <= 1; sx += 2) {
            const float frontX = sx * (ROAD * 0.5f + 8.5f);
            const float bodyW = 12.0f, bodyD = 11.4f;
            const bool twoStory = (houseIndex % 2) == 1;
            const float bodyH = twoStory ? 7.4f : 5.4f;
            const float cx = frontX + sx * (bodyW * 0.5f);
            const int mi = (houseIndex + (sx > 0 ? 1 : 0)) % 4;
            const glm::vec3 col = sidingCols[mi];
            const float faceX = frontX + sx * 0.055f;

            add(w, {cx, bodyH * 0.5f, z}, {bodyW, bodyH, bodyD}, sidingMats[mi], col,
                1.0f / 3.0f, 0.86f, 0.0f, 0.0f, true);

            // Foundation and crisp roof layers with a fascia board.
            add(w, {frontX - sx * 0.02f, 0.09f, z}, {0.20f, 0.18f, bodyD}, tex::CONCRETE,
                glm::vec3(0.44f, 0.43f, 0.40f), 2.0f, 0.9f);
            add(w, {cx, bodyH + 0.16f, z}, {bodyW + 1.2f, 0.32f, bodyD + 1.0f}, tex::ROOF,
                glm::vec3(0.86f), 1.0f / 2.2f, 0.92f);
            add(w, {cx, bodyH + 0.44f, z}, {bodyW * 0.72f, 0.24f, bodyD * 0.86f}, tex::ROOF,
                glm::vec3(0.82f), 1.0f / 2.2f, 0.92f);
            add(w, {cx, bodyH + 0.68f, z}, {0.38f, 0.26f, bodyD * 0.78f}, tex::ROOF,
                glm::vec3(0.78f), 1.0f / 2.2f, 0.92f);
            add(w, {frontX - sx * 0.46f, bodyH + 0.04f, z}, {0.12f, 0.26f, bodyD + 1.0f},
                tex::WOOD, glm::vec3(0.55f), 1.4f, 0.8f);
            add(w, {faceX - sx * 0.10f, bodyH * 0.5f, z + 5.45f}, {0.09f, bodyH, 0.09f},
                tex::METAL, glm::vec3(0.66f), 2.4f, 0.5f, 0.4f, 0.0f, false);

            // Chimney on the taller houses.
            if (twoStory) {
                add(w, {cx + 3.4f, bodyH + 1.45f, z - 2.6f}, {0.82f, 1.90f, 0.82f}, tex::BRICK,
                    glm::vec3(0.72f, 0.48f, 0.38f), 1.4f, 0.92f);
                add(w, {cx + 3.4f, bodyH + 2.45f, z - 2.6f}, {0.94f, 0.14f, 0.94f}, tex::CONCRETE,
                    glm::vec3(0.54f), 2.0f, 0.9f);
            }

            // Ground floor windows. The third one sits clear of the door.
            const float winZ[3] = {z - 4.2f, z - 1.7f, z + 4.4f};
            const bool garage = (houseIndex % 3) == 0 && sx < 0;
            for (int wi = 0; wi < 3; ++wi) {
                if (garage && wi == 0) continue;
                const bool lit = frand(rng) < (wi == 1 ? 0.78f : 0.58f);
                float y = 2.35f;
                add(w, {faceX, y, winZ[wi]}, {0.10f, 1.30f, 1.15f}, tex::GLASS,
                                            lit ? glm::vec3(1.0f, 0.78f, 0.46f) : glm::vec3(0.48f, 0.61f, 0.66f),
                        1.0f, lit ? 0.5f : 0.12f, lit ? 0.0f : 0.50f, lit ? 1.55f : 0.0f, false);
                add(w, {faceX - sx * 0.03f, 1.68f, winZ[wi]}, {0.22f, 0.07f, 1.34f}, tex::CONCRETE,
                    glm::vec3(0.88f), 2.4f, 0.85f, 0.0f, 0.0f, false);
                if ((houseIndex + wi) % 2 == 0) {
                    add(w, {faceX + sx * 0.02f, y, winZ[wi] - 0.66f}, {0.09f, 1.34f, 0.22f}, tex::WOOD,
                        glm::vec3(0.30f, 0.34f, 0.31f), 1.4f, 0.8f);
                    add(w, {faceX + sx * 0.02f, y, winZ[wi] + 0.66f}, {0.09f, 1.34f, 0.22f}, tex::WOOD,
                        glm::vec3(0.30f, 0.34f, 0.31f), 1.4f, 0.8f);
                }
            }

            // Second storey windows.
            if (twoStory) {
                for (int wi = 0; wi < 3; ++wi) {
                    float wz = z - 4.2f + wi * 2.6f;
                    const bool lit = frand(rng) < 0.50f;
                    add(w, {faceX, 5.85f, wz}, {0.10f, 1.16f, 1.10f}, tex::GLASS,
                        lit ? glm::vec3(1.0f, 0.76f, 0.44f) : glm::vec3(0.48f, 0.61f, 0.66f),
                        1.0f, lit ? 0.5f : 0.12f, lit ? 0.0f : 0.50f, lit ? 1.10f : 0.0f, false);
                    add(w, {faceX - sx * 0.03f, 5.23f, wz}, {0.22f, 0.07f, 1.28f}, tex::CONCRETE,
                        glm::vec3(0.88f), 2.4f, 0.85f, 0.0f, 0.0f, false);
                }
            }

            // Garage door on one side of the street.
            if (garage) {
                add(w, {faceX + sx * 0.02f, 1.22f, z - 5.2f}, {0.16f, 2.40f, 3.42f}, tex::METAL,
                    glm::vec3(0.16f, 0.18f, 0.19f), 1.6f, 0.42f, 0.32f);
                for (int slat = 0; slat < 4; ++slat) {
                    add(w, {faceX - sx * 0.07f, 0.42f + slat * 0.56f, z - 5.2f},
                        {0.06f, 0.045f, 3.30f}, tex::METAL, glm::vec3(0.36f, 0.38f, 0.38f),
                        2.0f, 0.4f, 0.55f, 0.0f, false);
                }
            }

            // Door, step and porch.
            add(w, {faceX, 1.10f, z + 1.2f}, {0.16f, 2.20f, 1.10f}, tex::WOOD,
                glm::vec3(0.72f, 0.32f, 0.22f), 1.0f / 1.2f, 0.80f);
            add(w, {faceX - sx * 0.05f, 1.24f, z + 1.2f}, {0.05f, 0.30f, 0.10f}, tex::METAL,
                glm::vec3(0.86f, 0.70f, 0.36f), 3.0f, 0.3f, 0.8f, 0.0f, false);
            add(w, {faceX - sx * 0.10f, 2.44f, z + 2.05f}, {0.05f, 0.18f, 0.30f}, tex::METAL,
                glm::vec3(0.62f, 0.58f, 0.46f), 2.4f, 0.6f, 0.4f, 0.0f, false);
            add(w, {frontX - sx * 0.75f, 0.10f, z + 1.2f}, {1.5f, 0.18f, 2.2f}, tex::CONCRETE,
                glm::vec3(0.9f), 1.0f / 2.6f, 0.90f, 0.0f, 0.0f, false);
            add(w, {frontX - sx * 0.25f, 0.05f, z + 1.2f}, {1.5f, 0.12f, 0.5f}, tex::CONCRETE,
                glm::vec3(0.9f), 1.0f / 2.6f, 0.90f, 0.0f, 0.0f, false);

            // Porch canopy and posts.
            add(w, {frontX - sx * 1.00f, 2.92f, z + 1.2f}, {2.3f, 0.16f, 3.3f}, tex::ROOF,
                glm::vec3(0.82f), 1.0f / 2.2f, 0.92f);
            for (int p = 0; p < 2; ++p) {
                add(w, {frontX - sx * 2.05f, 1.42f, z + 0.05f + p * 2.35f},
                    {0.14f, 2.84f, 0.14f}, tex::SIDING, glm::vec3(0.88f, 0.86f, 0.80f),
                    2.4f, 0.8f);
            }
            add(w, {frontX - sx * 2.28f, 2.64f, z + 1.2f}, {0.20f, 0.20f, 0.20f}, tex::TILE,
                glm::vec3(1.0f, 0.90f, 0.70f), 1.0f, 0.55f, 0.0f, 1.4f, false);
            Lamp pl;
            pl.pos = {frontX - sx * 2.28f, 2.64f, z + 1.2f};
            pl.color = {1.0f, 0.78f, 0.50f};
            pl.power = 6.0f;
            pl.seed = frand(rng) * 10.0f;
            pl.flicker = frand(rng) < 0.2f;
            w.lamps.push_back(pl);

            // Walkway, driveway, mailbox, hedge and porch chairs.
            add(w, {frontX - sx * 3.30f, 0.035f, z + 1.2f}, {6.4f, 0.03f, 1.15f}, tex::CONCRETE,
                glm::vec3(0.92f), 1.0f / 2.6f, 0.90f, 0.0f, 0.0f, false);
            add(w, {frontX - sx * 3.4f, 0.02f, z - 5.2f}, {7.5f, 0.03f, 3.6f}, tex::CONCRETE,
                glm::vec3(0.92f), 1.0f / 2.6f, 0.90f, 0.0f, 0.0f, false);
            if (houseIndex % 2 == 0) {
                add(w, {frontX - sx * 7.05f, 0.55f, z + 1.2f}, {0.10f, 1.02f, 0.10f}, tex::WOOD,
                    glm::vec3(0.62f, 0.56f, 0.44f), 2.0f, 0.8f);
                add(w, {frontX - sx * 7.05f, 1.10f, z + 1.2f}, {0.36f, 0.30f, 0.52f}, tex::METAL,
                    glm::vec3(0.26f, 0.30f, 0.32f), 2.0f, 0.45f, 0.4f);
            }
            if (houseIndex % 3 != 0) {
                add(w, {frontX - sx * 0.7f, 0.32f, z - 4.6f}, {1.0f, 0.62f, 2.4f}, tex::GRASS,
                    glm::vec3(0.22f, 0.38f, 0.20f), 1.6f, 0.95f);
            }
            if (houseIndex % 4 == 1) {
                // Front porch chair.
                add(w, {frontX - sx * 1.55f, 0.46f, z + 2.6f}, {0.52f, 0.08f, 0.50f}, tex::WOOD,
                    glm::vec3(0.56f, 0.40f, 0.24f), 1.6f, 0.75f);
                add(w, {frontX - sx * 1.55f, 0.72f, z + 2.86f}, {0.52f, 0.48f, 0.07f}, tex::WOOD,
                    glm::vec3(0.56f, 0.40f, 0.24f), 1.6f, 0.75f);
            }

            // Garden lamp at the walkway.
            if (houseIndex < 2) {
                for (int g = 0; g < 2; ++g) {
                    float gz = z + 0.15f + g * 2.2f;
                    add(w, {frontX - sx * 6.55f, 0.28f, gz}, {0.07f, 0.56f, 0.07f}, tex::METAL,
                        glm::vec3(0.26f), 3.0f, 0.5f, 0.5f);
                    add(w, {frontX - sx * 6.55f, 0.60f, gz}, {0.15f, 0.18f, 0.15f}, tex::TILE,
                        glm::vec3(1.0f, 0.80f, 0.52f), 2.0f, 0.4f, 0.0f, 0.9f);
                    if (g == 0) {
                        Lamp gl;
                        gl.pos = {frontX - sx * 6.55f, 0.70f, gz};
                        gl.color = {1.0f, 0.72f, 0.42f};
                        gl.power = 1.30f;
                        gl.seed = frand(rng) * 10.0f;
                        gl.flicker = false;
                        w.lamps.push_back(gl);
                    }
                }
            }
        }
    }

    // ---- streetlights -----------------------------------------------------
    int lampIndex = 0;
    for (float z = -135.0f; z <= 135.0f; z += 30.0f, ++lampIndex) {
        for (int sx = -1; sx <= 1; sx += 2) {
            const float x = sx * (ROAD * 0.5f + 2.1f);
            const float zz = z + (sx > 0 ? 22.0f : 0.0f);
            addCylinder(w, {x, 3.6f, zz}, {0.20f, 7.2f, 0.20f}, glm::vec3(0.0f),
                        tex::METAL, glm::vec3(0.55f), 2.0f, 0.45f, 0.55f, 0.0f, true);
            add(w, {x - sx * 1.0f, 7.15f, zz}, {2.2f, 0.16f, 0.16f}, tex::METAL,
                glm::vec3(0.55f), 2.0f, 0.45f, 0.55f, 0.0f, false);
            add(w, {x - sx * 2.0f, 7.0f, zz}, {0.8f, 0.22f, 0.44f}, tex::TILE,
                glm::vec3(1.0f, 0.85f, 0.60f), 1.0f, 0.55f, 0.0f, 1.6f, false);
            Lamp l;
            l.pos = {x - sx * 2.0f, 6.9f, zz};
            l.color = {1.0f, 0.69f, 0.40f};
            l.power = 16.0f;
            l.seed = frand(rng) * 10.0f;
            l.flicker = lampIndex == 2;
            w.lamps.push_back(l);
        }
    }

    // ---- power line -------------------------------------------------------
    for (float z = -118.0f; z <= 146.0f; z += 66.0f) {
        addCylinder(w, {9.4f, 4.7f, z}, {0.30f, 9.4f, 0.30f}, glm::vec3(0.0f),
                    tex::WOOD, glm::vec3(0.44f, 0.32f, 0.20f), 1.0f / 1.2f, 0.92f, 0.0f, 0.0f, true);
        add(w, {9.4f, 8.30f, z}, {2.4f, 0.16f, 0.16f}, tex::WOOD,
            glm::vec3(0.44f, 0.32f, 0.20f), 1.0f, 0.9f);
        add(w, {9.4f, 6.9f, z}, {0.10f, 0.70f, 0.10f}, tex::METAL,
            glm::vec3(0.40f), 2.4f, 0.6f, 0.4f, 0.0f, false);
        addCylinder(w, {10.05f, 7.55f, z}, {0.46f, 0.78f, 0.46f}, glm::vec3(0.0f),
                    tex::METAL, glm::vec3(0.28f, 0.30f, 0.29f), 2.2f, 0.72f, 0.58f);
        for (int fin = 0; fin < 3; ++fin) {
            float fx = 9.74f + fin * 0.30f;
            addCylinder(w, {fx, 7.55f, z}, {0.045f, 0.68f, 0.045f}, glm::vec3(0.0f),
                        tex::METAL, glm::vec3(0.22f, 0.24f, 0.23f), 2.2f, 0.72f, 0.52f);
        }
        for (int insulator = -1; insulator <= 1; ++insulator) {
            addCylinder(w, {9.4f + insulator * 0.75f, 8.54f, z}, {0.15f, 0.30f, 0.15f}, glm::vec3(0.0f),
                        tex::GLASS, glm::vec3(0.72f, 0.77f, 0.74f), 2.0f, 0.38f, 0.22f);
        }
    }
    for (int span = 0; span < 4; ++span) {
        float z0 = -118.0f + span * 66.0f;
        float z1 = z0 + 66.0f;
        for (int wire = -1; wire <= 1; ++wire) {
            addCylinder(w, {9.4f + wire * 0.9f, 8.38f, (z0 + z1) * 0.5f},
                        {0.035f, z1 - z0, 0.035f}, {1.5707963f, 0.0f, 0.0f},
                        tex::METAL, glm::vec3(0.08f), 1.0f, 0.8f, 0.2f, 0.0f, false);
        }
    }
    // One extra streetlight frames the spawn and the crosswalk.
    addCylinder(w, {6.6f, 3.6f, -136.0f}, {0.20f, 7.2f, 0.20f}, glm::vec3(0.0f),
                tex::METAL, glm::vec3(0.55f), 2.0f, 0.45f, 0.55f, 0.0f, true);
    add(w, {5.6f, 7.15f, -136.0f}, {2.2f, 0.16f, 0.16f}, tex::METAL,
        glm::vec3(0.55f), 2.0f, 0.45f, 0.55f, 0.0f, false);
    add(w, {4.6f, 7.0f, -136.0f}, {0.8f, 0.22f, 0.44f}, tex::TILE,
        glm::vec3(1.0f, 0.85f, 0.60f), 1.0f, 0.55f, 0.0f, 1.6f, false);
    Lamp spawnLamp;
    spawnLamp.pos = {4.6f, 6.9f, -136.0f};
    spawnLamp.color = {1.0f, 0.71f, 0.42f};
    spawnLamp.power = 20.0f;
    spawnLamp.seed = 2.2f;
    spawnLamp.flicker = false;
    w.lamps.push_back(spawnLamp);

    // ---- bus shelter ------------------------------------------------------
    add(w, {-6.55f, 1.25f, -112.0f}, {0.08f, 2.30f, 4.20f}, tex::METAL,
        glm::vec3(0.10f, 0.14f, 0.16f), 2.0f, 0.12f, 0.35f);
    add(w, {-5.80f, 2.48f, -112.0f}, {1.80f, 0.14f, 4.60f}, tex::METAL,
        glm::vec3(0.22f, 0.24f, 0.25f), 1.6f, 0.4f, 0.5f);
    for (int i = 0; i < 2; ++i) {
        add(w, {-5.05f, 1.20f, -113.9f + i * 3.8f}, {0.10f, 2.35f, 0.10f}, tex::METAL,
            glm::vec3(0.28f), 2.4f, 0.45f, 0.55f);
    }
    add(w, {-6.10f, 0.52f, -112.0f}, {0.52f, 0.08f, 3.20f}, tex::WOOD,
        glm::vec3(0.58f, 0.44f, 0.28f), 1.6f, 0.75f);
    for (int i = 0; i < 2; ++i) {
        add(w, {-6.10f, 0.26f, -113.1f + i * 2.2f}, {0.46f, 0.44f, 0.08f}, tex::METAL,
            glm::vec3(0.24f), 2.4f, 0.5f, 0.5f);
    }
    add(w, {-5.80f, 2.36f, -112.0f}, {0.90f, 0.05f, 0.30f}, tex::TILE,
        glm::vec3(0.90f, 0.95f, 1.0f), 1.6f, 0.4f, 0.0f, 1.2f, false);
    Lamp busLamp;
    busLamp.pos = {-5.80f, 2.25f, -112.0f};
    busLamp.color = {0.72f, 0.84f, 1.0f};
    busLamp.power = 2.2f;
    busLamp.seed = 5.1f;
    busLamp.flicker = false;
    w.lamps.push_back(busLamp);
    add(w, {-4.95f, 1.55f, -109.1f}, {0.08f, 3.10f, 0.08f}, tex::METAL,
        glm::vec3(0.32f), 2.4f, 0.45f, 0.55f);
    add(w, {-4.95f, 2.98f, -109.1f}, {0.10f, 0.44f, 0.62f}, tex::TILE,
        glm::vec3(0.22f, 0.42f, 0.64f), 1.6f, 0.4f);

    // ---- street signs, hydrant and street sign ---------------------------
    add(w, {5.85f, 1.30f, -135.6f}, {0.10f, 2.60f, 0.10f}, tex::METAL,
        glm::vec3(0.44f), 2.4f, 0.45f, 0.5f);
    add(w, {5.85f, 2.44f, -135.6f}, {0.06f, 0.62f, 0.62f}, tex::TILE,
        glm::vec3(0.62f, 0.10f, 0.08f), 1.6f, 0.45f, 0.0f, 0.35f);
    add(w, {5.81f, 2.44f, -135.6f}, {0.04f, 0.50f, 0.50f}, tex::TILE,
        glm::vec3(0.86f, 0.20f, 0.14f), 1.6f, 0.45f, 0.0f, 0.25f);

    add(w, {-5.85f, 0.10f, -134.6f}, {0.34f, 0.20f, 0.34f}, tex::METAL, glm::vec3(0.55f), 2.4f, 0.5f, 0.5f);
    add(w, {-5.85f, 0.48f, -134.6f}, {0.28f, 0.62f, 0.28f}, tex::TILE,
        glm::vec3(0.78f, 0.12f, 0.09f), 1.6f, 0.45f, 0.0f, 0.25f);
    add(w, {-5.85f, 0.80f, -134.6f}, {0.36f, 0.10f, 0.36f}, tex::METAL,
        glm::vec3(0.62f, 0.16f, 0.12f), 2.0f, 0.45f, 0.4f);
    add(w, {-5.85f, 0.58f, -134.6f}, {0.62f, 0.14f, 0.14f}, tex::METAL,
        glm::vec3(0.62f, 0.16f, 0.12f), 2.0f, 0.45f, 0.4f);

    add(w, {5.90f, 1.55f, -122.0f}, {0.09f, 3.10f, 0.09f}, tex::METAL,
        glm::vec3(0.38f), 2.4f, 0.45f, 0.5f);
    add(w, {5.90f, 3.00f, -122.0f}, {0.05f, 0.30f, 1.70f}, tex::TILE,
        glm::vec3(0.12f, 0.32f, 0.20f), 1.6f, 0.45f, 0.0f, 0.20f);

    // ---- parked cars ------------------------------------------------------
    const glm::vec2 carSpots[6] = {
        {-6.3f, -108.0f}, {6.3f, -66.0f}, {-6.3f, -24.0f},
        {6.3f, 18.0f}, {-6.3f, 60.0f}, {6.3f, 108.0f},
    };
    const glm::vec3 paintCols[5] = {
        {0.16f, 0.18f, 0.21f}, {0.28f, 0.16f, 0.14f}, {0.13f, 0.18f, 0.16f},
        {0.23f, 0.22f, 0.19f}, {0.11f, 0.14f, 0.18f},
    };
    for (int ci = 0; ci < 6; ++ci) {
        const float x = carSpots[ci].x, z = carSpots[ci].y;
        const glm::vec3 paint = paintCols[(int)(frand(rng) * 5.0f) % 5];
        add(w, {x, 0.62f, z}, {1.85f, 0.62f, 4.4f}, tex::METAL, paint, 1.6f, 0.45f, 0.50f, 0.0f, true);
        add(w, {x, 1.14f, z - 0.1f}, {1.64f, 0.56f, 2.1f}, tex::GLASS,
            glm::vec3(0.48f, 0.60f, 0.66f), 1.6f, 0.10f, 0.28f);
        add(w, {x, 1.42f, z - 0.12f}, {1.55f, 0.08f, 1.85f}, tex::METAL, paint, 1.6f, 0.45f, 0.50f);
        for (int dx = -1; dx <= 1; dx += 2) {
            for (int dz = -1; dz <= 1; dz += 2) {
                add(w, {x + dx * 0.9f, 0.33f, z + dz * 1.36f}, {0.26f, 0.66f, 0.68f}, tex::METAL,
                    glm::vec3(0.06f), 2.0f, 0.95f);
            }
            for (int dz = -1; dz <= 1; dz += 2) {
                add(w, {x + dx * 0.925f, 1.17f, z + dz * 0.55f}, {0.03f, 0.26f, 0.86f}, tex::GLASS,
                    glm::vec3(0.28f, 0.38f, 0.42f), 1.6f, 0.08f, 0.35f, 0.0f, false);
            }
            add(w, {x + dx * 1.02f, 1.02f, z + 0.72f}, {0.16f, 0.10f, 0.14f}, tex::METAL,
                paint, 2.0f, 0.4f, 0.5f, 0.0f, false);
        }
        add(w, {x, 0.72f, z + 2.21f}, {0.34f, 0.14f, 0.06f}, tex::METAL,
            glm::vec3(1.0f, 0.10f, 0.05f), 1.0f, 0.5f, 0.0f, 1.0f, false);
        add(w, {x, 0.72f, z - 2.21f}, {0.34f, 0.14f, 0.06f}, tex::METAL,
            glm::vec3(0.62f, 0.07f, 0.05f), 1.0f, 0.5f, 0.0f, 0.55f, false);
        add(w, {x, 0.76f, z + 2.24f}, {0.44f, 0.12f, 0.02f}, tex::TILE,
            glm::vec3(0.82f, 0.80f, 0.62f), 2.0f, 0.5f, 0.0f, 0.0f, false);
    }

    // ---- trees ------------------------------------------------------------
    for (int i = 0; i < 12; ++i) {
        const int sx = (i % 2) ? 1 : -1;
        const float x = sx * (ROAD * 0.5f + 3.6f + frand(rng) * 1.4f);
        const float z = -138.0f + i * 24.0f + frand(rng) * 8.0f;
        addCylinder(w, {x, 1.7f, z}, {0.42f, 3.4f, 0.42f}, glm::vec3(0.0f),
                    tex::WOOD, glm::vec3(0.8f), 1.0f / 1.2f, 0.92f, 0.0f, 0.0f, true);
        for (int k = 0; k < 3; ++k) {
            const float s = 4.2f - k * 0.84f;
            addSphere(w, {x + (frand(rng) - 0.5f) * 0.5f, 3.3f + k * 1.2f, z + (frand(rng) - 0.5f) * 0.5f},
                      {s, s * 0.8f, s}, tex::GRASS, glm::vec3(0.55f, 0.75f, 0.55f),
                      1.0f / 2.0f, 0.95f);
        }
    }

    for (int i = 0; i < 16; ++i) {
        int side = (i % 2) ? 1 : -1;
        float x = side * (ROAD * 0.5f + 8.0f + (i % 3) * 0.8f);
        float z = -127.0f + i * 16.6f;
        float radius = 0.95f + (i % 4) * 0.22f;
        addSphere(w, {x, 0.58f, z}, {radius * 1.65f, radius * 1.15f, radius * 1.45f},
                  tex::GRASS, glm::vec3(0.22f, 0.32f, 0.19f), 1.0f / 2.0f, 0.96f);
    }

    // ---- fences -----------------------------------------------------------
    for (int f = 0; f < 8; ++f) {
        const int sx = (f % 2) ? 1 : -1;
        const float z = -120.0f + (f >> 1) * 62.0f;
        const float x = sx * (ROAD * 0.5f + 2.9f);
        for (int p = 0; p < 8; ++p) {
            add(w, {x, 0.58f, z - 4.2f + p * 1.2f}, {0.09f, 1.15f, 0.09f}, tex::WOOD,
                glm::vec3(0.85f), 1.0f / 1.2f, 0.92f);
        }
        add(w, {x, 0.90f, z}, {0.07f, 0.12f, 8.6f}, tex::WOOD,
            glm::vec3(0.85f), 1.0f / 1.2f, 0.92f);
        add(w, {x, 0.48f, z}, {0.07f, 0.10f, 8.6f}, tex::WOOD,
            glm::vec3(0.85f), 1.0f / 1.2f, 0.92f);
    }

    // ---- gate at the far end ----------------------------------------------
    for (int sx = -1; sx <= 1; sx += 2) {
        add(w, {sx * 3.5f, 1.1f, 148.4f}, {0.16f, 2.2f, 0.16f}, tex::METAL,
            glm::vec3(0.55f), 2.0f, 0.45f, 0.55f, 0.0f, true);
    }
    add(w, {-4.4f, 2.4f, 145.9f}, {2.4f, 0.7f, 0.10f}, tex::METAL,
        glm::vec3(0.80f, 0.78f, 0.65f), 1.0f, 0.5f, 0.0f, 0.25f, false);

    for (int i = 0; i < 9; ++i) {
        float z = -126.0f + i * 31.0f;
        float x = (i % 2 == 0) ? -1.45f : 1.35f;
        float angle = (i % 3 - 1) * 0.11f;
        addRot(w, {x, 0.014f, z}, {2.4f + (i % 3) * 0.55f, 0.010f, 0.42f + (i % 2) * 0.22f},
               tex::METAL, glm::vec3(0.38f, 0.48f, 0.51f), angle, 1.2f, 0.055f, 0.12f, 0.0f, false);
        addRot(w, {x + 0.35f, 0.016f, z + 0.12f}, {0.72f, 0.008f, 0.20f},
               tex::METAL, glm::vec3(0.42f, 0.52f, 0.54f), angle - 0.18f, 1.0f, 0.045f, 0.10f, 0.0f, false);
    }

    for (int i = 0; i < 7; ++i) {
        float z = -112.0f + i * 36.0f;
        float x = (i % 2 == 0) ? -2.5f : 2.4f;
        addRot(w, {x, 0.014f, z}, {3.0f, 0.012f, 0.06f}, tex::ASPHALT,
               glm::vec3(0.52f, 0.52f, 0.50f), (i % 2 == 0) ? 0.025f : -0.035f,
               1.0f / 2.0f, 0.98f, 0.0f, 0.0f, false);
        addRot(w, {x + 0.8f, 0.016f, z + 0.05f}, {1.25f, 0.010f, 0.035f}, tex::ASPHALT,
               glm::vec3(0.46f, 0.46f, 0.44f), 0.08f, 1.0f / 2.0f, 0.98f, 0.0f, 0.0f, false);
    }

    for (int side = -1; side <= 1; side += 2) {
        for (int i = 0; i < 6; ++i) {
            float z = -120.0f + i * 48.0f;
            float x = side * 5.0f;
            add(w, {x, 0.052f, z}, {0.72f, 0.018f, 0.42f}, tex::RUBBER,
                glm::vec3(0.88f), 1.2f, 0.92f, 0.0f, 0.0f, false);
            for (int bar = 0; bar < 5; ++bar) {
                add(w, {x - 0.28f + bar * 0.14f, 0.064f, z}, {0.025f, 0.012f, 0.36f},
                    tex::METAL, glm::vec3(0.24f), 2.4f, 0.62f, 0.72f, 0.0f, false);
            }
        }
    }

    for (int i = 0; i < 14; ++i) {
        float z = -132.0f + i * 19.2f;
        float x = (i % 2 == 0) ? -6.0f : 6.0f;
        float spread = 0.18f + (i % 3) * 0.12f;
        addRot(w, {x, 0.012f, z}, {0.24f, 0.008f, 0.12f + spread}, tex::GRASS,
               glm::vec3(0.42f, 0.34f, 0.16f), (i % 2) ? 0.55f : -0.42f,
               2.2f, 0.94f, 0.0f, 0.0f, false);
        addRot(w, {x + 0.28f, 0.014f, z + 0.16f}, {0.18f, 0.008f, 0.10f}, tex::GRASS,
               glm::vec3(0.34f, 0.31f, 0.15f), -0.35f, 2.4f, 0.94f, 0.0f, 0.0f, false);
    }

    for (int i = 0; i < 10; ++i) {
        float z = -124.0f + i * 27.0f;
        float x = (i % 2 == 0) ? -15.2f : 15.2f;
        add(w, {x, 0.028f, z}, {1.05f, 0.018f, 1.25f}, tex::MOLD,
            glm::vec3(0.52f, 0.61f, 0.42f), 0.9f, 0.98f, 0.0f, 0.0f, false);
    }

    // ---- sky --------------------------------------------------------------
    for (int i = 0; i < 120; ++i) {
        const float x = (frand(rng) * 2.0f - 1.0f) * 150.0f;
        const float y = 60.0f + frand(rng) * 80.0f;
        const float z = (frand(rng) * 2.0f - 1.0f) * 200.0f;
        w.stars.push_back({x, y, z});
    }

    // ---- gameplay ---------------------------------------------------------
    w.partSpots = {
        {-11.2f, 0.30f, -126.0f}, {11.6f, 0.30f, -100.0f},
        {-12.4f, 0.30f, -62.0f},  {12.8f, 0.30f, -30.0f},
        {-11.8f, 0.30f, 6.0f},    {12.4f, 0.30f, 44.0f},
        {-12.2f, 0.30f, 84.0f},   {11.4f, 0.30f, 116.0f},
    };
    w.batterySpots = {
        {-11.6f, 0.28f, -88.0f}, {12.2f, 0.28f, 0.0f}, {-11.4f, 0.28f, 96.0f},
    };
    w.monsterSpots = {
        {0, {3.0f, 0.0f, -40.0f}}, {1, {-5.0f, 0.0f, 52.0f}},
    };

    return w;
}
