#pragma once
#include <windows.h>
#include <mmsystem.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <mutex>
#include <string_view>
#include <thread>
#include <vector>

// Procedural audio with a real software mixer. Beds, one-shots, footsteps and
// the danger heartbeat are summed into one waveOut stream, so a pickup no
// longer cuts the room tone. Nothing is loaded from disk.
namespace aud {

constexpr int RATE = 22050;
constexpr int CHANNELS = 2;
constexpr int BLOCK = 1024;    // frames per device buffer (~46 ms)
constexpr int BUFFERS = 4;

inline float noiseSeed(uint32_t& s) {
    s = s * 1664525u + 1013904223u;
    return (float)((s >> 8) & 0xFFFFFFu) / 16777215.0f * 2.0f - 1.0f;
}

// type: 0 sine, 1 triangle, 2 saw, 3 square. slide scales the end frequency.
inline void addTone(std::vector<float>& out, float at, float freq, float dur,
                    int type, float vol, float slide) {
    if (dur <= 0.0f || out.empty()) return;
    size_t start = (size_t)(at * RATE);
    if (start >= out.size()) return;
    size_t n = std::min((size_t)(dur * RATE), out.size() - start);
    double phase = 0.0;
    for (size_t i = 0; i < n; ++i) {
        float t = (float)i / RATE;
        float f = slide > 0.0f ? freq * std::pow(slide, t / dur) : freq;
        phase += 6.283185307179586 * (double)f / RATE;
        float s = 0.0f;
        switch (type) {
        case 1: s = (float)(2.0 / 3.14159265358979 * std::asin(std::sin(phase))); break;
        case 2: s = (float)(2.0 * (phase / 6.283185307179586 -
                                   std::floor(phase / 6.283185307179586 + 0.5))); break;
        case 3: s = std::sin(phase) >= 0.0 ? 1.0f : -1.0f; break;
        default: s = (float)std::sin(phase); break;
        }
        float env = std::min(1.0f, t / 0.008f) * std::exp(-t * (3.0f / dur));
        out[start + i] += s * vol * env;
    }
}

// Filtered noise burst. sweep is the end frequency (0 keeps it constant).
inline void addNoise(std::vector<float>& out, float at, float dur, float freq,
                     float vol, float sweep) {
    if (dur <= 0.0f || out.empty()) return;
    size_t start = (size_t)(at * RATE);
    if (start >= out.size()) return;
    size_t n = std::min((size_t)(dur * RATE), out.size() - start);
    uint32_t s = 0x9E3779B9u ^ (uint32_t)(at * 1000.0f);
    float lp = 0.0f;
    for (size_t i = 0; i < n; ++i) {
        float t = (float)i / RATE;
        float f = sweep > 0.0f ? freq * std::pow(sweep / freq, t / dur) : freq;
        float a = std::min(0.95f, 6.2831853f * f / RATE);
        lp += a * (noiseSeed(s) - lp);
        float env = std::min(1.0f, t / 0.004f) * std::exp(-t * (3.0f / dur));
        out[start + i] += lp * vol * env;
    }
}

// Fluorescent hum: mains harmonics, faint ballast buzz, and a low air rumble.
inline std::vector<float> humBuffer() {
    const float dur = 6.0f;
    size_t n = (size_t)(RATE * dur);
    std::vector<float> buf(n, 0.0f);
    uint32_t s = 12345u;
    float lp = 0.0f;
    for (size_t i = 0; i < n; ++i) {
        float t = (float)i / RATE;
        float hum = 0.115f * std::sin(6.2831853f * 49.0f * t)
                  + 0.075f * std::sin(6.2831853f * 98.0f * t + 0.4f)
                  + 0.045f * std::sin(6.2831853f * 147.0f * t + 1.1f)
                  + 0.020f * std::sin(6.2831853f * 245.0f * t + 2.0f);
        float buzz = 0.012f * std::sin(6.2831853f * 392.0f * t) *
                     (0.5f + 0.5f * std::sin(6.2831853f * (1.0f / 3.0f) * t));
        lp += 0.006f * (noiseSeed(s) - lp);
        float air = lp * 1.2f;
        float swell = 0.90f + 0.10f * std::sin(6.2831853f * (1.0f / 6.0f) * t);
        buf[i] = (hum * swell + buzz + air * 0.5f);
    }
    return buf;
}

// Pool hall: broad filtered noise, slow swell, drips.
inline std::vector<float> poolBuffer() {
    const float dur = 8.0f;
    size_t n = (size_t)(RATE * dur);
    std::vector<float> buf(n, 0.0f);
    uint32_t s = 987654u;
    float lp = 0.0f, lp2 = 0.0f;
    for (size_t i = 0; i < n; ++i) {
        float t = (float)i / RATE;
        lp += 0.035f * (noiseSeed(s) - lp);
        lp2 += 0.004f * (noiseSeed(s) - lp2);
        float swell = 0.55f + 0.45f * std::sin(6.2831853f * (1.0f / 8.0f) * t);
        buf[i] = lp2 * 0.55f + lp * 0.16f * swell;
        for (int k = 0; k < 5; ++k) {
            float start = 0.7f + k * 1.55f;
            if (t >= start && t < start + 0.45f) {
                float u = t - start;
                buf[i] += 0.10f * std::sin(6.2831853f * (900.0f - u * 900.0f) * u) *
                          std::exp(-u * 18.0f);
            }
        }
        buf[i] += 0.010f * std::sin(6.2831853f * 49.0f * t);
    }
    return buf;
}

// Night street: low wind, a 41 Hz drone and steady cricket chirps.
inline std::vector<float> nightBuffer() {
    const float dur = 8.0f;
    size_t n = (size_t)(RATE * dur);
    std::vector<float> buf(n, 0.0f);
    uint32_t s = 5150u;
    float lp = 0.0f;
    for (size_t i = 0; i < n; ++i) {
        float t = (float)i / RATE;
        lp += 0.02f * (noiseSeed(s) - lp);
        float wind = lp * 0.9f;
        float drone = 0.10f * std::sin(6.2831853f * 41.0f * t)
                    + 0.03f * std::sin(6.2831853f * 82.0f * t + 0.7f);
        buf[i] = wind * 0.35f + drone;
    }
    for (int k = 0; k < 8; ++k) {
        float at = 0.35f + k * 0.95f;
        float f = 3200.0f + (float)(k % 3) * 380.0f;
        for (int p = 0; p < 3; ++p) {
            addTone(buf, at + p * 0.045f, f, 0.028f, 3, 0.006f, 0.0f);
        }
    }
    return buf;
}

inline std::vector<float> thumpBuffer() {
    std::vector<float> buf((size_t)(0.26f * RATE), 0.0f);
    addTone(buf, 0.0f, 62.0f, 0.24f, 0, 1.0f, 0.55f);
    return buf;
}

inline std::vector<float> pickupShot() {
    std::vector<float> b((size_t)(0.45f * RATE), 0.0f);
    addTone(b, 0.0f, 880.0f, 0.16f, 1, 0.13f, 1.5f);
    addTone(b, 0.07f, 1320.0f, 0.22f, 0, 0.10f, 0.0f);
    return b;
}

inline std::vector<float> batteryShot() {
    std::vector<float> b((size_t)(0.40f * RATE), 0.0f);
    addTone(b, 0.0f, 620.0f, 0.14f, 3, 0.07f, 1.6f);
    addTone(b, 0.08f, 990.0f, 0.18f, 1, 0.08f, 0.0f);
    return b;
}

inline std::vector<float> doorShot() {
    std::vector<float> b((size_t)(1.60f * RATE), 0.0f);
    addNoise(b, 0.0f, 1.4f, 380.0f, 0.24f, 90.0f);
    addTone(b, 0.0f, 70.0f, 1.2f, 0, 0.14f, 0.6f);
    return b;
}

inline std::vector<float> lockedShot() {
    std::vector<float> b((size_t)(0.20f * RATE), 0.0f);
    addTone(b, 0.0f, 120.0f, 0.12f, 3, 0.08f, 0.8f);
    return b;
}

inline std::vector<float> hurtShot() {
    std::vector<float> b((size_t)(0.40f * RATE), 0.0f);
    addNoise(b, 0.0f, 0.3f, 900.0f, 0.30f, 120.0f);
    addTone(b, 0.0f, 90.0f, 0.25f, 2, 0.12f, 0.7f);
    return b;
}

inline std::vector<float> screamShot() {
    std::vector<float> b((size_t)(1.10f * RATE), 0.0f);
    addTone(b, 0.0f, 700.0f, 0.9f, 2, 0.16f, 0.23f);
    addNoise(b, 0.0f, 1.0f, 2200.0f, 0.10f, 300.0f);
    return b;
}

inline std::vector<float> deathShot() {
    std::vector<float> b((size_t)(2.30f * RATE), 0.0f);
    addTone(b, 0.0f, 180.0f, 2.2f, 2, 0.16f, 0.22f);
    addNoise(b, 0.0f, 2.0f, 1400.0f, 0.25f, 80.0f);
    return b;
}

inline std::vector<float> winShot() {
    std::vector<float> b((size_t)(1.40f * RATE), 0.0f);
    const float notes[4] = {523.0f, 659.0f, 784.0f, 1046.0f};
    for (int i = 0; i < 4; ++i) addTone(b, (float)i * 0.15f, notes[i], 0.5f, 1, 0.10f, 0.0f);
    return b;
}

struct Voice {
    std::vector<float> pcm;
    size_t pos = 0;
    float gain = 1.0f;
};

struct Engine {
    std::atomic<bool> muted{false};
    std::atomic<int> volume{70};
    std::atomic<float> danger{0.0f};
    std::atomic<bool> running{false};

    std::vector<float> beds[3];
    std::vector<float> shots[8];
    std::vector<float> thump;

    HWAVEOUT dev = nullptr;
    WAVEHDR hdr[BUFFERS]{};
    std::vector<short> pcm[BUFFERS];
    std::thread thread;
    std::mutex mu;

    int bedIndex = 0;
    int prevBed = -1;
    size_t bedPos = 0;
    size_t prevPos = 0;
    float fade = 0.0f;
    std::vector<Voice> voices;
    std::vector<float> scratch;
    float heartTimer = 0.3f;
    float heartSecond = -1.0f;
    uint32_t rng = 0x51ED270Bu;
    bool assetsBuilt = false;

    ~Engine() { stop(); }

    void init() {
        if (running.load()) return;
        if (!assetsBuilt) buildAssets();
        if (dev) return;

        WAVEFORMATEX fmt{};
        fmt.wFormatTag = WAVE_FORMAT_PCM;
        fmt.nChannels = CHANNELS;
        fmt.nSamplesPerSec = RATE;
        fmt.wBitsPerSample = 16;
        fmt.nBlockAlign = (WORD)(CHANNELS * 2);
        fmt.nAvgBytesPerSec = RATE * CHANNELS * 2;
        fmt.cbSize = 0;
        if (waveOutOpen(&dev, WAVE_MAPPER, &fmt, 0, 0, CALLBACK_NULL) != MMSYSERR_NOERROR) {
            dev = nullptr;
            return;
        }

        scratch.assign((size_t)BLOCK * CHANNELS, 0.0f);
        for (int i = 0; i < BUFFERS; ++i) {
            pcm[i].assign((size_t)BLOCK * CHANNELS, 0);
            std::memset(&hdr[i], 0, sizeof(WAVEHDR));
            hdr[i].lpData = (LPSTR)pcm[i].data();
            hdr[i].dwBufferLength = (DWORD)(pcm[i].size() * sizeof(short));
            waveOutPrepareHeader(dev, &hdr[i], sizeof(WAVEHDR));
        }
        running.store(true);
        thread = std::thread([this] { run(); });
    }

    void setVolume(int percent) {
        volume.store(std::clamp(percent, 0, 100));
    }

    void toggleMute() {
        muted.store(!muted.load());
    }

    void setLevel(int map) {
        if (map < 0 || map > 2) map = 0;
        std::lock_guard<std::mutex> lock(mu);
        if (map == bedIndex) return;
        prevBed = bedIndex;
        prevPos = bedPos;
        fade = 1.0f;
        bedIndex = map;
        bedPos = 0;
    }

    void update(float d, bool inWater, bool moving, bool sprinting, bool stepped) {
        danger.store(std::clamp(d, 0.0f, 1.0f));
        if (!stepped || !moving) return;
        std::vector<float> step((size_t)(0.17f * RATE), 0.0f);
        float f = inWater ? 700.0f : 1100.0f + (noiseSeed(rng) * 0.5f + 0.5f) * 500.0f;
        float vol = (sprinting ? 0.16f : 0.10f) * (inWater ? 1.35f : 1.0f);
        addNoise(step, 0.0f, 0.15f, f, vol, 0.0f);
        std::lock_guard<std::mutex> lock(mu);
        addVoice(step, 1.0f);
    }

    void play(std::string_view name) {
        int idx = -1;
        if (name == "pickup") idx = 0;
        else if (name == "battery") idx = 1;
        else if (name == "door") idx = 2;
        else if (name == "locked") idx = 3;
        else if (name == "hurt") idx = 4;
        else if (name == "scream") idx = 5;
        else if (name == "death") idx = 6;
        else if (name == "win") idx = 7;
        if (idx < 0 || shots[idx].empty()) return;
        std::lock_guard<std::mutex> lock(mu);
        addVoice(shots[idx], 1.0f);
    }

    void stop() {
        if (running.exchange(false)) {
            if (thread.joinable()) thread.join();
        } else if (thread.joinable()) {
            thread.join();
        }
        if (dev) {
            waveOutReset(dev);
            for (int i = 0; i < BUFFERS; ++i) {
                waveOutUnprepareHeader(dev, &hdr[i], sizeof(WAVEHDR));
            }
            waveOutClose(dev);
            dev = nullptr;
        }
        std::lock_guard<std::mutex> lock(mu);
        voices.clear();
        prevBed = -1;
        fade = 0.0f;
    }

private:
    void buildAssets() {
        beds[0] = humBuffer();
        beds[1] = poolBuffer();
        beds[2] = nightBuffer();
        thump = thumpBuffer();
        shots[0] = pickupShot();
        shots[1] = batteryShot();
        shots[2] = doorShot();
        shots[3] = lockedShot();
        shots[4] = hurtShot();
        shots[5] = screamShot();
        shots[6] = deathShot();
        shots[7] = winShot();
        assetsBuilt = true;
    }

    // Caller must hold mu.
    void addVoice(const std::vector<float>& pcmIn, float gain) {
        if (pcmIn.empty()) return;
        Voice v;
        v.pcm = pcmIn;
        v.gain = gain;
        voices.push_back(std::move(v));
    }

    void run() {
        for (int i = 0; i < BUFFERS; ++i) {
            mixBlock(pcm[i].data(), BLOCK);
            waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR));
        }
        while (running.load()) {
            bool wrote = false;
            for (int i = 0; i < BUFFERS; ++i) {
                if (hdr[i].dwFlags & WHDR_DONE) {
                    mixBlock(pcm[i].data(), BLOCK);
                    waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR));
                    wrote = true;
                }
            }
            if (!wrote) Sleep(2);
        }
    }

    void mixBlock(short* out, int frames) {
        std::fill(scratch.begin(), scratch.end(), 0.0f);
        std::lock_guard<std::mutex> lock(mu);
        const float d = danger.load();

        if (bedIndex >= 0 && bedIndex < 3 && !beds[bedIndex].empty()) {
            const auto& b = beds[bedIndex];
            for (int i = 0; i < frames; ++i) {
                float s = b[bedPos];
                bedPos = (bedPos + 1) % b.size();
                scratch[(size_t)i * 2] += s;
                scratch[(size_t)i * 2 + 1] += s;
            }
        }
        if (prevBed >= 0 && prevBed < 3 && fade > 0.0f && !beds[prevBed].empty()) {
            const auto& b = beds[prevBed];
            for (int i = 0; i < frames; ++i) {
                float s = b[prevPos] * fade;
                prevPos = (prevPos + 1) % b.size();
                scratch[(size_t)i * 2] += s;
                scratch[(size_t)i * 2 + 1] += s;
            }
            fade = std::max(0.0f, fade - (float)frames / (RATE * 0.6f));
            if (fade <= 0.0f) prevBed = -1;
        }

        for (auto& v : voices) {
            for (int i = 0; i < frames && v.pos < v.pcm.size(); ++i, ++v.pos) {
                float s = v.pcm[v.pos] * v.gain;
                scratch[(size_t)i * 2] += s;
                scratch[(size_t)i * 2 + 1] += s;
            }
        }
        voices.erase(std::remove_if(voices.begin(), voices.end(),
            [](const Voice& v) { return v.pos >= v.pcm.size(); }), voices.end());

        if (d > 0.25f) {
            heartTimer -= (float)frames / RATE;
            if (heartTimer <= 0.0f) {
                heartTimer = 1.25f - d * 0.85f;
                addVoice(thump, 0.10f + d * 0.32f);
                heartSecond = 0.13f;
            }
            if (heartSecond > 0.0f) {
                heartSecond -= (float)frames / RATE;
                if (heartSecond <= 0.0f) addVoice(thump, 0.06f + d * 0.18f);
            }
        } else {
            heartTimer = 0.3f;
            heartSecond = -1.0f;
        }

        const float vol = muted.load() ? 0.0f : (float)volume.load() / 100.0f;
        for (int i = 0; i < frames * CHANNELS; ++i) {
            float s = std::clamp(scratch[(size_t)i] * vol, -1.0f, 1.0f);
            out[i] = (short)(s * 32767.0f);
        }
    }
};

} // namespace aud
