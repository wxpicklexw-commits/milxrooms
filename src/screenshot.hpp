#pragma once
#include <cstdint>
#include <cstdio>
#include <vector>

// Minimal PNG writer (stored deflate blocks) used only for the headless self-test.
namespace png {

struct Crc {
    uint32_t table[256];
    Crc() {
        for (uint32_t n = 0; n < 256; ++n) {
            uint32_t c = n;
            for (int k = 0; k < 8; ++k) c = (c & 1u) ? 0xEDB88320u ^ (c >> 1) : c >> 1;
            table[n] = c;
        }
    }
};

inline uint32_t crc32(const uint8_t* data, size_t len, uint32_t crc = 0xFFFFFFFFu) {
    static Crc c;
    for (size_t i = 0; i < len; ++i) crc = c.table[(crc ^ data[i]) & 0xFFu] ^ (crc >> 8);
    return crc;
}

inline void put32(std::vector<uint8_t>& out, uint32_t v) {
    out.push_back((uint8_t)(v >> 24)); out.push_back((uint8_t)(v >> 16));
    out.push_back((uint8_t)(v >> 8));  out.push_back((uint8_t)v);
}

inline void chunk(std::vector<uint8_t>& out, const char* type, const std::vector<uint8_t>& data) {
    put32(out, (uint32_t)data.size());
    size_t start = out.size();
    out.insert(out.end(), type, type + 4);
    out.insert(out.end(), data.begin(), data.end());
    uint32_t crc = crc32(out.data() + start, out.size() - start) ^ 0xFFFFFFFFu;
    put32(out, crc);
}

// pixels: RGBA, top row first.
inline bool write(const char* path, int w, int h, const std::vector<uint8_t>& pixels) {
    std::vector<uint8_t> raw;
    raw.reserve((size_t)h * (w * 4 + 1));
    for (int y = 0; y < h; ++y) {
        raw.push_back(0);
        const uint8_t* row = pixels.data() + (size_t)y * w * 4;
        raw.insert(raw.end(), row, row + (size_t)w * 4);
    }

    std::vector<uint8_t> z;
    z.push_back(0x78); z.push_back(0x01);
    size_t offset = 0;
    while (offset < raw.size()) {
        size_t len = raw.size() - offset;
        if (len > 65535) len = 65535;
        bool last = (offset + len == raw.size());
        z.push_back(last ? 1 : 0);
        z.push_back((uint8_t)(len & 0xFF)); z.push_back((uint8_t)(len >> 8));
        z.push_back((uint8_t)(~len & 0xFF)); z.push_back((uint8_t)((~len >> 8) & 0xFF));
        z.insert(z.end(), raw.begin() + offset, raw.begin() + offset + len);
        offset += len;
    }
    uint32_t a = 1, b = 0;
    for (uint8_t v : raw) { a = (a + v) % 65521; b = (b + a) % 65521; }
    put32(z, (b << 16) | a);

    std::vector<uint8_t> out = {137, 80, 78, 71, 13, 10, 26, 10};
    std::vector<uint8_t> ihdr;
    put32(ihdr, (uint32_t)w); put32(ihdr, (uint32_t)h);
    ihdr.push_back(8); ihdr.push_back(6); ihdr.push_back(0); ihdr.push_back(0); ihdr.push_back(0);
    chunk(out, "IHDR", ihdr);
    chunk(out, "IDAT", z);
    chunk(out, "IEND", {});

    FILE* f = std::fopen(path, "wb");
    if (!f) return false;
    size_t written = std::fwrite(out.data(), 1, out.size(), f);
    std::fclose(f);
    return written == out.size();
}

} // namespace png
