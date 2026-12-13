#pragma once
#include <GL/glew.h>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

// Procedural sprite art for the pickup and eye glow. No images loaded.
namespace sprites {

struct Canvas {
    int w = 0, h = 0;
    std::vector<uint8_t> px;

    Canvas(int width, int height) : w(width), h(height), px((size_t)width * height * 4, 0) {}

};

inline GLuint upload(const Canvas& c, bool mipmaps) {
    // Canvas rows run top to bottom; GL wants the first row at the bottom.
    std::vector<uint8_t> flipped(c.px.size());
    for (int y = 0; y < c.h; ++y) {
        std::memcpy(&flipped[(size_t)y * c.w * 4],
                    &c.px[(size_t)(c.h - 1 - y) * c.w * 4], (size_t)c.w * 4);
    }
    GLuint tex = 0;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, c.w, c.h, 0, GL_RGBA, GL_UNSIGNED_BYTE, flipped.data());
    if (mipmaps) {
        glGenerateMipmap(GL_TEXTURE_2D);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    } else {
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    }
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glBindTexture(GL_TEXTURE_2D, 0);
    return tex;
}

inline GLuint buildGlow() {
    Canvas c(64, 64);
    for (int y = 0; y < 64; ++y) {
        for (int x = 0; x < 64; ++x) {
            float dx = (x + 0.5f - 32.0f) / 32.0f;
            float dy = (y + 0.5f - 32.0f) / 32.0f;
            float d = std::sqrt(dx * dx + dy * dy);
            float a = std::max(0.0f, 1.0f - d);
            a = a * a * a;
            c.px[((size_t)y * 64 + x) * 4 + 0] = 255;
            c.px[((size_t)y * 64 + x) * 4 + 1] = 255;
            c.px[((size_t)y * 64 + x) * 4 + 2] = 255;
            c.px[((size_t)y * 64 + x) * 4 + 3] = (uint8_t)(a * 255.0f);
        }
    }
    return upload(c, false);
}

} // namespace sprites
