#pragma once
#include <GL/glew.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <string>
#include <vector>

#include "textures.hpp"

// 3D entities for the native build. Each creature is one mesh whose vertices
// carry a part index; the vertex shader transforms every part by its own joint
// matrix. That gives a real animated skeleton in a single draw call.
namespace monsters {

constexpr int MAX_NODES = 32;

struct Vertex {
    glm::vec3 p{0.0f};
    glm::vec3 n{0.0f, 1.0f, 0.0f};
    glm::vec2 uv{0.0f};
    float part = 0.0f;
    float glow = 0.0f;   // 0 skin, 1 eye, 2 maw, 3 teeth
};

struct MeshBuilder {
    std::vector<Vertex> v;

    void tri(const Vertex& a, const Vertex& b, const Vertex& c) {
        v.push_back(a); v.push_back(b); v.push_back(c);
    }

    void tube(glm::vec3 a, glm::vec3 b, float r0, float r1, int part,
              int seg = 8, int rings = 3, float glow = 0.0f) {
        glm::vec3 axis = b - a;
        float len = glm::length(axis);
        if (len < 1e-5f) return;
        glm::vec3 dir = axis / len;
        glm::vec3 helper = std::fabs(dir.y) > 0.9f ? glm::vec3(1.0f, 0.0f, 0.0f) : glm::vec3(0.0f, 1.0f, 0.0f);
        glm::vec3 u = glm::normalize(glm::cross(helper, dir));
        glm::vec3 w = glm::cross(dir, u);

        auto ringPoint = [&](int i, int s, glm::vec3& p, glm::vec3& n) {
            float t = (float)i / (float)rings;
            float ang = (float)s / (float)seg * 6.2831853f;
            glm::vec3 radial = u * std::cos(ang) + w * std::sin(ang);
            float r = r0 + (r1 - r0) * t;
            p = a + axis * t + radial * r;
            n = radial;
        };

        for (int i = 0; i < rings; ++i) {
            for (int s = 0; s < seg; ++s) {
                glm::vec3 p00, n00, p10, n10, p01, n01, p11, n11;
                ringPoint(i, s, p00, n00);
                ringPoint(i + 1, s, p10, n10);
                ringPoint(i, s + 1, p01, n01);
                ringPoint(i + 1, s + 1, p11, n11);
                float u0 = (float)s / seg, u1 = (float)(s + 1) / seg;
                float v0 = (float)i / rings, v1 = (float)(i + 1) / rings;
                Vertex a0{p00, n00, {u0, v0}, (float)part, glow};
                Vertex a1{p10, n10, {u0, v1}, (float)part, glow};
                Vertex a2{p01, n01, {u1, v0}, (float)part, glow};
                Vertex a3{p11, n11, {u1, v1}, (float)part, glow};
                tri(a0, a1, a2);
                tri(a2, a1, a3);
            }
        }
    }

    void ellipsoid(glm::vec3 c, glm::vec3 r, int part, int seg = 10, int rings = 6, float glow = 0.0f) {
        auto point = [&](int iy, int ix, glm::vec3& p, glm::vec3& n) {
            float v = (float)iy / rings;
            float u = (float)ix / seg;
            float phi = v * 3.14159265f;
            float theta = u * 6.2831853f;
            glm::vec3 unit(std::sin(phi) * std::cos(theta), std::cos(phi), std::sin(phi) * std::sin(theta));
            p = c + unit * r;
            n = glm::normalize(unit / glm::max(r, glm::vec3(1e-4f)));
        };
        for (int iy = 0; iy < rings; ++iy) {
            for (int ix = 0; ix < seg; ++ix) {
                glm::vec3 p00, n00, p10, n10, p01, n01, p11, n11;
                point(iy, ix, p00, n00);
                point(iy + 1, ix, p10, n10);
                point(iy, ix + 1, p01, n01);
                point(iy + 1, ix + 1, p11, n11);
                float u0 = (float)ix / seg, u1 = (float)(ix + 1) / seg;
                float v0 = (float)iy / rings, v1 = (float)(iy + 1) / rings;
                Vertex a0{p00, n00, {u0, v0}, (float)part, glow};
                Vertex a1{p10, n10, {u0, v1}, (float)part, glow};
                Vertex a2{p01, n01, {u1, v0}, (float)part, glow};
                Vertex a3{p11, n11, {u1, v1}, (float)part, glow};
                tri(a0, a1, a2);
                tri(a2, a1, a3);
            }
        }
    }

    void box(glm::vec3 c, glm::vec3 h, int part) {
        const glm::vec3 n[6] = {{0, 0, 1}, {0, 0, -1}, {-1, 0, 0}, {1, 0, 0}, {0, 1, 0}, {0, -1, 0}};
        const glm::vec3 f[6][4] = {
            {{-1, -1, 1}, {1, -1, 1}, {1, 1, 1}, {-1, 1, 1}},
            {{1, -1, -1}, {-1, -1, -1}, {-1, 1, -1}, {1, 1, -1}},
            {{-1, -1, -1}, {-1, -1, 1}, {-1, 1, 1}, {-1, 1, -1}},
            {{1, -1, 1}, {1, -1, -1}, {1, 1, -1}, {1, 1, 1}},
            {{-1, 1, 1}, {1, 1, 1}, {1, 1, -1}, {-1, 1, -1}},
            {{-1, -1, -1}, {1, -1, -1}, {1, -1, 1}, {-1, -1, 1}},
        };
        for (int i = 0; i < 6; ++i) {
            Vertex a{c + f[i][0] * h, n[i], {0, 0}, (float)part, 0.0f};
            Vertex b{c + f[i][1] * h, n[i], {1, 0}, (float)part, 0.0f};
            Vertex cc{c + f[i][2] * h, n[i], {1, 1}, (float)part, 0.0f};
            Vertex d{c + f[i][3] * h, n[i], {0, 1}, (float)part, 0.0f};
            tri(a, b, cc);
            tri(a, cc, d);
        }
    }

    void cone(glm::vec3 base, glm::vec3 tip, float r, int part, int seg = 6) {
        glm::vec3 axis = tip - base;
        float len = glm::length(axis);
        if (len < 1e-5f) return;
        glm::vec3 dir = axis / len;
        glm::vec3 helper = std::fabs(dir.y) > 0.9f ? glm::vec3(1.0f, 0.0f, 0.0f) : glm::vec3(0.0f, 1.0f, 0.0f);
        glm::vec3 u = glm::normalize(glm::cross(helper, dir));
        glm::vec3 w = glm::cross(dir, u);
        for (int s = 0; s < seg; ++s) {
            float a0 = (float)s / seg * 6.2831853f;
            float a1 = (float)(s + 1) / seg * 6.2831853f;
            glm::vec3 p0 = base + (u * std::cos(a0) + w * std::sin(a0)) * r;
            glm::vec3 p1 = base + (u * std::cos(a1) + w * std::sin(a1)) * r;
            glm::vec3 n0 = glm::normalize(u * std::cos(a0) + w * std::sin(a0) + dir * 0.35f);
            glm::vec3 n1 = glm::normalize(u * std::cos(a1) + w * std::sin(a1) + dir * 0.35f);
            Vertex a{p0, n0, {0, 0}, (float)part, 0.0f};
            Vertex b{p1, n1, {1, 0}, (float)part, 0.0f};
            Vertex c{tip, dir, {0.5f, 1}, (float)part, 0.0f};
            tri(a, b, c);
        }
    }
};

struct Mesh {
    GLuint vao = 0, vbo = 0;
    int count = 0;

    void upload(const std::vector<Vertex>& verts) {
        count = (int)verts.size();
        if (!vao) {
            glGenVertexArrays(1, &vao);
            glGenBuffers(1, &vbo);
        }
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(verts.size() * sizeof(Vertex)), verts.data(), GL_STATIC_DRAW);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, p));
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, n));
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, uv));
        glEnableVertexAttribArray(2);
        glVertexAttribPointer(3, 1, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, part));
        glEnableVertexAttribArray(3);
        glVertexAttribPointer(4, 1, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, glow));
        glEnableVertexAttribArray(4);
        glBindVertexArray(0);
    }

    void destroy() {
        if (vbo) glDeleteBuffers(1, &vbo);
        if (vao) glDeleteVertexArrays(1, &vao);
        vao = vbo = 0;
        count = 0;
    }
};

// Node order is parents first, so one pass builds every world matrix.
enum {
    N_HIPS = 0, N_TORSO, N_CHEST, N_NECK, N_HEAD, N_JAW,
    N_SHOULDER_L, N_ELBOW_L, N_HAND_L,
    N_SHOULDER_R, N_ELBOW_R, N_HAND_R,
    N_THIGH_L, N_KNEE_L, N_FOOT_L,
    N_THIGH_R, N_KNEE_R, N_FOOT_R,
    N_TENDRIL0, N_TENDRIL1
};

struct Node {
    glm::mat4 local{1.0f};
    glm::mat4 world{1.0f};
    int parent = -1;
};

inline float damp(float current, float target, float lambda, float dt) {
    return current + (target - current) * (1.0f - std::exp(-lambda * dt));
}

inline float wrapAngle(float a) {
    while (a > 3.14159265f) a -= 6.2831853f;
    while (a < -3.14159265f) a += 6.2831853f;
    return a;
}

struct Rig {
    int kind = 0;
    std::vector<Node> nodes;
    glm::mat4 part[MAX_NODES];
    glm::vec3 pos{0.0f};
    float yaw = 0.0f;

    // proportions
    float hipY = 1.42f, torsoLen = 0.78f, chestLen = 0.66f, chestW = 0.19f;
    float headR = 0.24f, shoulderW = 0.235f, armUpper = 0.70f, armLower = 0.80f, armR = 0.052f;
    float thighLen = 0.70f, shinLen = 0.72f, legR = 0.070f;
    int tendrils = 0;

    // animation state
    float phase = 0.0f, walk = 0.0f, frozen = 0.0f, attack = 0.0f, scream = 0.0f;
    float headYaw = 0.0f, speedNow = 0.0f;

    void build(int type) {
        kind = type;
        if (type == 0) {
            hipY = 1.02f; torsoLen = 0.52f; chestLen = 0.44f; chestW = 0.17f;
            headR = 0.23f; shoulderW = 0.22f; armUpper = 0.62f; armLower = 0.68f; armR = 0.050f;
            thighLen = 0.52f; shinLen = 0.50f; legR = 0.068f; tendrils = 7;
        } else {
            hipY = 0.80f; torsoLen = 0.30f; chestLen = 0.32f; chestW = 0.36f;
            headR = 0.24f; shoulderW = 0.31f; armUpper = 0.30f; armLower = 0.27f; armR = 0.11f;
            thighLen = 0.30f; shinLen = 0.27f; legR = 0.12f; tendrils = 2;
        }
        nodes.assign((size_t)(N_TENDRIL0 + tendrils), Node{});
        nodes[N_HIPS].parent = -1;
        nodes[N_TORSO].parent = N_HIPS;
        nodes[N_CHEST].parent = N_TORSO;
        nodes[N_NECK].parent = N_CHEST;
        nodes[N_HEAD].parent = N_NECK;
        nodes[N_JAW].parent = N_HEAD;
        nodes[N_SHOULDER_L].parent = N_CHEST;
        nodes[N_ELBOW_L].parent = N_SHOULDER_L;
        nodes[N_HAND_L].parent = N_ELBOW_L;
        nodes[N_SHOULDER_R].parent = N_CHEST;
        nodes[N_ELBOW_R].parent = N_SHOULDER_R;
        nodes[N_HAND_R].parent = N_ELBOW_R;
        nodes[N_THIGH_L].parent = N_HIPS;
        nodes[N_KNEE_L].parent = N_THIGH_L;
        nodes[N_FOOT_L].parent = N_KNEE_L;
        nodes[N_THIGH_R].parent = N_HIPS;
        nodes[N_KNEE_R].parent = N_THIGH_R;
        nodes[N_FOOT_R].parent = N_KNEE_R;
        for (int i = 0; i < tendrils; ++i) nodes[N_TENDRIL0 + i].parent =
            type == 0 ? N_CHEST : (i == 0 ? N_TORSO : N_TENDRIL0);
        phase = 0.0f;
        walk = frozen = attack = scream = headYaw = 0.0f;
        compute();
    }

    void update(float dt, glm::vec3 newPos, float newYaw, glm::vec3 playerPos,
                bool watched, bool attacking, bool screaming, float speed) {
        pos = newPos;
        yaw = newYaw;
        speedNow = speed;
        phase += dt * (3.2f + speed * 0.4f);
        walk = damp(walk, speed > 0.05f ? 1.0f : 0.0f, 5.0f, dt);
        frozen = damp(frozen, watched ? 1.0f : 0.0f, 6.0f, dt);
        attack = damp(attack, attacking ? 1.0f : 0.0f, 3.2f, dt);
        scream = damp(scream, screaming ? 1.0f : 0.0f, 1.4f, dt);

        glm::vec3 toPlayer = playerPos - newPos;
        float localYaw = wrapAngle(std::atan2(toPlayer.x, toPlayer.z) - newYaw);
        float targetHead = frozen > 0.5f ? std::clamp(localYaw, -0.9f, 0.9f) : std::sin(phase) * 0.12f * walk;
        headYaw = damp(headYaw, targetHead, 5.0f, dt);
        compute();
    }

    void compute() {
        const float swing = std::sin(phase);
        const float breath = std::sin(phase * 0.31f) * 0.5f + 0.5f;
        const bool heavy = kind == 1;

        auto T = [](glm::vec3 v) { return glm::translate(glm::mat4(1.0f), v); };
        auto RX = [](float a) { return glm::rotate(glm::mat4(1.0f), a, glm::vec3(1.0f, 0.0f, 0.0f)); };
        auto RY = [](float a) { return glm::rotate(glm::mat4(1.0f), a, glm::vec3(0.0f, 1.0f, 0.0f)); };
        auto RZ = [](float a) { return glm::rotate(glm::mat4(1.0f), a, glm::vec3(0.0f, 0.0f, 1.0f)); };

        if (heavy) {
            float bob = std::fabs(swing) * 0.025f * walk + breath * 0.010f;
            float pounceLift = attack * (0.075f + std::max(0.0f, std::sin(phase * 2.0f)) * 0.035f);
            nodes[N_HIPS].local = T(glm::vec3(0.0f, hipY + bob + pounceLift, 0.0f)) * RZ(swing * 0.018f * walk);
            nodes[N_TORSO].local = RX(std::sin(phase * 0.5f) * 0.025f * walk + attack * 0.15f);
            float chestBreath = 1.0f + breath * 0.018f + attack * 0.025f;
            nodes[N_CHEST].local = T(glm::vec3(0.0f, 0.0f, 0.30f)) *
                                   RY(std::sin(phase * 0.7f) * 0.035f + attack * 0.06f) *
                                   glm::scale(glm::mat4(1.0f), glm::vec3(chestBreath, chestBreath, chestBreath));
            nodes[N_NECK].local = T(glm::vec3(0.0f, 0.02f, 0.32f)) *
                                  RX(-0.08f - attack * 0.18f - scream * 0.10f + std::sin(phase * 0.38f) * 0.025f);
            nodes[N_HEAD].local = T(glm::vec3(0.0f, 0.02f, 0.27f)) *
                                  RY(headYaw * 0.78f) * RX(std::sin(phase * 0.42f) * 0.035f - attack * 0.10f);
            nodes[N_JAW].local = T(glm::vec3(0.0f, -0.12f, 0.18f)) *
                                 RX(0.10f + attack * 0.30f + scream * 0.42f);

            for (int side = 0; side < 2; ++side) {
                float s = side == 0 ? -1.0f : 1.0f;
                float phaseOffset = s < 0.0f ? 3.14159265f : 0.0f;
                int sh = side == 0 ? N_SHOULDER_L : N_SHOULDER_R;
                int el = side == 0 ? N_ELBOW_L : N_ELBOW_R;
                int hd = side == 0 ? N_HAND_L : N_HAND_R;
                int th = side == 0 ? N_THIGH_L : N_THIGH_R;
                int kn = side == 0 ? N_KNEE_L : N_KNEE_R;
                int ft = side == 0 ? N_FOOT_L : N_FOOT_R;
                float fore = std::sin(phase + phaseOffset) * 0.72f * walk;
                float hind = std::sin(phase + phaseOffset + 3.14159265f) * 0.72f * walk;
                nodes[sh].local = T(glm::vec3(s * shoulderW, -0.13f, 0.16f)) * RX(fore - attack * 0.72f);
                nodes[el].local = T(glm::vec3(0.0f, -armUpper, 0.0f)) * RX(std::max(0.0f, -fore) * 0.55f + attack * 0.34f);
                nodes[hd].local = T(glm::vec3(0.0f, -armLower, 0.04f));
                nodes[th].local = T(glm::vec3(s * 0.27f, -0.10f, -0.44f)) * RX(hind + attack * 0.28f);
                nodes[kn].local = T(glm::vec3(0.0f, -thighLen, 0.0f)) * RX(std::max(0.0f, hind) * 0.66f + attack * 0.42f);
                nodes[ft].local = T(glm::vec3(0.0f, -shinLen, 0.0f));
            }
            nodes[N_TENDRIL0].local = T(glm::vec3(0.0f, 0.04f, -0.67f)) *
                                      RX(std::sin(phase * 0.8f) * 0.34f + attack * 0.18f) *
                                      RZ(std::sin(phase * 0.55f) * 0.16f);
            nodes[N_TENDRIL1].local = T(glm::vec3(0.0f, 0.035f, -0.43f)) *
                                      RX(std::sin(phase * 1.05f + 0.8f) * 0.38f + attack * 0.12f) *
                                      RZ(std::sin(phase * 0.72f + 0.4f) * 0.18f);
        } else {
            float hipsBob = std::fabs(swing) * 0.035f * walk + breath * 0.012f;
            float hipsRoll = swing * 0.055f * walk;
            float torsoY = -swing * 0.09f * walk;
            float torsoZ = swing * 0.03f * walk;
            float chestY = swing * 0.12f * walk;
            float chestScale = 1.0f + breath * 0.012f + scream * 0.04f;
            float neckX = -0.20f - scream * 0.20f;
            float headX = (scream > 0.1f ? -0.42f * scream : -0.05f) +
                          std::sin(phase * 0.41f) * 0.06f * frozen;
            float headZ = frozen > 0.05f ? (0.30f + std::sin(phase * 0.29f) * 0.05f) * frozen : swing * 0.06f * walk;
            float jawX = 0.12f + scream * 0.70f + std::sin(phase * 0.70f) * 0.04f * frozen;

            nodes[N_HIPS].local = T(glm::vec3(0.0f, hipY + hipsBob, 0.0f)) * RZ(hipsRoll);
            nodes[N_TORSO].local = RX(0.10f) * RY(torsoY) * RZ(torsoZ);
            nodes[N_CHEST].local = T(glm::vec3(0.0f, torsoLen, 0.0f)) * RY(chestY) *
                                   glm::scale(glm::mat4(1.0f), glm::vec3(chestScale));
            nodes[N_NECK].local = T(glm::vec3(0.0f, chestLen, 0.0f)) * RX(neckX);
            nodes[N_HEAD].local = T(glm::vec3(0.0f, 0.17f, 0.0f)) * RY(headYaw) * RX(headX) * RZ(headZ);
            nodes[N_JAW].local = T(glm::vec3(0.0f, -headR * 0.45f, headR * 0.22f)) * RX(jawX);

            for (int side = 0; side < 2; ++side) {
                float s = side == 0 ? -1.0f : 1.0f;
                int sh = side == 0 ? N_SHOULDER_L : N_SHOULDER_R;
                int el = side == 0 ? N_ELBOW_L : N_ELBOW_R;
                int hd = side == 0 ? N_HAND_L : N_HAND_R;
                float swingAmp = 0.45f * walk;
                float shX = -swing * swingAmp * s + attack * -1.15f + scream * -0.5f;
                float shZ = s * (0.08f + 0.34f * scream) - swing * 0.2f * walk * s;
                float elX = 0.25f + std::max(0.0f, swing * s) * 0.5f * walk + attack * 0.9f + scream * 0.6f;
                nodes[sh].local = T(glm::vec3(s * shoulderW, chestLen * 0.92f, 0.0f)) * RZ(shZ) * RX(shX);
                nodes[el].local = T(glm::vec3(0.0f, -armUpper, 0.0f)) * RX(elX);
                nodes[hd].local = T(glm::vec3(0.0f, -armLower, 0.0f)) *
                                  RX(-0.2f + std::sin(phase * 0.55f + s) * 0.08f) *
                                  RZ(std::sin(phase * 0.44f + s * 2.0f) * 0.12f);
            }

            for (int side = 0; side < 2; ++side) {
                float s = side == 0 ? -1.0f : 1.0f;
                int th = side == 0 ? N_THIGH_L : N_THIGH_R;
                int kn = side == 0 ? N_KNEE_L : N_KNEE_R;
                int ft = side == 0 ? N_FOOT_L : N_FOOT_R;
                float ph = phase + (s > 0.0f ? 0.0f : 3.14159265f);
                nodes[th].local = T(glm::vec3(s * 0.11f, -0.06f, 0.0f)) * RX(std::sin(ph) * 0.62f * walk);
                nodes[kn].local = T(glm::vec3(0.0f, -thighLen, 0.0f)) *
                                  RX(std::max(0.0f, std::sin(ph + 1.2f)) * 0.85f * walk);
                nodes[ft].local = T(glm::vec3(0.0f, -shinLen, 0.0f)) * RX(-std::sin(ph) * 0.25f * walk);
            }

            for (int i = 0; i < tendrils; ++i) {
                float ph = phase * 0.5f + i * 1.3f;
                nodes[N_TENDRIL0 + i].local =
                    T(glm::vec3((i - 3) * 0.065f, chestLen * 0.70f, -chestW * 0.85f)) *
                    RX(0.35f + std::sin(ph) * 0.22f + scream * 0.5f) *
                    RZ(std::sin(ph * 0.7f) * 0.25f);
            }
        }

        for (size_t i = 0; i < nodes.size(); ++i) {
            const glm::mat4 parent = nodes[i].parent >= 0 ? nodes[nodes[i].parent].world : glm::mat4(1.0f);
            nodes[i].world = parent * nodes[i].local;
            part[i] = nodes[i].world;
        }
    }

    glm::mat4 model() const {
        return glm::translate(glm::mat4(1.0f), pos) * glm::rotate(glm::mat4(1.0f), yaw, glm::vec3(0.0f, 1.0f, 0.0f));
    }

    glm::vec3 headWorld() const {
        glm::vec4 p = model() * nodes[N_HEAD].world * glm::vec4(0.0f, 0.0f, 0.0f, 1.0f);
        return glm::vec3(p);
    }
};

// Geometry is shared between instances of the same kind.
inline void buildMesh(int kind, MeshBuilder& b) {
    if (kind == 1) {
        b.ellipsoid({0.0f, 0.0f, 0.0f}, {0.42f, 0.30f, 0.76f}, N_TORSO, 18, 12);
        b.ellipsoid({0.0f, 0.015f, 0.34f}, {0.39f, 0.31f, 0.40f}, N_CHEST, 16, 10);
        b.ellipsoid({0.0f, 0.025f, 0.05f}, {0.25f, 0.24f, 0.34f}, N_NECK, 14, 9);
        b.ellipsoid({0.0f, 0.0f, 0.06f}, {0.25f, 0.23f, 0.29f}, N_HEAD, 16, 10);
        b.ellipsoid({0.0f, -0.075f, 0.31f}, {0.17f, 0.13f, 0.28f}, N_HEAD, 12, 8);
        b.ellipsoid({0.0f, -0.025f, 0.55f}, {0.105f, 0.075f, 0.095f}, N_HEAD, 10, 6, 2.0f);
        b.ellipsoid({0.0f, -0.13f, 0.19f}, {0.18f, 0.085f, 0.28f}, N_JAW, 12, 7, 2.0f);
        b.ellipsoid({0.0f, -0.085f, 0.625f}, {0.065f, 0.048f, 0.052f}, N_HEAD, 10, 6, 2.0f);
        for (int side = 0; side < 2; ++side) {
            float s = side == 0 ? -1.0f : 1.0f;
            b.ellipsoid({s * 0.044f, -0.026f, 0.666f}, {0.018f, 0.018f, 0.012f}, N_HEAD, 7, 5, 2.0f);
            b.cone({s * 0.105f, -0.145f, 0.36f}, {s * 0.105f, -0.215f, 0.40f},
                   0.022f, N_JAW, 6);
        }
        for (int side = 0; side < 2; ++side) {
            float s = side == 0 ? -1.0f : 1.0f;
            b.ellipsoid({s * 0.175f, 0.13f, 0.22f}, {0.052f, 0.055f, 0.045f}, N_HEAD, 10, 7, 1.0f);
            b.cone({s * 0.17f, 0.18f, -0.035f}, {s * 0.21f, 0.49f, -0.08f}, 0.115f, N_HEAD, 8);
            b.ellipsoid({s * 0.30f, -0.02f, -0.42f}, {0.17f, 0.19f, 0.21f}, N_TORSO, 10, 7);
        }
        for (int rib = 0; rib < 4; ++rib) {
            float z = -0.36f + rib * 0.20f;
            b.ellipsoid({0.0f, -0.08f, z}, {0.39f, 0.035f, 0.055f}, N_TORSO, 12, 4);
        }
        for (int side = 0; side < 2; ++side) {
            float s = side == 0 ? -1.0f : 1.0f;
            int sh = side == 0 ? N_SHOULDER_L : N_SHOULDER_R;
            int el = side == 0 ? N_ELBOW_L : N_ELBOW_R;
            int hd = side == 0 ? N_HAND_L : N_HAND_R;
            int th = side == 0 ? N_THIGH_L : N_THIGH_R;
            int kn = side == 0 ? N_KNEE_L : N_KNEE_R;
            int ft = side == 0 ? N_FOOT_L : N_FOOT_R;
            b.ellipsoid({0.0f, -0.03f, 0.0f}, {0.125f, 0.14f, 0.13f}, sh, 10, 7);
            b.tube({0.0f, 0.0f, 0.0f}, {0.0f, -0.30f, 0.02f}, 0.105f, 0.082f, sh, 9, 4);
            b.tube({0.0f, 0.0f, 0.0f}, {0.0f, -0.27f, 0.0f}, 0.082f, 0.070f, el, 9, 4);
            b.ellipsoid({0.0f, -0.035f, 0.075f}, {0.105f, 0.075f, 0.15f}, hd, 10, 7);
            b.ellipsoid({0.0f, -0.02f, 0.0f}, {0.15f, 0.15f, 0.18f}, th, 10, 7);
            b.tube({0.0f, 0.0f, 0.0f}, {0.0f, -0.30f, -0.04f}, 0.135f, 0.095f, th, 9, 4);
            b.tube({0.0f, 0.0f, 0.0f}, {0.0f, -0.27f, 0.0f}, 0.095f, 0.075f, kn, 9, 4);
            b.ellipsoid({0.0f, -0.02f, 0.06f}, {0.125f, 0.075f, 0.16f}, ft, 10, 7);
            for (int claw = 0; claw < 3; ++claw) {
                float toeX = (claw - 1) * 0.075f;
                b.cone({toeX, -0.045f, 0.16f}, {toeX, -0.065f, 0.27f},
                       0.025f, ft, 6);
            }
        }
        b.tube({0.0f, 0.0f, 0.0f}, {0.0f, 0.05f, -0.48f}, 0.095f, 0.025f, N_TENDRIL0, 9, 5);
        b.ellipsoid({0.0f, 0.05f, -0.49f}, {0.04f, 0.04f, 0.07f}, N_TENDRIL0, 8, 5);
        b.tube({0.0f, 0.0f, 0.0f}, {0.0f, 0.045f, -0.38f}, 0.035f, 0.012f, N_TENDRIL1, 8, 4);
        b.ellipsoid({0.0f, 0.045f, -0.37f}, {0.028f, 0.028f, 0.055f}, N_TENDRIL1, 8, 5);
        return;
    }

    const float torsoLen = 0.52f;
    const float chestLen = 0.44f;
    const float chestW = 0.17f;
    const float shoulderW = 0.20f;
    const float headR = 0.23f;
    const float armUpper = 0.62f;
    const float armLower = 0.68f;
    const float armR = 0.050f;
    const float thighLen = 0.52f;
    const float shinLen = 0.50f;
    const float legR = 0.068f;

    b.tube({0.0f, 0.0f, 0.0f}, {0.0f, torsoLen, 0.0f}, chestW * 0.92f, chestW, N_TORSO, 8, 3);
    b.tube({0.0f, 0.0f, 0.0f}, {0.0f, chestLen, 0.0f}, chestW * 1.05f, chestW * 1.18f, N_CHEST, 8, 3);
    b.tube({0.0f, 0.0f, 0.0f}, {0.0f, 0.14f, 0.0f}, 0.045f, 0.042f, N_NECK, 6, 2);
    b.ellipsoid({0.0f, 0.0f, 0.0f}, {headR * 0.86f, headR * 1.28f, headR * 0.92f}, N_HEAD, 12, 8);
    b.ellipsoid({0.0f, -headR * 0.24f, headR * 0.61f},
                {headR * 0.62f, headR * 0.44f, headR * 0.48f}, N_HEAD, 12, 7, 2.0f);
    b.ellipsoid({0.0f, -headR * 0.23f, headR * 0.88f},
                {headR * 0.34f, headR * 0.055f, headR * 0.035f}, N_HEAD, 12, 5, 2.0f);
    for (int side = 0; side < 2; ++side) {
        float s = side == 0 ? -1.0f : 1.0f;
        b.ellipsoid({s * headR * 0.36f, headR * 0.27f, headR * 0.80f},
                    {headR * 0.27f, headR * 0.24f, headR * 0.12f}, N_HEAD, 10, 6, 2.0f);
        b.ellipsoid({s * headR * 0.36f, headR * 0.27f, headR * 0.91f},
                    {headR * 0.105f, headR * 0.10f, headR * 0.055f}, N_HEAD, 9, 6, 1.0f);
    }
    b.ellipsoid({0.0f, -0.02f, 0.0f}, {headR * 0.66f, headR * 0.46f, headR * 0.78f}, N_JAW, 9, 6);
    for (int i = 0; i < 8; ++i) {
        float x = -0.095f + i * 0.027f;
        float width = (i == 0 || i == 7) ? 0.014f : 0.018f;
        b.ellipsoid({x, -headR * 0.15f, headR * 0.91f},
                    {width, 0.040f + (i % 3) * 0.008f, 0.018f}, N_HEAD, 7, 5, 3.0f);
        b.ellipsoid({x, -headR * 0.46f, headR * 0.91f},
                    {width, 0.030f + (i % 2) * 0.010f, 0.018f}, N_HEAD, 7, 5, 3.0f);
    }
    for (int i = 0; i < 3; ++i) {
        b.ellipsoid({0.0f, chestLen * (0.30f + i * 0.17f), 0.0f}, {chestW * 1.22f, 0.012f, chestW * 1.05f}, N_CHEST, 10, 3);
    }
    for (int i = 0; i < 5; ++i) {
        float t = (float)i / 4.0f;
        b.cone({0.0f, chestLen * (0.18f + t * 0.72f), -chestW * 0.92f},
               {0.0f, chestLen * (0.18f + t * 0.72f) + 0.10f, -chestW * 1.45f}, 0.024f, N_CHEST, 5);
    }
    for (int side = 0; side < 2; ++side) {
        int sh = side == 0 ? N_SHOULDER_L : N_SHOULDER_R;
        int el = side == 0 ? N_ELBOW_L : N_ELBOW_R;
        int hd = side == 0 ? N_HAND_L : N_HAND_R;
        b.ellipsoid({0.0f, 0.0f, 0.0f}, glm::vec3(armR * 1.3f), sh, 8, 5);
        b.tube({0.0f, 0.0f, 0.0f}, {0.0f, -armUpper, 0.0f}, armR, armR * 0.9f, sh, 7, 3);
        b.tube({0.0f, 0.0f, 0.0f}, {0.0f, -armLower, 0.0f}, armR * 0.9f, armR * 0.75f, el, 7, 3);
        b.ellipsoid({0.0f, -0.03f, 0.0f}, {armR * 1.5f, armR * 1.9f, armR}, hd, 8, 5);
        for (int f = 0; f < 4; ++f) {
            float x = -0.045f + f * 0.030f;
            b.tube({x, -0.10f, 0.012f}, {x, -0.24f, 0.030f}, 0.011f, 0.007f, hd, 5, 2);
        }
        for (int f = 0; f < 3; ++f) {
            float x = -0.03f + f * 0.03f;
            b.cone({x, -0.10f, 0.02f}, {x, -0.23f, 0.07f}, 0.012f, hd, 5);
        }
    }
    for (int side = 0; side < 2; ++side) {
        int th = side == 0 ? N_THIGH_L : N_THIGH_R;
        int kn = side == 0 ? N_KNEE_L : N_KNEE_R;
        int ft = side == 0 ? N_FOOT_L : N_FOOT_R;
        b.tube({0.0f, 0.0f, 0.0f}, {0.0f, -thighLen, 0.0f}, legR, legR * 0.85f, th, 7, 3);
        b.tube({0.0f, 0.0f, 0.0f}, {0.0f, -shinLen, 0.0f}, legR * 0.85f, legR * 0.7f, kn, 7, 3);
        b.box({0.0f, -0.02f, 0.05f}, {0.06f, 0.03f, 0.13f}, ft);
    }
    for (int i = 0; i < 7; ++i) {
        float x = (i - 3) * 0.065f;
        b.tube({x, 0.0f, 0.0f}, {x * 1.5f, -0.55f - (i % 3) * 0.14f, -0.28f},
               0.016f, 0.004f, N_TENDRIL0 + i, 5, 3);
    }
}
struct Library {
    Mesh mesh[2];
    GLuint skin = 0;
    GLuint houndSkin = 0;
    GLuint wailerFace = 0;
        houndFace = 0;
    GLuint houndFace = 0;

    void init() {
        for (int k = 0; k < 2; ++k) {
            MeshBuilder b;
            buildMesh(k, b);
            mesh[k].upload(b.v);
        }
        skin = buildSkin();
        houndSkin = buildSkin(true);
        wailerFace = loadWailerFace();
        houndFace = loadHoundFace();
    }

    static GLuint loadWailerFace() {
        const char* paths[] = {"assets/wailer_face.pgm", "../assets/wailer_face.pgm"};
        std::ifstream file;
        for (const char* path : paths) {
            file.open(path, std::ios::binary);
            if (file) break;
            file.clear();
        }
        if (!file) return 0;

        std::string magic;
        int width = 0, height = 0, maxValue = 0;
        file >> magic >> width >> height >> maxValue;
        file.get();
        if (magic != "P5" || width <= 0 || height <= 0 || maxValue != 255 ||
            width > 512 || height > 512) return 0;

        std::vector<uint8_t> pixels((size_t)width * height);
        file.read(reinterpret_cast<char*>(pixels.data()), (std::streamsize)pixels.size());
        if (!file) return 0;

        GLuint texture = 0;
        glGenTextures(1, &texture);
        glBindTexture(GL_TEXTURE_2D, texture);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, width, height, 0, GL_RED, GL_UNSIGNED_BYTE, pixels.data());
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glBindTexture(GL_TEXTURE_2D, 0);
        return texture;
    }

    static GLuint loadHoundFace() {
        const char* paths[] = {"assets/hound_face.pgm", "../assets/hound_face.pgm"};
        std::ifstream file;
        for (const char* path : paths) {
            file.open(path, std::ios::binary);
            if (file) break;
            file.clear();
        }
        if (!file) return 0;
        std::string magic;
        int width = 0, height = 0, maxValue = 0;
        file >> magic >> width >> height >> maxValue;
        file.get();
        if (magic != "P5" || width <= 0 || height <= 0 || maxValue != 255 ||
            width > 512 || height > 512) return 0;
        std::vector<uint8_t> pixels((size_t)width * height);
        file.read(reinterpret_cast<char*>(pixels.data()), (std::streamsize)pixels.size());
        if (!file) return 0;
        GLuint texture = 0;
        glGenTextures(1, &texture);
        glBindTexture(GL_TEXTURE_2D, texture);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, width, height, 0, GL_RED, GL_UNSIGNED_BYTE, pixels.data());
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glBindTexture(GL_TEXTURE_2D, 0);
        return texture;
    }

    static GLuint buildSkin(bool hound = false) {
        const int S = 256;
        std::vector<uint8_t> px((size_t)S * S * 4);
        for (int y = 0; y < S; ++y) {
            for (int x = 0; x < S; ++x) {
                float u = (float)x / S, v = (float)y / S;
                float m = tex::fbm(u * 8.0f, v * 8.0f, 8, 4, 201);
                float vein = 1.0f - std::min(1.0f, std::fabs(tex::fbm(u * 6.0f, v * 6.0f, 6, 5, 211) - 0.5f) * 16.0f);
                float blotch = tex::clamp01((tex::fbm(u * 12.0f, v * 12.0f, 12, 3, 221) - 0.52f) * 3.4f);
                float pore = tex::fbm(u * 60.0f, v * 60.0f, 60, 2, 231);
                size_t i = ((size_t)y * S + x) * 4;
                if (hound) {
                    float fur = tex::fbm(u * 115.0f, v * 17.0f, 115, 3, 241);
                    float coat = tex::fbm(u * 13.0f, v * 13.0f, 13, 4, 251);
                    float fleck = tex::fbm(u * 47.0f, v * 47.0f, 47, 2, 261);
                    float k = (0.70f + 0.38f * coat) * (0.88f + 0.20f * fur) * (0.92f + 0.12f * fleck);
                    px[i + 0] = (uint8_t)std::clamp(116.0f * k, 0.0f, 255.0f);
                    px[i + 1] = (uint8_t)std::clamp(86.0f * k, 0.0f, 255.0f);
                    px[i + 2] = (uint8_t)std::clamp(66.0f * k, 0.0f, 255.0f);
                } else {
                    float k = (0.82f + 0.26f * m) * (0.96f + 0.06f * pore) * (1.0f - 0.34f * vein) * (1.0f - 0.22f * blotch);
                    px[i + 0] = (uint8_t)std::clamp(174.0f * k, 0.0f, 255.0f);
                    px[i + 1] = (uint8_t)std::clamp(174.0f * k, 0.0f, 255.0f);
                    px[i + 2] = (uint8_t)std::clamp(174.0f * k, 0.0f, 255.0f);
                }
                px[i + 3] = 255;
            }
        }
        GLuint t = 0;
        glGenTextures(1, &t);
        glBindTexture(GL_TEXTURE_2D, t);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, S, S, 0, GL_RGBA, GL_UNSIGNED_BYTE, px.data());
        glGenerateMipmap(GL_TEXTURE_2D);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glBindTexture(GL_TEXTURE_2D, 0);
        return t;
    }

    void destroy() {
        mesh[0].destroy();
        mesh[1].destroy();
        if (skin) glDeleteTextures(1, &skin);
        if (houndSkin) glDeleteTextures(1, &houndSkin);
        if (wailerFace) glDeleteTextures(1, &wailerFace);
        if (houndFace) glDeleteTextures(1, &houndFace);
        skin = 0;
        houndSkin = 0;
        wailerFace = 0;
    }
};

} // namespace monsters
