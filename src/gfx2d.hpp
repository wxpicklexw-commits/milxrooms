#pragma once
#include <glm/glm.hpp>

#include <string>
#include <vector>

#include "font.hpp"

// CPU-built textured quads for HUD text, world text and billboard sprites.
struct SpriteVertex {
    glm::vec3 p;
    glm::vec2 uv;
    glm::vec4 color;
};

struct Batch {
    std::vector<SpriteVertex> verts;

    void clear() { verts.clear(); }
    bool empty() const { return verts.empty(); }

    void quad(glm::vec3 a, glm::vec3 b, glm::vec3 c, glm::vec3 d,
              glm::vec2 uv0, glm::vec2 uv1, glm::vec4 col) {
        SpriteVertex v[6];
        v[0] = {a, {uv0.x, uv0.y}, col};
        v[1] = {b, {uv1.x, uv0.y}, col};
        v[2] = {c, {uv1.x, uv1.y}, col};
        v[3] = {a, {uv0.x, uv0.y}, col};
        v[4] = {c, {uv1.x, uv1.y}, col};
        v[5] = {d, {uv0.x, uv1.y}, col};
        verts.insert(verts.end(), std::begin(v), std::end(v));
    }
};

namespace gfx {

// Screen rectangle in pixels, top-left origin, turned into NDC.
inline void screenRect(Batch& b, float x, float y, float w, float h,
                       float screenW, float screenH, glm::vec4 col,
                       glm::vec2 uv0 = {0.0f, 0.0f}, glm::vec2 uv1 = {1.0f, 1.0f}) {
    float x0 = x / screenW * 2.0f - 1.0f;
    float x1 = (x + w) / screenW * 2.0f - 1.0f;
    float y0 = 1.0f - y / screenH * 2.0f;
    float y1 = 1.0f - (y + h) / screenH * 2.0f;
    b.quad({x0, y0, 0.0f}, {x1, y0, 0.0f}, {x1, y1, 0.0f}, {x0, y1, 0.0f}, uv0, uv1, col);
}

inline void solidRect(Batch& b, float x, float y, float w, float h,
                      float screenW, float screenH, glm::vec4 col) {
    float u, v;
    font::solidUV(u, v);
    screenRect(b, x, y, w, h, screenW, screenH, col, {u, v}, {u, v});
}

// Screen text. scale is the size of one glyph pixel in screen pixels.
inline void text(Batch& b, float x, float y, float scale, const std::string& s,
                 glm::vec4 col, float screenW, float screenH) {
    float cursor = x;
    for (char raw : s) {
        unsigned char ch = (unsigned char)raw;
        if (ch >= 'a' && ch <= 'z') ch = (unsigned char)(ch - 32);
        if (ch == ' ') { cursor += font::ADVANCE * scale; continue; }
        float u0, v0, u1, v1;
        font::glyphUV((char)ch, u0, v0, u1, v1);
        float x0 = cursor / screenW * 2.0f - 1.0f;
        float x1 = (cursor + font::GLYPH_W * scale) / screenW * 2.0f - 1.0f;
        float y0 = 1.0f - y / screenH * 2.0f;
        float y1 = 1.0f - (y + font::GLYPH_H * scale) / screenH * 2.0f;
        b.quad({x0, y0, 0.0f}, {x1, y0, 0.0f}, {x1, y1, 0.0f}, {x0, y1, 0.0f},
               {u0, v0}, {u1, v1}, col);
        cursor += font::ADVANCE * scale;
    }
}

inline void textCentered(Batch& b, float centerX, float y, float scale, const std::string& s,
                         glm::vec4 col, float screenW, float screenH) {
    text(b, centerX - font::textWidth(s, scale) * 0.5f, y, scale, s, col, screenW, screenH);
}

// Text laid flat on a surface: origin is the bottom-left corner of the first glyph,
// right and up are unit vectors on the surface.
inline void worldText(Batch& b, glm::vec3 origin, glm::vec3 right, glm::vec3 up,
                      float height, const std::string& s, glm::vec4 col) {
    float scale = height / font::GLYPH_H;
    glm::vec3 cursor = origin;
    for (char raw : s) {
        unsigned char ch = (unsigned char)raw;
        if (ch >= 'a' && ch <= 'z') ch = (unsigned char)(ch - 32);
        if (ch == ' ') { cursor += right * (font::ADVANCE * scale); continue; }
        float u0, v0, u1, v1;
        font::glyphUV((char)ch, u0, v0, u1, v1);
        glm::vec3 a = cursor;
        glm::vec3 bb = cursor + right * (font::GLYPH_W * scale);
        glm::vec3 c = cursor + right * (font::GLYPH_W * scale) + up * height;
        glm::vec3 d = cursor + up * height;
        // a is the bottom-left corner, so the atlas v axis is flipped here.
        b.quad(a, bb, c, d, {u0, v1}, {u1, v0}, col);
        cursor += right * (font::ADVANCE * scale);
    }
}

// Camera-facing quad centered on `center`.
inline void billboard(Batch& b, glm::vec3 center, glm::vec3 camRight, glm::vec3 camUp,
                      float width, float height, glm::vec4 col,
                      glm::vec2 uv0 = {0.0f, 0.0f}, glm::vec2 uv1 = {1.0f, 1.0f}) {
    glm::vec3 r = camRight * (width * 0.5f);
    glm::vec3 u = camUp * (height * 0.5f);
    b.quad(center - r - u, center + r - u, center + r + u, center - r + u, uv0, uv1, col);
}

} // namespace gfx
