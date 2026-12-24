#pragma once
#include <algorithm>
#include <cstdio>
#include <string>

// Player settings, saved next to the exe as a small text file.
// The browser build used localStorage; this is the native equivalent.
struct Settings {
    int quality = 2;          // 0 low, 1 medium, 2 high
    int profile = 0;          // 0 bodycam, 1 handheld, 2 clean, 3 custom
    float sway = 100.0f, bob = 80.0f, breath = 60.0f, shake = 60.0f;
    float grain = 100.0f, distort = 50.0f, aberr = 60.0f, vignette = 100.0f;
    float sens = 22.0f;
    float vol = 70.0f;
    float fov = 74.0f;
    int difficulty = 1;       // 0 calm, 1 standard, 2 hard
    bool autoRes = true;
    bool reduceFlicker = false;
    float renderScale = 1.0f;

    static const char* path() { return "milxrooms.ini"; }

    void applyProfile(int p) {
        profile = p;
        if (p == 0) { sway = 100; bob = 80; breath = 60; shake = 60; grain = 100; distort = 50; aberr = 60; vignette = 100; }
        else if (p == 1) { sway = 100; bob = 100; breath = 80; shake = 100; grain = 50; distort = 0; aberr = 0; vignette = 60; }
        else if (p == 2) { sway = 0; bob = 20; breath = 0; shake = 0; grain = 0; distort = 0; aberr = 0; vignette = 20; }
    }

    void load() {
        FILE* f = std::fopen(path(), "rb");
        if (!f) return;
        char line[256];
        while (std::fgets(line, sizeof(line), f)) {
            char key[64];
            float value = 0.0f;
            if (std::sscanf(line, "%63[^=]=%f", key, &value) != 2) continue;
            std::string k(key);
            if (k == "quality") quality = std::clamp((int)value, 0, 2);
            else if (k == "profile") profile = std::clamp((int)value, 0, 3);
            else if (k == "sway") sway = std::clamp(value, 0.0f, 100.0f);
            else if (k == "bob") bob = std::clamp(value, 0.0f, 100.0f);
            else if (k == "breath") breath = std::clamp(value, 0.0f, 100.0f);
            else if (k == "shake") shake = std::clamp(value, 0.0f, 100.0f);
            else if (k == "grain") grain = std::clamp(value, 0.0f, 100.0f);
            else if (k == "distort") distort = std::clamp(value, 0.0f, 100.0f);
            else if (k == "aberr") aberr = std::clamp(value, 0.0f, 100.0f);
            else if (k == "vignette") vignette = std::clamp(value, 0.0f, 100.0f);
            else if (k == "sens") sens = std::clamp(value, 6.0f, 45.0f);
            else if (k == "vol") vol = std::clamp(value, 0.0f, 100.0f);
            else if (k == "fov") fov = std::clamp(value, 55.0f, 95.0f);
            else if (k == "difficulty") difficulty = std::clamp((int)value, 0, 2);
            else if (k == "autoRes") autoRes = value > 0.5f;
            else if (k == "reduceFlicker") reduceFlicker = value > 0.5f;
            else if (k == "renderScale") renderScale = std::clamp(value, 0.55f, 1.0f);
        }
        std::fclose(f);
    }

    void save() const {
        FILE* f = std::fopen(path(), "wb");
        if (!f) return;
        std::fprintf(f, "quality=%d\nprofile=%d\n", quality, profile);
        std::fprintf(f, "sway=%.0f\nbob=%.0f\nbreath=%.0f\nshake=%.0f\n", sway, bob, breath, shake);
        std::fprintf(f, "grain=%.0f\ndistort=%.0f\naberr=%.0f\nvignette=%.0f\n", grain, distort, aberr, vignette);
        std::fprintf(f, "sens=%.0f\nvol=%.0f\nfov=%.0f\n", sens, vol, fov);
        std::fprintf(f, "difficulty=%d\nautoRes=%d\nreduceFlicker=%d\nrenderScale=%.2f\n",
                     difficulty, autoRes ? 1 : 0, reduceFlicker ? 1 : 0, renderScale);
        std::fclose(f);
    }
};

struct QualityPreset {
    int shadowSize;
    bool bloom;
    bool reflect;
    int lamps;
    float maxScale;
};

inline QualityPreset qualityPreset(int q) {
    if (q <= 0) return {0, false, false, 4, 0.80f};
    if (q == 1) return {512, true, false, 6, 1.00f};
    return {1024, true, true, 10, 1.00f};
}

inline float difficultySpeed(int d) { return d <= 0 ? 0.80f : (d >= 2 ? 1.24f : 1.0f); }
inline float difficultyDamage(int d) { return d <= 0 ? 0.55f : (d >= 2 ? 1.40f : 1.0f); }
inline float difficultyRegen(int d) { return d <= 0 ? 1.60f : (d >= 2 ? 0.80f : 1.0f); }
