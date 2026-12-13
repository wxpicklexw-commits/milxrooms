#pragma once
#include "gfx2d.hpp"
#include "maps.hpp"
#include "settings.hpp"
#include "util.hpp"
#include "version.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

// Native menu, settings, pause and end screens. Immediate mode: every frame
// rebuilds the widget list, so keyboard focus and mouse hit tests stay in sync.
// The main menu is drawn over the live 3D scene, with a cinematic left column.
enum Screen { SCR_MAIN, SCR_SETTINGS, SCR_CONTROLS, SCR_CREDITS, SCR_PAUSE, SCR_DEAD, SCR_WON, SCR_PLAY };

enum MenuAction {
    ACT_NONE = 0, ACT_PLAY, ACT_NEXT_MAP, ACT_SETTINGS, ACT_CONTROLS, ACT_CREDITS,
    ACT_BACK, ACT_RESUME, ACT_RESTART, ACT_MENU, ACT_QUIT, ACT_SETTING, ACT_RESET_SETTINGS,
    ACT_MAP
};

// Scale the 1600x900 layout to the current window without clipping the panels.
inline float uiScale(float W, float H) {
    return std::max(0.33f, std::min(W / 1600.0f, H / 900.0f));
}

struct Menu {
    Screen screen = SCR_MAIN;
    Screen back = SCR_MAIN;
    int map = 0;
    int sel = 0;
    int cursor = 0;
    float mx = 0.0f, my = 0.0f;
    bool clicked = false;
    int action = ACT_NONE;
    std::string toast;
    float toastTimer = 0.0f;
    float time = 0.0f;
    float fade = 0.0f;
    std::string renderer;
    std::string cause;
    std::string stats;
    std::string pauseStats;

    std::vector<int> kinds;      // 0 button, 1 slider, 2 toggle, 3 cycle
    std::vector<int> acts;
    std::vector<float*> values;
    std::vector<float> los, his, steps;
    std::vector<bool*> bools;
    std::vector<int*> ints;
    std::vector<int> maxs;

    void resetWidgets() {
        kinds.clear(); acts.clear(); values.clear(); los.clear(); his.clear();
        steps.clear(); bools.clear(); ints.clear(); maxs.clear();
        cursor = 0;
    }

    bool hovered(float x, float y, float w, float h) const {
        return mx >= x && mx <= x + w && my >= y && my <= y + h;
    }

    void text(Batch& b, float W, float H, float x, float y, float s, const std::string& t, glm::vec4 c) {
        gfx::text(b, x, y, s, t, c, W, H);
    }

    void right(Batch& b, float W, float H, float rx, float y, float s, const std::string& t, glm::vec4 c) {
        text(b, W, H, rx - font::textWidth(t, s), y, s, t, c);
    }

    // Letter-spaced small caps for the cinematic labels.
    void tracked(Batch& b, float W, float H, float x, float y, float s, const std::string& t,
                 glm::vec4 c, float gap) {
        float cx = x;
        for (char ch : t) {
            text(b, W, H, cx, y, s, std::string(1, ch), c);
            cx += font::ADVANCE * s + gap;
        }
    }

    void wrap(Batch& b, float W, float H, float x, float y, float w, float s,
              const std::string& t, glm::vec4 c) {
        std::string line;
        float lh = (font::GLYPH_H + 4.0f) * s;
        auto flush = [&]() {
            if (line.empty()) return;
            text(b, W, H, x, y, s, line, c);
            y += lh;
            line.clear();
        };
        size_t i = 0;
        while (i < t.size()) {
            if (t[i] == '\n') { flush(); ++i; continue; }
            size_t j = t.find_first_of(" \n", i);
            std::string word = t.substr(i, j == std::string::npos ? std::string::npos : j - i);
            std::string test = line.empty() ? word : line + " " + word;
            if (font::textWidth(test, s) > w && !line.empty()) {
                flush();
                line = word;
            } else {
                line = test;
            }
            if (j == std::string::npos) break;
            i = j + 1;
            if (t[j] == '\n') flush();
        }
        flush();
    }

    void panel(Batch& b, float W, float H, float x, float y, float w, float h, float k, bool accent = false) {
        gfx::solidRect(b, x + 5.0f * k, y + 7.0f * k, w, h, W, H, {0.0f, 0.0f, 0.0f, 0.32f});
        gfx::solidRect(b, x, y, w, h, W, H, {0.028f, 0.031f, 0.032f, 0.93f});
        gfx::solidRect(b, x, y, w, 1.5f * k, W, H, {0.30f, 0.27f, 0.20f, 0.85f});
        gfx::solidRect(b, x, y + h - 1.5f * k, w, 1.5f * k, W, H, {0.07f, 0.07f, 0.06f, 0.9f});
        gfx::solidRect(b, x, y, 1.5f * k, h, W, H, {0.12f, 0.12f, 0.10f, 0.9f});
        gfx::solidRect(b, x + w - 1.5f * k, y, 1.5f * k, h, W, H, {0.12f, 0.12f, 0.10f, 0.9f});
        if (accent) gfx::solidRect(b, x, y, 3.0f * k, h, W, H, {0.86f, 0.69f, 0.38f, 0.95f});
    }

    void keyBadge(Batch& b, float W, float H, float x, float y, const std::string& key, float k) {
        float s = 2.0f * k;
        float w = std::max(28.0f * k, font::textWidth(key, s) + 14.0f * k);
        gfx::solidRect(b, x, y, w, 22.0f * k, W, H, {0.09f, 0.09f, 0.08f, 0.95f});
        gfx::solidRect(b, x, y, w, 1.0f * k, W, H, {0.42f, 0.37f, 0.27f, 0.9f});
        gfx::solidRect(b, x, y + 21.0f * k, w, 1.0f * k, W, H, {0.02f, 0.02f, 0.02f, 0.9f});
        gfx::textCentered(b, x + w * 0.5f, y + 4.0f * k, s, key, {0.90f, 0.86f, 0.72f, 1.0f}, W, H);
    }

    void section(Batch& b, float W, float H, float x, float y, float w, const std::string& label, float k) {
        text(b, W, H, x, y, 2.0f * k, label, {0.55f, 0.52f, 0.42f, 1.0f});
        gfx::solidRect(b, x, y + 18.0f * k, w, 1.0f * k, W, H, {0.20f, 0.19f, 0.15f, 0.8f});
    }

    void bracket(Batch& b, float W, float H, float x, float y, float w, float h, float k) {
        glm::vec4 c(0.86f, 0.69f, 0.38f, 0.55f);
        float t = 1.0f * k, s = 16.0f * k;
        gfx::solidRect(b, x, y, s, t, W, H, c);
        gfx::solidRect(b, x, y, t, s, W, H, c);
        gfx::solidRect(b, x + w - s, y, s, t, W, H, c);
        gfx::solidRect(b, x + w - t, y, t, s, W, H, c);
        gfx::solidRect(b, x, y + h - t, s, t, W, H, c);
        gfx::solidRect(b, x, y + h - s, t, s, W, H, c);
        gfx::solidRect(b, x + w - s, y + h - t, s, t, W, H, c);
        gfx::solidRect(b, x + w - t, y + h - s, t, s, W, H, c);
    }

    bool button(Batch& b, float W, float H, float x, float y, float w, float h,
                const std::string& label, int act, bool primary = false) {
        int idx = cursor++;
        float k = uiScale(W, H);
        bool hot = hovered(x, y, w, h);
        if (hot) sel = idx;
        bool focus = sel == idx;
        float pulse = 0.5f + 0.5f * std::sin(time * 4.0f);
        glm::vec4 fill = primary ? glm::vec4(0.15f, 0.12f, 0.05f, 0.94f) : glm::vec4(0.045f, 0.048f, 0.045f, 0.88f);
        if (focus) fill = primary ? glm::vec4(0.26f, 0.20f, 0.07f, 0.98f) : glm::vec4(0.11f, 0.11f, 0.08f, 0.95f);
        gfx::solidRect(b, x + 3.0f * k, y + 4.0f * k, w, h, W, H, {0.0f, 0.0f, 0.0f, 0.30f});
        gfx::solidRect(b, x, y, w, h, W, H, fill);
        glm::vec4 edge = focus ? glm::vec4(0.95f, 0.78f, 0.42f, 0.75f + 0.25f * pulse)
                               : glm::vec4(0.26f, 0.24f, 0.18f, 0.9f);
        gfx::solidRect(b, x, y, w, 1.5f * k, W, H, edge);
        gfx::solidRect(b, x, y + h - 1.5f * k, w, 1.5f * k, W, H, edge);
        gfx::solidRect(b, x, y, 3.0f * k, h, W, H,
                       focus ? glm::vec4(0.95f, 0.78f, 0.42f, 1.0f) : glm::vec4(0.22f, 0.20f, 0.15f, 0.9f));
        float s = std::max(2.0f, 3.0f * k);
        gfx::text(b, x + 18.0f * k, y + (h - font::GLYPH_H * s) * 0.5f, s, label,
                  focus ? glm::vec4(1.0f, 0.93f, 0.74f, 1.0f) : glm::vec4(0.87f, 0.85f, 0.72f, 1.0f), W, H);
        if (focus) {
            float ax = x + w - 24.0f * k;
            float ay = y + h * 0.5f;
            gfx::solidRect(b, ax, ay - 6.0f * k, 2.0f * k, 6.0f * k, W, H, {0.95f, 0.78f, 0.42f, 1.0f});
            gfx::solidRect(b, ax + 4.0f * k, ay, 2.0f * k, 6.0f * k, W, H, {0.95f, 0.78f, 0.42f, 1.0f});
        }
        kinds.push_back(0);
        acts.push_back(act);
        if (hot && clicked) {
            action = act;
            return true;
        }
        return false;
    }

    // Main-menu list entry: number, label, right-aligned meta and a focus bar.
    bool navItem(Batch& b, float W, float H, float x, float y, float w, float h, int n,
                 const std::string& label, const std::string& meta, int act, bool primary = false) {
        int idx = cursor++;
        float k = uiScale(W, H);
        bool hot = hovered(x, y, w, h);
        if (hot) sel = idx;
        bool focus = sel == idx;
        glm::vec4 cream(0.88f, 0.86f, 0.74f, focus ? 1.0f : 0.82f);
        glm::vec4 amber(0.95f, 0.78f, 0.42f, 1.0f);
        if (focus) {
            gfx::solidRect(b, x, y, w, h, W, H, {0.10f, 0.093f, 0.065f, 0.82f});
            gfx::solidRect(b, x, y, w, 1.0f * k, W, H, {0.55f, 0.46f, 0.26f, 0.55f});
            gfx::solidRect(b, x, y + h - 1.0f * k, w, 1.0f * k, W, H, {0.22f, 0.20f, 0.14f, 0.9f});
            gfx::solidRect(b, x, y, 3.0f * k, h, W, H, amber);
        }
        char num[4];
        std::snprintf(num, sizeof(num), "%02d", n);
        text(b, W, H, x + 12.0f * k, y + (h - font::GLYPH_H * 2.2f * k) * 0.5f, 2.2f * k, num,
             focus ? amber : glm::vec4(0.42f, 0.40f, 0.33f, 1.0f));
        text(b, W, H, x + 50.0f * k, y + (h - font::GLYPH_H * 3.4f * k) * 0.5f, 3.4f * k, label, cream);
        if (!meta.empty()) {
            right(b, W, H, x + w - 18.0f * k, y + (h - font::GLYPH_H * 1.8f * k) * 0.5f, 1.8f * k, meta,
                  focus ? glm::vec4(0.90f, 0.78f, 0.55f, 0.95f) : glm::vec4(0.46f, 0.44f, 0.36f, 0.9f));
        }
        kinds.push_back(0);
        acts.push_back(act);
        if (hot && clicked) {
            action = act;
            return true;
        }
        return false;
    }

    bool slider(Batch& b, float W, float H, float x, float y, float w, const std::string& label,
                float& v, float lo, float hi, float step) {
        int idx = cursor++;
        float k = uiScale(W, H);
        float labelW = 300.0f * k;
        float trackX = x + labelW;
        float trackW = std::max(60.0f, w - labelW - 70.0f * k);
        float trackY = y + 9.0f * k;
        float trackH = 5.0f * k;
        bool hot = hovered(trackX, y - 4.0f * k, trackW, 26.0f * k);
        if (hot) sel = idx;
        bool focus = sel == idx;
        glm::vec4 cream(0.88f, 0.86f, 0.74f, 1.0f);
        glm::vec4 amber(0.90f, 0.72f, 0.40f, 1.0f);
        text(b, W, H, x, y, 2.4f * k, label, focus ? amber : cream);
        gfx::solidRect(b, trackX, trackY, trackW, trackH, W, H, {0.08f, 0.08f, 0.07f, 0.95f});
        float t = (v - lo) / std::max(hi - lo, 0.001f);
        gfx::solidRect(b, trackX, trackY, trackW * t, trackH, W, H,
                       focus ? amber : glm::vec4(0.55f, 0.50f, 0.34f, 1.0f));
        gfx::solidRect(b, trackX + trackW * t - 4.0f * k, trackY - 5.0f * k, 8.0f * k, trackH + 10.0f * k,
                       W, H, cream);
        char buf[32];
        std::snprintf(buf, sizeof(buf), "%.0f", v);
        text(b, W, H, x + w - 56.0f * k, y, 2.6f * k, buf, glm::vec4(0.72f, 0.70f, 0.60f, 1.0f));
        kinds.push_back(1);
        acts.push_back(0);
        values.push_back(&v);
        los.push_back(lo);
        his.push_back(hi);
        steps.push_back(step);
        if (hot && clicked) {
            float nt = std::clamp((mx - trackX) / trackW, 0.0f, 1.0f);
            v = lo + (hi - lo) * nt;
            if (step > 0.0f) v = std::round(v / step) * step;
            action = ACT_SETTING;
            return true;
        }
        return false;
    }

    bool toggle(Batch& b, float W, float H, float x, float y, float w, const std::string& label, bool& v) {
        int idx = cursor++;
        float k = uiScale(W, H);
        bool hot = hovered(x, y - 4.0f * k, w, 26.0f * k);
        if (hot) sel = idx;
        bool focus = sel == idx;
        glm::vec4 cream(0.88f, 0.86f, 0.74f, 1.0f);
        glm::vec4 amber(0.90f, 0.72f, 0.40f, 1.0f);
        text(b, W, H, x, y, 2.6f * k, label, focus ? amber : cream);
        float bx = x + w - 90.0f * k;
        gfx::solidRect(b, bx, y - 2.0f * k, 84.0f * k, 22.0f * k, W, H,
                       v ? glm::vec4(0.16f, 0.28f, 0.15f, 0.95f) : glm::vec4(0.08f, 0.08f, 0.07f, 0.95f));
        float knobX = bx + (v ? 64.0f * k : 2.0f * k);
        gfx::solidRect(b, knobX, y, 18.0f * k, 18.0f * k, W, H,
                       v ? glm::vec4(0.62f, 0.95f, 0.60f, 1.0f) : glm::vec4(0.55f, 0.53f, 0.45f, 1.0f));
        text(b, W, H, bx + 10.0f * k, y + 2.0f * k, 2.4f * k, v ? "ON" : "OFF",
             v ? glm::vec4(0.62f, 0.95f, 0.60f, 1.0f) : glm::vec4(0.70f, 0.68f, 0.58f, 1.0f));
        kinds.push_back(2);
        acts.push_back(0);
        bools.push_back(&v);
        if (hot && clicked) {
            v = !v;
            action = ACT_SETTING;
            return true;
        }
        return false;
    }

    bool cycle(Batch& b, float W, float H, float x, float y, float w, const std::string& label,
               int& v, const char* const* names, int n) {
        int idx = cursor++;
        float k = uiScale(W, H);
        bool hot = hovered(x, y - 4.0f * k, w, 26.0f * k);
        if (hot) sel = idx;
        bool focus = sel == idx;
        glm::vec4 cream(0.88f, 0.86f, 0.74f, 1.0f);
        glm::vec4 amber(0.90f, 0.72f, 0.40f, 1.0f);
        text(b, W, H, x, y, 2.4f * k, label, focus ? amber : cream);
        float bx = x + 300.0f * k;
        gfx::solidRect(b, bx, y - 2.0f * k, w - 300.0f * k, 22.0f * k, W, H,
                       focus ? glm::vec4(0.28f, 0.22f, 0.09f, 0.96f) : glm::vec4(0.06f, 0.06f, 0.05f, 0.9f));
        text(b, W, H, bx + 12.0f * k, y + 2.0f * k, 2.4f * k, names[std::clamp(v, 0, n - 1)],
             focus ? glm::vec4(1.0f, 0.92f, 0.70f, 1.0f) : glm::vec4(0.72f, 0.70f, 0.60f, 1.0f));
        float ax = bx + w - 300.0f * k - 18.0f * k;
        gfx::solidRect(b, ax, y + 5.0f * k, 2.0f * k, 6.0f * k, W, H, focus ? amber : glm::vec4(0.35f, 0.33f, 0.27f, 1.0f));
        gfx::solidRect(b, ax + 4.0f * k, y + 11.0f * k, 2.0f * k, 6.0f * k, W, H, focus ? amber : glm::vec4(0.35f, 0.33f, 0.27f, 1.0f));
        kinds.push_back(3);
        acts.push_back(0);
        ints.push_back(&v);
        maxs.push_back(n - 1);
        if (hot && clicked) {
            v = (v + 1) % n;
            action = ACT_SETTING;
            return true;
        }
        return false;
    }

    void key(int k) {
        int n = std::max(cursor, 1);
        if (k == 265) sel = (sel + n - 1) % n;            // GLFW_KEY_UP
        else if (k == 264) sel = (sel + 1) % n;           // GLFW_KEY_DOWN
        else if (k == 263 || k == 262) {                  // LEFT / RIGHT
            int dir = k == 262 ? 1 : -1;
            if (sel < (int)kinds.size()) {
                if (kinds[sel] == 1 && sel < (int)values.size()) {
                    float nv = *values[sel] + dir * steps[sel];
                    *values[sel] = std::clamp(nv, los[sel], his[sel]);
                    action = ACT_SETTING;
                } else if (kinds[sel] == 2 && sel < (int)bools.size()) {
                    *bools[sel] = !*bools[sel];
                    action = ACT_SETTING;
                } else if (kinds[sel] == 3 && sel < (int)ints.size()) {
                    int hi = sel < (int)maxs.size() ? maxs[sel] : 2;
                    *ints[sel] = std::clamp(*ints[sel] + dir, 0, hi);
                    action = ACT_SETTING;
                }
            }
        } else if (k == 257) {                            // ENTER
            if (sel < (int)kinds.size()) {
                if (kinds[sel] == 0 && sel < (int)acts.size() && acts[sel] != 0) {
                    action = acts[sel];
                } else if (kinds[sel] == 2 && sel < (int)bools.size()) {
                    *bools[sel] = !*bools[sel];
                    action = ACT_SETTING;
                } else if (kinds[sel] == 3 && sel < (int)ints.size()) {
                    int hi = sel < (int)maxs.size() ? maxs[sel] : 2;
                    *ints[sel] = (*ints[sel] + 1) % (hi + 1);
                    action = ACT_SETTING;
                }
            }
        }
    }

    // ---- shared furniture -------------------------------------------------
    void backdrop(Batch& b, float W, float H, float k, bool main) {
        if (main) {
            // A wide cinematic shade on the left keeps text readable over the 3D scene.
            const int strips = 22;
            float sw = 680.0f * k / strips;
            for (int i = 0; i < strips; ++i) {
                float t = (float)i / (float)(strips - 1);
                float a = 0.93f;
                if (t > 0.80f) a *= std::max(0.0f, 1.0f - (t - 0.80f) / 0.20f);
                gfx::solidRect(b, i * sw, 0.0f, sw + 1.0f, H, W, H, {0.010f, 0.012f, 0.011f, a});
            }
            for (int i = 0; i < 8; ++i) {
                float t = (float)i / 8.0f;
                gfx::solidRect(b, 0.0f, H - (i + 1) * H * 0.05f, W, H * 0.05f + 1.0f, W, H,
                               {0.010f, 0.012f, 0.013f, 0.05f + 0.03f * t});
            }
        } else {
            gfx::solidRect(b, 0.0f, 0.0f, W, H, W, H, {0.010f, 0.012f, 0.013f, 0.56f});
        }
        // Fine scan lines and edge falloff for a field-monitor feel.
        for (float y = 0.0f; y < H; y += 4.0f) {
            gfx::solidRect(b, 0.0f, y, W, 1.0f, W, H, {0.0f, 0.0f, 0.0f, main ? 0.035f : 0.045f});
        }
        for (int i = 0; i < 10; ++i) {
            float t = (float)i / 10.0f;
            float a = 0.055f * (1.0f - t);
            gfx::solidRect(b, 0.0f, t * H * 0.26f, W, H * 0.028f + 1.0f, W, H, {0.0f, 0.0f, 0.0f, a});
            gfx::solidRect(b, 0.0f, H - (t + 1.0f) * H * 0.026f, W, H * 0.028f + 1.0f, W, H,
                           {0.0f, 0.0f, 0.0f, a});
        }
    }

    void frameBars(Batch& b, float W, float H, float k, const std::string& rec) {
        gfx::solidRect(b, 0.0f, 0.0f, W, 52.0f * k, W, H, {0.012f, 0.014f, 0.013f, 0.68f});
        gfx::solidRect(b, 0.0f, 52.0f * k, W, 1.0f * k, W, H, {0.72f, 0.58f, 0.32f, 0.55f});
        gfx::solidRect(b, 0.0f, H - 44.0f * k, W, 44.0f * k, W, H, {0.012f, 0.014f, 0.013f, 0.72f});
        gfx::solidRect(b, 0.0f, H - 44.0f * k, W, 1.0f * k, W, H, {0.45f, 0.38f, 0.24f, 0.5f});
        float dot = 0.55f + 0.45f * std::sin(time * 3.2f);
        gfx::solidRect(b, 46.0f * k, 22.0f * k, 8.0f * k, 8.0f * k, W, H, {0.90f, 0.20f, 0.16f, dot});
        text(b, W, H, 62.0f * k, 20.0f * k, 1.9f * k, "REC", {0.88f, 0.64f, 0.55f, 0.95f});
        tracked(b, W, H, 110.0f * k, 20.0f * k, 1.9f * k, "ECLIPSE ESCAPE // FIELD UNIT 04",
                {0.62f, 0.60f, 0.51f, 0.95f}, 1.4f * k);
        right(b, W, H, W - 46.0f * k, 20.0f * k, 1.9f * k, rec, {0.66f, 0.64f, 0.55f, 0.95f});
    }

    void footer(Batch& b, float W, float H, float k, const std::string& note) {
        text(b, W, H, 46.0f * k, H - 30.0f * k, 1.8f * k, note, {0.56f, 0.54f, 0.45f, 0.95f});
        right(b, W, H, W - 46.0f * k, H - 30.0f * k, 1.8f * k,
              std::string("BUILD ") + MILX_VERSION + " / OPENGL 3.3", {0.40f, 0.39f, 0.33f, 0.9f});
    }

    void draw(Batch& b, float W, float H, Settings& s) {
        resetWidgets();
        float k = uiScale(W, H);
        glm::vec4 cream(0.88f, 0.86f, 0.74f, 1.0f);
        glm::vec4 amber(0.90f, 0.72f, 0.40f, 1.0f);
        glm::vec4 dim(0.62f, 0.60f, 0.52f, 0.95f);
        glm::vec4 faint(0.40f, 0.39f, 0.34f, 0.9f);
        glm::vec4 warn(0.95f, 0.34f, 0.28f, 1.0f);
        glm::vec4 good(0.55f, 0.92f, 0.62f, 1.0f);

        if (screen != SCR_PLAY) {
            backdrop(b, W, H, k, screen == SCR_MAIN);
            if (screen == SCR_MAIN) {
                frameBars(b, W, H, k, "LIVE FEED / " + clockString(time));
            } else {
                frameBars(b, W, H, k, "RECORDED / " + clockString(time));
            }
        }

        if (screen == SCR_MAIN) {
            // ---- title block -------------------------------------------------
            tracked(b, W, H, 58.0f * k, 74.0f * k, 1.9f * k, "ECLIPSE ESCAPE",
                    amber, 2.2f * k);
            text(b, W, H, 61.0f * k, 100.0f * k, 9.4f * k, "MILXROOMS",
                 {0.0f, 0.0f, 0.0f, 0.42f});
            text(b, W, H, 56.0f * k, 96.0f * k, 9.4f * k, "MILXROOMS", cream);
            gfx::solidRect(b, 58.0f * k, 182.0f * k, 470.0f * k, 1.5f * k, W, H,
                           {0.86f, 0.69f, 0.38f, 0.7f});
            tracked(b, W, H, 58.0f * k, 194.0f * k, 1.9f * k, "BODYCAM HORROR / THREE SITES",
                    dim, 1.6f * k);

            // ---- operation list ---------------------------------------------
            float nx = 56.0f * k, ny = 286.0f * k, nw = 500.0f * k, nh = 46.0f * k;
            navItem(b, W, H, nx, ny, nw, nh, 1, "BEGIN DESCENT", "8 FUSE PARTS", ACT_PLAY, true);
            navItem(b, W, H, nx, ny + 54.0f * k, nw, nh, 2, "OPERATION", MAP_INFO[map].tag, ACT_NEXT_MAP);
            navItem(b, W, H, nx, ny + 108.0f * k, nw, nh, 3, "SETTINGS", "GRAPHICS / AUDIO", ACT_SETTINGS);
            navItem(b, W, H, nx, ny + 162.0f * k, nw, nh, 4, "CONTROLS", "KEYBOARD / MOUSE", ACT_CONTROLS);
            navItem(b, W, H, nx, ny + 216.0f * k, nw, nh, 5, "CREDITS", "BUILD INFO", ACT_CREDITS);
            navItem(b, W, H, nx, ny + 270.0f * k, nw, nh, 6, "EXIT", "QUIT TO DESKTOP", ACT_QUIT);

            // ---- field notes under the list ---------------------------------
            text(b, W, H, 58.0f * k, 660.0f * k, 1.7f * k, "FIELD NOTES", faint);
            gfx::solidRect(b, 58.0f * k, 676.0f * k, 430.0f * k, 1.0f * k, W, H,
                           {0.22f, 0.21f, 0.17f, 0.8f});
            wrap(b, W, H, 58.0f * k, 686.0f * k, 480.0f * k, 2.1f * k,
                 "THEY FREEZE IN YOUR GAZE. TURN AWAY AND THEY CLOSE IN. FIND 8 FUSE PARTS, THEN REACH THE DOOR.",
                 dim);
            tracked(b, W, H, 58.0f * k, 790.0f * k, 1.7f * k, "SIGNAL /",
                    faint, 1.0f * k);
            float pulse = 0.5f + 0.5f * std::sin(time * 2.1f);
            gfx::solidRect(b, 162.0f * k, 794.0f * k, 7.0f * k, 7.0f * k, W, H,
                           {0.42f, 0.95f, 0.55f, 0.35f + 0.65f * pulse});
            text(b, W, H, 176.0f * k, 790.0f * k, 1.7f * k, "LIVE", good);

            // ---- operation brief --------------------------------------------
            float bx = 690.0f * k, by = 132.0f * k, bw = 850.0f * k;
            gfx::solidRect(b, bx - 20.0f * k, by - 16.0f * k, bw + 10.0f * k, 224.0f * k, W, H,
                           {0.010f, 0.012f, 0.012f, 0.52f});
            gfx::solidRect(b, bx - 20.0f * k, by - 16.0f * k, 3.0f * k, 224.0f * k, W, H,
                           {0.86f, 0.69f, 0.38f, 0.75f});
            gfx::solidRect(b, bx - 20.0f * k, by + 208.0f * k, bw + 10.0f * k, 1.0f * k, W, H,
                           {0.36f, 0.32f, 0.22f, 0.65f});
            tracked(b, W, H, bx, by, 1.9f * k, "SELECTED OPERATION", amber, 2.0f * k);
            text(b, W, H, bx, by + 22.0f * k, 4.7f * k, MAP_INFO[map].name, cream);
            wrap(b, W, H, bx, by + 80.0f * k, bw - 20.0f * k, 2.2f * k, MAP_INFO[map].blurb, dim);
            gfx::solidRect(b, bx, by + 120.0f * k, bw - 20.0f * k, 1.0f * k, W, H,
                           {0.26f, 0.24f, 0.18f, 0.85f});
            const char* labels[3] = {"OBJECTIVE", "THREAT", "EXIT"};
            const char* values[3] = {"RECOVER 8 FUSE PARTS", "TWO ENTITIES", "SEALED UNTIL POWERED"};
            for (int i = 0; i < 3; ++i) {
                float sx = bx + i * 280.0f * k;
                text(b, W, H, sx, by + 134.0f * k, 1.7f * k, labels[i], faint);
                text(b, W, H, sx, by + 152.0f * k, 2.2f * k, values[i], cream);
            }

            // ---- map tabs ----------------------------------------------------
            float cy = H - 186.0f * k, cw = 264.0f * k, ch = 126.0f * k;
            for (int i = 0; i < MAP_COUNT; ++i) {
                float cx = bx + i * 276.0f * k;
                bool on = map == i;
                bool hot = hovered(cx, cy, cw, ch);
                gfx::solidRect(b, cx + 3.0f * k, cy + 4.0f * k, cw, ch, W, H, {0.0f, 0.0f, 0.0f, 0.35f});
                gfx::solidRect(b, cx, cy, cw, ch, W, H,
                               on ? glm::vec4(0.075f, 0.073f, 0.058f, 0.96f)
                                  : glm::vec4(0.030f, 0.033f, 0.033f, hot ? 0.88f : 0.76f));
                gfx::solidRect(b, cx, cy, cw, on ? 2.5f * k : 1.0f * k, W, H,
                               on ? amber : glm::vec4(0.24f, 0.22f, 0.17f, 0.9f));
                gfx::solidRect(b, cx, cy, on ? 2.5f * k : 1.0f * k, ch, W, H,
                               on ? amber : glm::vec4(0.20f, 0.19f, 0.15f, 0.8f));
                float ax = cx + 12.0f * k, ay = cy + 10.0f * k;
                float aw = cw - 24.0f * k, ah = 48.0f * k;
                glm::vec4 shot = i == 1 ? glm::vec4(0.30f, 0.48f, 0.51f, 0.95f)
                                        : (i == 2 ? glm::vec4(0.05f, 0.08f, 0.14f, 0.97f)
                                                  : glm::vec4(0.36f, 0.31f, 0.16f, 0.96f));
                gfx::solidRect(b, ax, ay, aw, ah, W, H, shot);
                if (i == 0) {
                    // A corridor: dark doorway, ceiling panels and a carpet band.
                    gfx::solidRect(b, ax, ay, aw, 12.0f * k, W, H, {0.30f, 0.26f, 0.14f, 0.9f});
                    gfx::solidRect(b, ax, ay + ah - 10.0f * k, aw, 10.0f * k, W, H,
                                   {0.18f, 0.15f, 0.08f, 0.9f});
                    gfx::solidRect(b, ax + aw * 0.5f - 14.0f * k, ay + 12.0f * k, 28.0f * k,
                                   ah - 22.0f * k, W, H, {0.09f, 0.08f, 0.045f, 0.98f});
                    gfx::solidRect(b, ax + 10.0f * k, ay + 4.0f * k, 46.0f * k, 4.0f * k, W, H,
                                   {1.0f, 0.94f, 0.72f, 0.85f});
                    gfx::solidRect(b, ax + aw - 56.0f * k, ay + 4.0f * k, 46.0f * k, 4.0f * k, W, H,
                                   {1.0f, 0.94f, 0.72f, 0.85f});
                    gfx::solidRect(b, ax + aw * 0.5f - 2.0f * k, ay + 16.0f * k, 4.0f * k,
                                   4.0f * k, W, H, {0.20f, 0.85f, 0.36f, 0.9f});
                } else if (i == 1) {
                    gfx::solidRect(b, ax, ay + ah * 0.58f, aw, ah * 0.42f, W, H,
                                   {0.50f, 0.76f, 0.81f, 0.85f});
                    gfx::solidRect(b, ax + 16.0f * k, ay + 6.0f * k, 6.0f * k, ah - 10.0f * k, W, H,
                                   {0.90f, 0.95f, 0.94f, 0.65f});
                } else {
                    gfx::solidRect(b, ax, ay + ah * 0.62f, aw, 16.0f * k, W, H,
                                   {0.08f, 0.09f, 0.10f, 0.95f});
                    for (int p = 0; p < 3; ++p) {
                        gfx::solidRect(b, ax + (16.0f + p * 74.0f) * k, ay + 16.0f * k,
                                       42.0f * k, 16.0f * k, W, H,
                                       {0.10f, 0.12f, 0.15f, 0.95f});
                    }
                    gfx::solidRect(b, ax + 120.0f * k, ay + 8.0f * k, 4.0f * k, 22.0f * k, W, H,
                                   {0.95f, 0.75f, 0.40f, 0.95f});
                }
                char idx[4];
                std::snprintf(idx, sizeof(idx), "%02d", i + 1);
                text(b, W, H, cx + 14.0f * k, cy + 66.0f * k, 1.8f * k, idx,
                     on ? amber : faint);
                if (on) text(b, W, H, cx + cw - 60.0f * k, cy + 66.0f * k, 1.6f * k, "ACTIVE", good);
                text(b, W, H, cx + 14.0f * k, cy + 86.0f * k, 2.1f * k, MAP_INFO[i].name,
                     on ? cream : glm::vec4(0.66f, 0.64f, 0.55f, 1.0f));
                text(b, W, H, cx + 14.0f * k, cy + 108.0f * k, 1.6f * k, MAP_INFO[i].tag, faint);
                if (hot && clicked) {
                    map = i;
                    action = ACT_MAP;
                }
            }

            // keys in the lower frame bar
            keyBadge(b, W, H, 46.0f * k, H - 38.0f * k, "ARROWS", k);
            text(b, W, H, 140.0f * k, H - 32.0f * k, 1.8f * k, "NAVIGATE", dim);
            keyBadge(b, W, H, 258.0f * k, H - 38.0f * k, "ENTER", k);
            text(b, W, H, 352.0f * k, H - 32.0f * k, 1.8f * k, "SELECT", dim);
            keyBadge(b, W, H, 464.0f * k, H - 38.0f * k, "MOUSE", k);
            text(b, W, H, 558.0f * k, H - 32.0f * k, 1.8f * k, "CLICK", dim);
            right(b, W, H, W - 46.0f * k, H - 32.0f * k, 1.8f * k,
                  "(C) 2026 MILXSTKA / ALL PROCEDURAL", {0.52f, 0.50f, 0.42f, 0.9f});
        } else if (screen == SCR_SETTINGS) {
            float px = 220.0f * k, py = 64.0f * k, pw = 1160.0f * k, ph = 780.0f * k;
            panel(b, W, H, px, py, pw, ph, k, true);
            tracked(b, W, H, px + 30.0f * k, py + 22.0f * k, 1.8f * k, "SYSTEM / 02", dim, 1.8f * k);
            text(b, W, H, px + 30.0f * k, py + 42.0f * k, 4.8f * k, "SETTINGS", cream);
            text(b, W, H, px + pw - 330.0f * k, py + 34.0f * k, 1.8f * k,
                 "CHANGES SAVE AUTOMATICALLY", faint);
            gfx::solidRect(b, px + 30.0f * k, py + 92.0f * k, pw - 60.0f * k, 1.0f * k, W, H,
                           {0.28f, 0.26f, 0.20f, 0.8f});

            static const char* qnames[3] = {"LOW", "MEDIUM", "HIGH"};
            static const char* pnames[4] = {"BODYCAM", "HANDHELD", "CLEAN", "CUSTOM"};
            static const char* dnames[3] = {"CALM", "STANDARD", "HARD"};

            float lx = px + 30.0f * k, ly = py + 128.0f * k, lw = 520.0f * k;
            panel(b, W, H, lx - 16.0f * k, ly - 24.0f * k, lw + 32.0f * k, 438.0f * k, k, false);
            section(b, W, H, lx, ly, lw, "VISUAL", k);
            cycle(b, W, H, lx, ly + 34.0f * k, lw, "GRAPHICS PRESET", s.quality, qnames, 3);
            cycle(b, W, H, lx, ly + 74.0f * k, lw, "CAMERA PROFILE", s.profile, pnames, 4);
            bool fxChanged = false;
            fxChanged |= slider(b, W, H, lx, ly + 118.0f * k, lw, "HEAD SWAY", s.sway, 0, 100, 5);
            fxChanged |= slider(b, W, H, lx, ly + 156.0f * k, lw, "HEAD BOB", s.bob, 0, 100, 5);
            fxChanged |= slider(b, W, H, lx, ly + 194.0f * k, lw, "BREATHING", s.breath, 0, 100, 5);
            fxChanged |= slider(b, W, H, lx, ly + 232.0f * k, lw, "CAMERA SHAKE", s.shake, 0, 100, 5);
            fxChanged |= slider(b, W, H, lx, ly + 270.0f * k, lw, "LENS DISTORTION", s.distort, 0, 100, 5);
            fxChanged |= slider(b, W, H, lx, ly + 308.0f * k, lw, "CHROMATIC ABERRATION", s.aberr, 0, 100, 5);
            fxChanged |= slider(b, W, H, lx, ly + 346.0f * k, lw, "FILM GRAIN", s.grain, 0, 100, 5);
            fxChanged |= slider(b, W, H, lx, ly + 384.0f * k, lw, "VIGNETTE", s.vignette, 0, 100, 5);
            if (fxChanged) s.profile = 3;

            float rx = px + 590.0f * k, ry = py + 128.0f * k, rw = 520.0f * k;
            panel(b, W, H, rx - 16.0f * k, ry - 24.0f * k, rw + 32.0f * k, 438.0f * k, k, false);
            section(b, W, H, rx, ry, rw, "AUDIO", k);
            slider(b, W, H, rx, ry + 34.0f * k, rw, "VOLUME", s.vol, 0, 100, 1);
            section(b, W, H, rx, ry + 86.0f * k, rw, "GAME", k);
            slider(b, W, H, rx, ry + 120.0f * k, rw, "LOOK SENSITIVITY", s.sens, 6, 45, 1);
            slider(b, W, H, rx, ry + 158.0f * k, rw, "FIELD OF VIEW", s.fov, 55, 95, 1);
            cycle(b, W, H, rx, ry + 198.0f * k, rw, "DIFFICULTY", s.difficulty, dnames, 3);
            toggle(b, W, H, rx, ry + 242.0f * k, rw, "AUTO RESOLUTION", s.autoRes);
            toggle(b, W, H, rx, ry + 278.0f * k, rw, "REDUCE FLICKER", s.reduceFlicker);
            text(b, W, H, rx, ry + 320.0f * k, 1.9f * k, "AUTO RESOLUTION LOWERS THE", dim);
            text(b, W, H, rx, ry + 340.0f * k, 1.9f * k, "RENDER SCALE WHEN FPS DROPS.", dim);
            text(b, W, H, rx, ry + 360.0f * k, 1.9f * k, "LENS FX NEED MEDIUM OR HIGH.", dim);
            wrap(b, W, H, rx, ry + 386.0f * k, rw, 1.8f * k, renderer, faint);

            button(b, W, H, px + 30.0f * k, py + ph - 66.0f * k, 260.0f * k, 44.0f * k, "BACK", ACT_BACK, true);
            button(b, W, H, px + pw - 330.0f * k, py + ph - 66.0f * k, 300.0f * k, 44.0f * k,
                   "RESET TO DEFAULTS", ACT_RESET_SETTINGS);
            footer(b, W, H, k, "ARROWS ADJUST / ENTER TOGGLE / ESC BACK");
        } else if (screen == SCR_CONTROLS) {
            float px = 300.0f * k, py = 96.0f * k, pw = 1000.0f * k, ph = 708.0f * k;
            panel(b, W, H, px, py, pw, ph, k, true);
            tracked(b, W, H, px + 30.0f * k, py + 22.0f * k, 1.8f * k, "FIELD MANUAL / 03", dim, 1.8f * k);
            text(b, W, H, px + 30.0f * k, py + 42.0f * k, 4.8f * k, "CONTROLS", cream);
            gfx::solidRect(b, px + 30.0f * k, py + 92.0f * k, pw - 60.0f * k, 1.0f * k, W, H,
                           {0.28f, 0.26f, 0.20f, 0.8f});
            const char* rows[][2] = {
                {"MOVE", "W A S D"},
                {"LOOK", "MOUSE"},
                {"SPRINT", "HOLD LEFT SHIFT"},
                {"CROUCH", "HOLD LEFT CTRL OR C"},
                {"USE / OPEN", "E"},
                {"FLASHLIGHT", "F"},
                {"MUTE", "M"},
                {"PAUSE", "ESC"},
                {"RENDER SCALE", "- AND ="},
                {"RESTART", "R"},
            };
            for (int i = 0; i < 10; ++i) {
                float y = py + 126.0f * k + i * 40.0f * k;
                keyBadge(b, W, H, px + 30.0f * k, y - 4.0f * k, rows[i][1], k);
                text(b, W, H, px + 330.0f * k, y, 2.3f * k, rows[i][0], amber);
                gfx::solidRect(b, px + 30.0f * k, y + 28.0f * k, pw - 60.0f * k, 1.0f * k, W, H,
                               {0.13f, 0.13f, 0.11f, 0.5f});
            }
            float tx = px + 660.0f * k;
            text(b, W, H, tx, py + 130.0f * k, 1.8f * k, "SURVIVAL NOTES", faint);
            gfx::solidRect(b, tx, py + 148.0f * k, 290.0f * k, 1.0f * k, W, H,
                           {0.26f, 0.24f, 0.18f, 0.7f});
            wrap(b, W, H, tx, py + 168.0f * k, 290.0f * k, 2.1f * k,
                 "ENTITIES STOP WHILE YOU LOOK AT THEM.", dim);
            wrap(b, W, H, tx, py + 244.0f * k, 290.0f * k, 2.1f * k,
                 "THE FLASHLIGHT DRAINS ITS BATTERY. MUTE IS M.", dim);
            wrap(b, W, H, tx, py + 320.0f * k, 290.0f * k, 2.1f * k,
                 "THE EXIT OPENS WHEN ALL 8 FUSES ARE IN.", dim);
            wrap(b, W, H, px + 30.0f * k, py + 570.0f * k, pw - 60.0f * k, 2.0f * k,
                 "ARROW KEYS AND ENTER WORK ON EVERY MENU. THE MOUSE WORKS TOO.", faint);
            button(b, W, H, px + 30.0f * k, py + ph - 66.0f * k, 260.0f * k, 44.0f * k, "BACK", ACT_BACK, true);
            footer(b, W, H, k, "ESC TO RETURN / R RESTARTS A RUN");
        } else if (screen == SCR_CREDITS) {
            float px = 380.0f * k, py = 130.0f * k, pw = 840.0f * k, ph = 600.0f * k;
            panel(b, W, H, px, py, pw, ph, k, true);
            tracked(b, W, H, px + 30.0f * k, py + 24.0f * k, 1.8f * k, "CREDITS / 05", dim, 1.8f * k);
            text(b, W, H, px + 30.0f * k, py + 44.0f * k, 4.8f * k, "BUILT FROM NOTHING", cream);
            wrap(b, W, H, px + 30.0f * k, py + 130.0f * k, pw - 60.0f * k, 2.4f * k,
                 "DESIGN AND CODE: PICKLE. C++20 AND OPENGL 3.3. NO ENGINE, NO IMPORTED MODELS, NO IMAGE OR AUDIO FILES. EVERY TEXTURE, MESH AND SOUND IS GENERATED AT START-UP.",
                 cream);
            gfx::solidRect(b, px + 30.0f * k, py + 280.0f * k, pw - 60.0f * k, 1.0f * k, W, H,
                           {0.28f, 0.26f, 0.20f, 0.8f});
            text(b, W, H, px + 30.0f * k, py + 304.0f * k, 2.0f * k, "RENDERER", faint);
            text(b, W, H, px + 30.0f * k, py + 326.0f * k, 2.2f * k, "OPENGL 3.3 / FXAA / SSAO / BLOOM", dim);
            text(b, W, H, px + 30.0f * k, py + 362.0f * k, 2.0f * k, "AUDIO", faint);
            text(b, W, H, px + 30.0f * k, py + 384.0f * k, 2.2f * k, "PROCEDURAL SOFTWARE MIXER", dim);
            text(b, W, H, px + 30.0f * k, py + 420.0f * k, 2.0f * k, "BUILD", faint);
            text(b, W, H, px + 30.0f * k, py + 442.0f * k, 2.2f * k,
                 std::string("VERSION ") + MILX_VERSION + " / THREE LOCATIONS / TWO ENTITIES", dim);
            button(b, W, H, px + 30.0f * k, py + ph - 66.0f * k, 260.0f * k, 44.0f * k, "BACK", ACT_BACK, true);
            footer(b, W, H, k, "THANK YOU FOR PLAYING");
        } else if (screen == SCR_PAUSE) {
            gfx::solidRect(b, 0.0f, 0.0f, W, H, W, H, {0.008f, 0.010f, 0.011f, 0.40f});
            float lx = 90.0f * k;
            tracked(b, W, H, lx, 108.0f * k, 1.9f * k, "SIGNAL PAUSED", amber, 2.2f * k);
            text(b, W, H, lx, 132.0f * k, 8.4f * k, "PAUSED", cream);
            gfx::solidRect(b, lx, 218.0f * k, 520.0f * k, 1.5f * k, W, H,
                           {0.86f, 0.69f, 0.38f, 0.6f});
            text(b, W, H, lx, 232.0f * k, 2.0f * k, MAP_INFO[map].name, dim);
            text(b, W, H, lx, 258.0f * k, 2.0f * k, MAP_INFO[map].tag, faint);

            float bx = lx, by = 330.0f * k, bw = 470.0f * k, bh = 46.0f * k;
            button(b, W, H, bx, by, bw, bh, "RESUME", ACT_RESUME, true);
            button(b, W, H, bx, by + 56.0f * k, bw, bh, "RESTART RUN", ACT_RESTART);
            button(b, W, H, bx, by + 112.0f * k, bw, bh, "SETTINGS", ACT_SETTINGS);
            button(b, W, H, bx, by + 168.0f * k, bw, bh, "MAIN MENU", ACT_MENU);
            text(b, W, H, bx, by + 246.0f * k, 1.8f * k, "ESC OR ENTER TO RESUME / R TO RESTART", faint);

            float px = 980.0f * k, py = 108.0f * k, pw = 520.0f * k, ph = 640.0f * k;
            panel(b, W, H, px, py, pw, ph, k, true);
            bracket(b, W, H, px + 12.0f * k, py + 12.0f * k, pw - 24.0f * k, ph - 24.0f * k, k);
            tracked(b, W, H, px + 30.0f * k, py + 30.0f * k, 1.8f * k, "RUN STATUS", dim, 1.8f * k);
            gfx::solidRect(b, px + 30.0f * k, py + 54.0f * k, pw - 60.0f * k, 1.0f * k, W, H,
                           {0.26f, 0.24f, 0.18f, 0.8f});
            wrap(b, W, H, px + 30.0f * k, py + 84.0f * k, pw - 60.0f * k, 2.8f * k, pauseStats, cream);
            gfx::solidRect(b, px + 30.0f * k, py + 260.0f * k, pw - 60.0f * k, 1.0f * k, W, H,
                           {0.15f, 0.15f, 0.13f, 0.8f});
            text(b, W, H, px + 30.0f * k, py + 286.0f * k, 1.8f * k, "OBJECTIVE", faint);
            wrap(b, W, H, px + 30.0f * k, py + 308.0f * k, pw - 60.0f * k, 2.2f * k,
                 "RECOVER 8 FUSE PARTS. THEN REACH THE OPEN DOOR.", dim);
            text(b, W, H, px + 30.0f * k, py + 392.0f * k, 1.8f * k, "THREAT", faint);
            wrap(b, W, H, px + 30.0f * k, py + 414.0f * k, pw - 60.0f * k, 2.2f * k,
                 "DO NOT TURN YOUR BACK ON THEM.", dim);
            text(b, W, H, px + 30.0f * k, py + ph - 48.0f * k, 1.8f * k,
                 "THE RUN IS FROZEN WHILE THIS MENU IS OPEN.", faint);
            footer(b, W, H, k, "ESC RESUME / R RESTART / F FLASHLIGHT");
        } else if (screen == SCR_DEAD) {
            for (int i = 0; i < 8; ++i) {
                float a = 0.16f * (1.0f - (float)i / 8.0f);
                gfx::solidRect(b, 0.0f, i * H * 0.03f, W, H * 0.03f + 1.0f, W, H, {0.28f, 0.02f, 0.02f, a});
                gfx::solidRect(b, 0.0f, H - (i + 1) * H * 0.03f, W, H * 0.03f + 1.0f, W, H,
                               {0.28f, 0.02f, 0.02f, a});
            }
            float lx = 90.0f * k;
            tracked(b, W, H, lx, 150.0f * k, 1.9f * k, "SIGNAL LOST / RECORDING ENDS", warn, 2.0f * k);
            text(b, W, H, lx, 176.0f * k, 6.8f * k, "YOU WERE CAUGHT", warn);
            gfx::solidRect(b, lx, 262.0f * k, 760.0f * k, 2.0f * k, W, H, {0.78f, 0.16f, 0.12f, 0.9f});
            wrap(b, W, H, lx, 288.0f * k, 780.0f * k, 2.8f * k, cause, cream);
            wrap(b, W, H, lx, 396.0f * k, 780.0f * k, 2.1f * k, stats, dim);
            button(b, W, H, lx, 560.0f * k, 300.0f * k, 46.0f * k, "TRY AGAIN", ACT_RESTART, true);
            button(b, W, H, lx + 320.0f * k, 560.0f * k, 300.0f * k, 46.0f * k, "MAIN MENU", ACT_MENU);
            text(b, W, H, lx, 630.0f * k, 1.8f * k, "PRESS R OR ENTER TO RETRY", faint);

            float px = 1000.0f * k, py = 180.0f * k, pw = 500.0f * k, ph = 420.0f * k;
            panel(b, W, H, px, py, pw, ph, k, true);
            bracket(b, W, H, px + 12.0f * k, py + 12.0f * k, pw - 24.0f * k, ph - 24.0f * k, k);
            text(b, W, H, px + 30.0f * k, py + 30.0f * k, 2.2f * k, "RUN REPORT", cream);
            gfx::solidRect(b, px + 30.0f * k, py + 58.0f * k, pw - 60.0f * k, 1.0f * k, W, H,
                           {0.26f, 0.24f, 0.18f, 0.8f});
            text(b, W, H, px + 30.0f * k, py + 86.0f * k, 1.8f * k, "LOCATION", faint);
            text(b, W, H, px + 30.0f * k, py + 106.0f * k, 2.4f * k, MAP_INFO[map].name, cream);
            text(b, W, H, px + 30.0f * k, py + 152.0f * k, 1.8f * k, "DIFFICULTY", faint);
            text(b, W, H, px + 30.0f * k, py + 172.0f * k, 2.4f * k,
                 s.difficulty == 0 ? "CALM" : (s.difficulty == 2 ? "HARD" : "STANDARD"), cream);
            text(b, W, H, px + 30.0f * k, py + 218.0f * k, 1.8f * k, "RECORDED STATS", faint);
            wrap(b, W, H, px + 30.0f * k, py + 240.0f * k, pw - 60.0f * k, 2.0f * k, stats, dim);
            text(b, W, H, px + 30.0f * k, py + ph - 44.0f * k, 1.8f * k, "THE TAPE KEEPS RUNNING.", faint);
            footer(b, W, H, k, "R RETRY / ESC MAIN MENU");
        } else if (screen == SCR_WON) {
            for (int i = 0; i < 8; ++i) {
                float a = 0.13f * (1.0f - (float)i / 8.0f);
                gfx::solidRect(b, 0.0f, i * H * 0.03f, W, H * 0.03f + 1.0f, W, H, {0.02f, 0.26f, 0.12f, a});
                gfx::solidRect(b, 0.0f, H - (i + 1) * H * 0.03f, W, H * 0.03f + 1.0f, W, H,
                               {0.02f, 0.26f, 0.12f, a});
            }
            float lx = 90.0f * k;
            tracked(b, W, H, lx, 150.0f * k, 1.9f * k, "SIGNAL RECOVERED / TAPE ENDS", good, 2.0f * k);
            text(b, W, H, lx, 176.0f * k, 6.8f * k, "YOU GOT OUT", good);
            gfx::solidRect(b, lx, 262.0f * k, 760.0f * k, 2.0f * k, W, H, {0.24f, 0.74f, 0.38f, 0.9f});
            text(b, W, H, lx, 288.0f * k, 2.8f * k, "THE DOOR CLOSED BEHIND YOU.", cream);
            wrap(b, W, H, lx, 340.0f * k, 780.0f * k, 2.1f * k, stats, dim);
            button(b, W, H, lx, 500.0f * k, 300.0f * k, 46.0f * k, "PLAY AGAIN", ACT_RESTART, true);
            button(b, W, H, lx + 320.0f * k, 500.0f * k, 300.0f * k, 46.0f * k, "MAIN MENU", ACT_MENU);
            text(b, W, H, lx, 570.0f * k, 1.8f * k, "PRESS R OR ENTER TO PLAY AGAIN", faint);

            float px = 1000.0f * k, py = 180.0f * k, pw = 500.0f * k, ph = 420.0f * k;
            panel(b, W, H, px, py, pw, ph, k, true);
            bracket(b, W, H, px + 12.0f * k, py + 12.0f * k, pw - 24.0f * k, ph - 24.0f * k, k);
            text(b, W, H, px + 30.0f * k, py + 30.0f * k, 2.2f * k, "RUN REPORT", cream);
            gfx::solidRect(b, px + 30.0f * k, py + 58.0f * k, pw - 60.0f * k, 1.0f * k, W, H,
                           {0.26f, 0.24f, 0.18f, 0.8f});
            text(b, W, H, px + 30.0f * k, py + 86.0f * k, 1.8f * k, "LOCATION", faint);
            text(b, W, H, px + 30.0f * k, py + 106.0f * k, 2.4f * k, MAP_INFO[map].name, cream);
            text(b, W, H, px + 30.0f * k, py + 152.0f * k, 1.8f * k, "DIFFICULTY", faint);
            text(b, W, H, px + 30.0f * k, py + 172.0f * k, 2.4f * k,
                 s.difficulty == 0 ? "CALM" : (s.difficulty == 2 ? "HARD" : "STANDARD"), cream);
            text(b, W, H, px + 30.0f * k, py + 218.0f * k, 1.8f * k, "RECORDED STATS", faint);
            wrap(b, W, H, px + 30.0f * k, py + 240.0f * k, pw - 60.0f * k, 2.0f * k, stats, dim);
            text(b, W, H, px + 30.0f * k, py + ph - 44.0f * k, 1.8f * k, "NO ONE WILL BELIEVE THE TAPE.", faint);
            footer(b, W, H, k, "R PLAY AGAIN / ESC MAIN MENU");
        }

        if (toastTimer > 0.0f && !toast.empty()) {
            float a = std::min(1.0f, toastTimer * 1.6f);
            float tw = font::textWidth(toast, 2.6f * k) + 48.0f * k;
            gfx::solidRect(b, W * 0.5f - tw * 0.5f, H * 0.72f - 8.0f * k, tw, 34.0f * k, W, H,
                           {0.03f, 0.03f, 0.025f, 0.85f * a});
            gfx::textCentered(b, W * 0.5f, H * 0.72f, 2.6f * k, toast, {0.95f, 0.82f, 0.42f, a}, W, H);
        }
        if (fade > 0.001f) {
            gfx::solidRect(b, 0, 0, W, H, W, H, {0.0f, 0.0f, 0.0f, fade});
        }
        clicked = false;
    }
};
