
#pragma once

#ifdef _WIN32
#include <windows.h>
#include <mmsystem.h>
#elif defined(__APPLE__)
#include <AudioToolbox/AudioToolbox.h>
#elif defined(__linux__)
// Linux builds can run without an audio device (e.g. headless CI capture).
#else
#error "Unsupported audio platform"
#endif

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <mutex>
#include <string_view>
#include <thread>
#include <vector>
#include <utility>

// Procedural audio with a real software mixer.
// Windows uses waveOut.
// macOS uses Apple's native AudioQueue API.
// Beds, one-shots, footsteps and the danger heartbeat are
// summed into one audio stream.

namespace aud {

constexpr int RATE = 22050;
constexpr int CHANNELS = 2;
constexpr int BLOCK = 1024;
constexpr int BUFFERS = 4;

inline float noiseSeed(uint32_t& s) {
    s = s * 1664525u + 1013904223u;
    return (float)((s >> 8) & 0xFFFFFFu) / 16777215.0f * 2.0f - 1.0f;
}

// type: 0 sine, 1 triangle, 2 saw, 3 square.
// slide scales the end frequency.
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
        case 1:
            s = (float)(2.0 / 3.14159265358979 * std::asin(std::sin(phase)));
            break;
        case 2:
            s = (float)(2.0 * (phase / 6.283185307179586 -
                               std::floor(phase / 6.283185307179586 + 0.5)));
            break;
        case 3:
            s = std::sin(phase) >= 0.0 ? 1.0f : -1.0f;
            break;
        default:
            s = (float)std::sin(phase);
            break;
        }

        float env = std::min(1.0f, t / 0.008f) *
                    std::exp(-t * (3.0f / dur));

        out[start + i] += s * vol * env;
    }
}

// Filtered noise burst.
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
        float f = sweep > 0.0f
            ? freq * std::pow(sweep / freq, t / dur)
            : freq;

        float a = std::min(0.95f, 6.2831853f * f / RATE);
        lp += a * (noiseSeed(s) - lp);

        float env = std::min(1.0f, t / 0.004f) *
                    std::exp(-t * (3.0f / dur));

        out[start + i] += lp * vol * env;
    }
}

// Fluorescent hum.
inline std::vector<float> humBuffer() {
    const float dur = 6.0f;
    size_t n = (size_t)(RATE * dur);

    std::vector<float> buf(n, 0.0f);

    uint32_t s = 12345u;
    float lp = 0.0f;

    for (size_t i = 0; i < n; ++i) {
        float t = (float)i / RATE;

        float hum =
            0.115f * std::sin(6.2831853f * 49.0f * t) +
            0.075f * std::sin(6.2831853f * 98.0f * t + 0.4f) +
            0.045f * std::sin(6.2831853f * 147.0f * t + 1.1f) +
            0.020f * std::sin(6.2831853f * 245.0f * t + 2.0f);

        float buzz =
            0.012f * std::sin(6.2831853f * 392.0f * t) *
            (0.5f + 0.5f * std::sin(6.2831853f * (1.0f / 3.0f) * t));

        lp += 0.006f * (noiseSeed(s) - lp);

        float air = lp * 1.2f;
        float swell =
            0.90f + 0.10f * std::sin(6.2831853f * (1.0f / 6.0f) * t);

        buf[i] = hum * swell + buzz + air * 0.5f;
    }

    return buf;
}

// Pool hall.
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

        float swell =
            0.55f + 0.45f * std::sin(6.2831853f * (1.0f / 8.0f) * t);

        buf[i] = lp2 * 0.55f + lp * 0.16f * swell;

        for (int k = 0; k < 5; ++k) {
            float start = 0.7f + k * 1.55f;

            if (t >= start && t < start + 0.45f) {
                float u = t - start;

                buf[i] +=
                    0.10f *
                    std::sin(6.2831853f * (900.0f - u * 900.0f) * u) *
                    std::exp(-u * 18.0f);
            }
        }

        buf[i] += 0.010f * std::sin(6.2831853f * 49.0f * t);
    }

    return buf;
}

inline std::vector<float> underwaterBuffer() {
    const float dur = 9.0f;
    size_t n = (size_t)(RATE * dur);
    std::vector<float> buf(n, 0.0f);
    uint32_t s = 77193u;
    float low = 0.0f;
    float mid = 0.0f;
    for (size_t i = 0; i < n; ++i) {
        float t = (float)i / RATE;
        low += 0.0018f * (noiseSeed(s) - low);
        mid += 0.018f * (noiseSeed(s) - mid);
        float drone = 0.10f * std::sin(6.2831853f * 34.0f * t) +
                      0.045f * std::sin(6.2831853f * 51.0f * t + 0.8f);
        float pulse = 0.72f + 0.28f * std::sin(6.2831853f * 0.11f * t);
        buf[i] = low * 0.95f + mid * 0.08f + drone * pulse;
    }
    for (int i = 0; i < 7; ++i) {
        float at = 0.8f + i * 1.15f;
        addTone(buf, at, 260.0f + (i % 3) * 75.0f, 0.20f, 1, 0.028f, 1.8f);
        addTone(buf, at + 0.16f, 520.0f + (i % 2) * 110.0f, 0.12f, 0, 0.012f, 0.55f);
    }
    return buf;
}

// Night street.
inline std::vector<float> nightBuffer() {
    const float dur = 8.0f;
    size_t n = (size_t)(RATE * dur);

    std::vector<float> buf(n, 0.0f);

    uint32_t s = 5150u;
    float lp = 0.0f;
    float rainLow = 0.0f;
    float rainMid = 0.0f;

    for (size_t i = 0; i < n; ++i) {
        float t = (float)i / RATE;
        float noise = noiseSeed(s);
        lp += 0.02f * (noise - lp);
        rainLow += 0.0035f * (noise - rainLow);
        rainMid += 0.16f * (noise - rainMid);

        float wind = lp * 0.9f;
        float rain = rainLow * 0.38f + (noise - rainMid) * 0.018f;
        float drone =
            0.10f * std::sin(6.2831853f * 41.0f * t) +
            0.03f * std::sin(6.2831853f * 82.0f * t + 0.7f);

        buf[i] = wind * 0.35f + drone + rain * 0.34f;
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

inline std::vector<float> houndGrowlShot() {
    std::vector<float> b((size_t)(1.35f * RATE), 0.0f);
    addTone(b, 0.0f, 74.0f, 1.15f, 2, 0.20f, 0.55f);
    addTone(b, 0.04f, 39.0f, 1.20f, 0, 0.18f, 0.72f);
    addNoise(b, 0.0f, 1.05f, 460.0f, 0.22f, 90.0f);
    addNoise(b, 0.16f, 0.72f, 1100.0f, 0.055f, 250.0f);
    return b;
}

inline std::vector<float> houndStepShot() {
    std::vector<float> b((size_t)(0.28f * RATE), 0.0f);
    addTone(b, 0.0f, 52.0f, 0.22f, 0, 0.24f, 0.48f);
    addNoise(b, 0.0f, 0.16f, 210.0f, 0.22f, 65.0f);
    addNoise(b, 0.045f, 0.10f, 1250.0f, 0.035f, 330.0f);
    return b;
}

inline std::vector<float> splashShot() {
    std::vector<float> b((size_t)(0.72f * RATE), 0.0f);
    addNoise(b, 0.0f, 0.40f, 520.0f, 0.24f, 90.0f);
    addNoise(b, 0.025f, 0.23f, 1800.0f, 0.12f, 280.0f);
    addTone(b, 0.04f, 190.0f, 0.36f, 1, 0.075f, 0.38f);
    addNoise(b, 0.22f, 0.32f, 1050.0f, 0.055f, 450.0f);
    return b;
}

inline std::vector<float> pumpCycleShot() {
    std::vector<float> b((size_t)(2.20f * RATE), 0.0f);
    addTone(b, 0.0f, 48.0f, 2.1f, 2, 0.055f, 0.28f);
    addTone(b, 0.18f, 92.0f, 1.8f, 1, 0.032f, 0.20f);
    addTone(b, 0.55f, 56.0f, 1.4f, 2, 0.026f, 0.15f);
    addNoise(b, 0.0f, 1.9f, 340.0f, 0.095f, 28.0f);
    addNoise(b, 1.16f, 0.24f, 820.0f, 0.055f, 210.0f);
    addNoise(b, 1.42f, 0.18f, 540.0f, 0.045f, 150.0f);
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

    const float notes[4] = {
        523.0f, 659.0f, 784.0f, 1046.0f
    };

    for (int i = 0; i < 4; ++i) {
        addTone(b, (float)i * 0.15f, notes[i], 0.5f, 1, 0.10f, 0.0f);
    }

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
    std::atomic<float> submerged{0.0f};
    std::atomic<bool> running{false};

    std::vector<float> beds[3];
    std::vector<float> shots[12];
    std::vector<float> thump;
    std::vector<float> underwaterBed;
    size_t underwaterPos = 0;

#ifdef _WIN32
    HWAVEOUT dev = nullptr;
    WAVEHDR hdr[BUFFERS]{};
    std::vector<short> pcm[BUFFERS];
#elif defined(__APPLE__)
    AudioQueueRef queue = nullptr;
    AudioQueueBufferRef audioBuffers[BUFFERS]{};
#endif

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
    float underwaterL = 0.0f;
    float underwaterR = 0.0f;

    uint32_t rng = 0x51ED270Bu;
    bool assetsBuilt = false;

    ~Engine() {
        stop();
    }

    void init() {
        if (running.load()) return;

        if (!assetsBuilt) buildAssets();

#ifdef _WIN32

        if (dev) return;

        WAVEFORMATEX fmt{};
        fmt.wFormatTag = WAVE_FORMAT_PCM;
        fmt.nChannels = CHANNELS;
        fmt.nSamplesPerSec = RATE;
        fmt.wBitsPerSample = 16;
        fmt.nBlockAlign = (WORD)(CHANNELS * 2);
        fmt.nAvgBytesPerSec = RATE * CHANNELS * 2;
        fmt.cbSize = 0;

        if (waveOutOpen(&dev, WAVE_MAPPER, &fmt, 0, 0, CALLBACK_NULL)
            != MMSYSERR_NOERROR) {
            dev = nullptr;
            return;
        }

        scratch.assign((size_t)BLOCK * CHANNELS, 0.0f);

        for (int i = 0; i < BUFFERS; ++i) {
            pcm[i].assign((size_t)BLOCK * CHANNELS, 0);

            std::memset(&hdr[i], 0, sizeof(WAVEHDR));

            hdr[i].lpData = (LPSTR)pcm[i].data();
            hdr[i].dwBufferLength =
                (DWORD)(pcm[i].size() * sizeof(short));

            waveOutPrepareHeader(dev, &hdr[i], sizeof(WAVEHDR));
        }

        running.store(true);
        thread = std::thread([this] { run(); });

#elif defined(__APPLE__)

        if (queue) return;

        AudioStreamBasicDescription fmt{};

        fmt.mSampleRate = RATE;
        fmt.mFormatID = kAudioFormatLinearPCM;
        fmt.mFormatFlags =
            kAudioFormatFlagIsSignedInteger |
            kAudioFormatFlagIsPacked;

        fmt.mBytesPerPacket = CHANNELS * sizeof(int16_t);
        fmt.mFramesPerPacket = 1;
        fmt.mBytesPerFrame = CHANNELS * sizeof(int16_t);
        fmt.mChannelsPerFrame = CHANNELS;
        fmt.mBitsPerChannel = 16;
        fmt.mReserved = 0;

        scratch.assign((size_t)BLOCK * CHANNELS, 0.0f);

        OSStatus status = AudioQueueNewOutput(
            &fmt,
            &Engine::audioQueueCallback,
            this,
            nullptr,
            nullptr,
            0,
            &queue
        );

        if (status != noErr || !queue) {
            queue = nullptr;
            return;
        }

        const UInt32 bufferBytes =
            (UInt32)(BLOCK * CHANNELS * sizeof(int16_t));

        for (int i = 0; i < BUFFERS; ++i) {
            status = AudioQueueAllocateBuffer(
                queue,
                bufferBytes,
                &audioBuffers[i]
            );

            if (status != noErr) {
                AudioQueueDispose(queue, true);
                queue = nullptr;

                for (int j = 0; j < BUFFERS; ++j) {
                    audioBuffers[j] = nullptr;
                }

                return;
            }

            mixBlock(
                reinterpret_cast<short*>(audioBuffers[i]->mAudioData),
                BLOCK
            );

            audioBuffers[i]->mAudioDataByteSize = bufferBytes;

            status = AudioQueueEnqueueBuffer(
                queue,
                audioBuffers[i],
                0,
                nullptr
            );

            if (status != noErr) {
                AudioQueueDispose(queue, true);
                queue = nullptr;

                for (int j = 0; j < BUFFERS; ++j) {
                    audioBuffers[j] = nullptr;
                }

                return;
            }
        }

        running.store(true);

        status = AudioQueueStart(queue, nullptr);

        if (status != noErr) {
            running.store(false);
            AudioQueueDispose(queue, true);
            queue = nullptr;

            for (int i = 0; i < BUFFERS; ++i) {
                audioBuffers[i] = nullptr;
            }
        }

#elif defined(__linux__)
        // Silent backend for headless rendering and CI tests.
#endif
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

    void update(float d, bool inWater, bool underwater, bool moving,
                bool sprinting, bool stepped) {
        danger.store(std::clamp(d, 0.0f, 1.0f));
        submerged.store(underwater ? 1.0f : 0.0f);

        if (!stepped || !moving) return;

        std::vector<float> step((size_t)(0.17f * RATE), 0.0f);

        float f = inWater
            ? 700.0f
            : 1100.0f + (noiseSeed(rng) * 0.5f + 0.5f) * 500.0f;

        float vol = (sprinting ? 0.16f : 0.10f) *
                    (inWater ? 1.35f : 1.0f);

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
        else if (name == "growl") idx = 8;
        else if (name == "houndstep") idx = 9;
        else if (name == "splash") idx = 10;
        else if (name == "pump") idx = 11;

        if (idx < 0 || shots[idx].empty()) return;

        std::lock_guard<std::mutex> lock(mu);
        addVoice(shots[idx], 1.0f);
    }

    void stop() {
        running.store(false);

#ifdef _WIN32

        if (thread.joinable()) {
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

#elif defined(__APPLE__)

        if (queue) {
            AudioQueueStop(queue, true);
            AudioQueueDispose(queue, true);
            queue = nullptr;

            for (int i = 0; i < BUFFERS; ++i) {
                audioBuffers[i] = nullptr;
            }
        }

#endif

        std::lock_guard<std::mutex> lock(mu);

        voices.clear();
        prevBed = -1;
        fade = 0.0f;
    }

private:

#ifdef __APPLE__

    // AudioQueue calls this whenever it needs another audio block.
    static void audioQueueCallback(
        void* userData,
        AudioQueueRef inAQ,
        AudioQueueBufferRef inBuffer
    ) {
        Engine* engine = static_cast<Engine*>(userData);

        if (!engine || !engine->running.load()) return;

        engine->mixBlock(
            reinterpret_cast<short*>(inBuffer->mAudioData),
            BLOCK
        );

        inBuffer->mAudioDataByteSize =
            (UInt32)(BLOCK * CHANNELS * sizeof(int16_t));

        AudioQueueEnqueueBuffer(
            inAQ,
            inBuffer,
            0,
            nullptr
        );
    }

#endif

    void buildAssets() {
        beds[0] = humBuffer();
        beds[1] = poolBuffer();
        beds[2] = nightBuffer();
        underwaterBed = underwaterBuffer();

        thump = thumpBuffer();

        shots[0] = pickupShot();
        shots[1] = batteryShot();
        shots[2] = doorShot();
        shots[3] = lockedShot();
        shots[4] = hurtShot();
        shots[5] = screamShot();
        shots[6] = deathShot();
        shots[7] = winShot();
        shots[8] = houndGrowlShot();
        shots[9] = houndStepShot();
        shots[10] = splashShot();
        shots[11] = pumpCycleShot();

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

#ifdef _WIN32

    // Original Windows waveOut playback thread.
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

#endif

    // Shared software mixer used by both platforms.
    void mixBlock(short* out, int frames) {
        std::fill(scratch.begin(), scratch.end(), 0.0f);

        std::lock_guard<std::mutex> lock(mu);

        const float d = danger.load();
        const float wet = submerged.load();

        if (bedIndex >= 0 && bedIndex < 3 &&
            !beds[bedIndex].empty()) {

            const auto& b = beds[bedIndex];

            for (int i = 0; i < frames; ++i) {
                float s = b[bedPos];

                bedPos = (bedPos + 1) % b.size();

                scratch[(size_t)i * 2] += s;
                scratch[(size_t)i * 2 + 1] += s;
            }
        }

        if (wet > 0.001f && !underwaterBed.empty()) {
            for (int i = 0; i < frames; ++i) {
                float sample = underwaterBed[underwaterPos];
                underwaterPos = (underwaterPos + 1) % underwaterBed.size();
                float gain = wet * 0.34f;
                scratch[(size_t)i * 2] += sample * gain;
                scratch[(size_t)i * 2 + 1] += sample * gain;
            }
        }

        if (prevBed >= 0 && prevBed < 3 &&
            fade > 0.0f && !beds[prevBed].empty()) {

            const auto& b = beds[prevBed];

            for (int i = 0; i < frames; ++i) {
                float s = b[prevPos] * fade;

                prevPos = (prevPos + 1) % b.size();

                scratch[(size_t)i * 2] += s;
                scratch[(size_t)i * 2 + 1] += s;
            }

            fade = std::max(
                0.0f,
                fade - (float)frames / (RATE * 0.6f)
            );

            if (fade <= 0.0f) prevBed = -1;
        }

        for (auto& v : voices) {
            for (int i = 0;
                 i < frames && v.pos < v.pcm.size();
                 ++i, ++v.pos) {

                float s = v.pcm[v.pos] * v.gain;

                scratch[(size_t)i * 2] += s;
                scratch[(size_t)i * 2 + 1] += s;
            }
        }

        voices.erase(
            std::remove_if(
                voices.begin(),
                voices.end(),
                [](const Voice& v) {
                    return v.pos >= v.pcm.size();
                }
            ),
            voices.end()
        );

        if (d > 0.25f) {
            heartTimer -= (float)frames / RATE;

            if (heartTimer <= 0.0f) {
                heartTimer = 1.25f - d * 0.85f;

                addVoice(thump, 0.10f + d * 0.32f);

                heartSecond = 0.13f;
            }

            if (heartSecond > 0.0f) {
                heartSecond -= (float)frames / RATE;

                if (heartSecond <= 0.0f) {
                    addVoice(thump, 0.06f + d * 0.18f);
                }
            }
        } else {
            heartTimer = 0.3f;
            heartSecond = -1.0f;
        }

        const float vol = muted.load()
            ? 0.0f
            : (float)volume.load() / 100.0f;
        const float cutoff = 0.90f + (0.13f - 0.90f) * wet;

        for (int i = 0; i < frames; ++i) {
            underwaterL += cutoff * (scratch[(size_t)i * 2] - underwaterL);
            underwaterR += cutoff * (scratch[(size_t)i * 2 + 1] - underwaterR);
            scratch[(size_t)i * 2] = underwaterL;
            scratch[(size_t)i * 2 + 1] = underwaterR;
        }

        for (int i = 0; i < frames * CHANNELS; ++i) {
            float s = std::clamp(
                scratch[(size_t)i] * vol,
                -1.0f,
                1.0f
            );

            out[i] = (short)(s * 32767.0f);
        }
    }
};

} // namespace aud
