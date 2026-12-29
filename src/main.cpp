#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "asset_pipeline.hpp"
#include "asset_shaders.hpp"
#include "audio.hpp"
#include "font.hpp"
#include "game.hpp"
#include "gfx2d.hpp"
#include "menu.hpp"
#include "monsters.hpp"
#include "settings.hpp"
#include "screenshot.hpp"
#include "shaders.hpp"
#include "sprites.hpp"
#include "textures.hpp"
#include "util.hpp"
#include "version.hpp"
#include "world.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <cstdint>
#include <filesystem>
#include <string>
#include <unordered_map>
#include <vector>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#elif defined(__APPLE__)
#include <mach-o/dyld.h>
#endif

static constexpr int START_W = 1600;
static constexpr int START_H = 900;

// ---------------------------------------------------------------- context --
struct Vertex { glm::vec3 p, n; glm::vec2 uv; };

struct BoxInstance {
    glm::mat4 model{1.0f};
    glm::vec4 color{1.0f};
    glm::vec4 material{0.0f};
    glm::vec4 extra{0.0f};
};

struct RT { GLuint fbo = 0, color = 0, depth = 0; int w = 0, h = 0; };

enum { P_SCENE = 0, P_SHADOW = 1, P_BRIGHT = 2, P_BLUR = 3, P_POST = 4, P_SPRITE = 5,
       P_MONSTER = 6, P_MSHADOW = 7, P_SKY = 8, P_VIEWMODEL = 9, P_ASSET = 10, P_COUNT = 11 };

static GLFWwindow* gWindow = nullptr;
static int gWidth = START_W, gHeight = START_H;
static GLuint gProg[P_COUNT] = {};
static std::unordered_map<std::string, GLint> gUni[P_COUNT];
static GLuint gCubeVAO = 0, gCubeVBO = 0, gInstanceVBO = 0, gAssetInstanceVBO = 0, gCylinderVAO = 0, gCylinderVBO = 0, gSphereVAO = 0, gSphereVBO = 0, gQuadVAO = 0, gQuadVBO = 0;
static std::vector<BoxInstance> gBoxInstances;
static GLsizei gCylinderVertexCount = 0, gSphereVertexCount = 0;
static GLuint gSpriteVAO = 0, gSpriteVBO = 0;
static GLuint gFontTex = 0, gGlowTex = 0;
static RT gScene, gBloomA, gBloomB, gShadow;
static tex::Textures gTextures;
static World gWorld;
static asset::Scene gAssetScene;
static std::vector<Box> gAssetCollisionBoxes;
static aud::Engine gAudio;
static Game gGame;
static std::vector<Box> gDynamic;
static Batch gGlowSprites, gTextWorld, gHud, gStars;
static float gFlashPower = 1.0f;
static float gDanger = 999.0f;
static Box gDoorBox;
static monsters::Library gMonsters;
static monsters::Mesh gViewmodelMesh;
static std::vector<monsters::Rig> gRigs;
static float gPlayerSpeed = 0.0f;
static float gPlayerHeight = 1.78f;
static float gEyeHeight = 1.70f;
static float gOxygen = 100.0f;
static float gLandDip = 0.0f;
static bool gCrouch = false;

static Settings gSettings;
static Menu gMenu;
static int gMap = MAP_BACKROOMS;
static bool gShadowOn = true;
static float gBloomAmount = 1.0f;
static bool gReflectOn = true;
static int gLampBudget = 8;
static float gFov = 74.0f;
static float gSens = 22.0f;
static float gPostGrain = 1.0f, gPostDistort = 1.0f, gPostAberr = 1.0f, gPostVignette = 1.0f;
static float gShake = 0.0f, gWet = 0.0f, gFps = 60.0f;
static bool gWasWading = false;
static float gPumpTimer = 4.0f;
static float gMouseX = 0.0f, gMouseY = 0.0f;
static bool gClick = false;
static float gAutoTimer = 0.0f, gFrameAvg = 16.0f;
static int gLastQuality = 2;
static int gLastProfile = 0;
static bool gStep = false;
static float gVelX = 0.0f, gVelZ = 0.0f;

// ----------------------------------------------------------------- player --
static glm::vec3 gEye(-22.0f, 1.70f, 0.0f);
static glm::vec3 gCameraOffset(0.0f);
static float gYaw = 0.0f, gPitch = 0.0f, gRoll = 0.0f;
static float gFeet = 0.0f;

static float gDelta = 0.0f, gLastFrame = 0.0f, gTime = 0.0f, gBob = 0.0f;
static double gLastX = START_W * 0.5, gLastY = START_H * 0.5;
static bool gFirstMouse = true, gCaptured = true;
static bool gSelfTest = false;
static float gRenderScale = 1.0f;

// A GUI build has no console. Show startup errors in a message box instead.
static void fatal(const char* msg) {
    if (gSelfTest) {
        std::fprintf(stderr, "%s\n", msg);
        return;
    }
#ifdef _WIN32
    MessageBoxA(nullptr, msg, MILX_TITLE, MB_OK | MB_ICONERROR);
#endif
}
static RT gRefl;               // mirrored scene for the water reflection

static bool makeSceneRT(RT& rt, int w, int h);
static bool makeBloomRT(RT& rt, int w, int h);
static bool makeShadowRT(RT& rt, int size);
static glm::vec3 ambientFor(const glm::vec3& eye);

static glm::vec4 gFrustumPlanes[6];

static void setRenderFrustum(const glm::mat4& clipFromWorld) {
    const glm::vec4 r0(clipFromWorld[0][0], clipFromWorld[1][0], clipFromWorld[2][0], clipFromWorld[3][0]);
    const glm::vec4 r1(clipFromWorld[0][1], clipFromWorld[1][1], clipFromWorld[2][1], clipFromWorld[3][1]);
    const glm::vec4 r2(clipFromWorld[0][2], clipFromWorld[1][2], clipFromWorld[2][2], clipFromWorld[3][2]);
    const glm::vec4 r3(clipFromWorld[0][3], clipFromWorld[1][3], clipFromWorld[2][3], clipFromWorld[3][3]);
    const glm::vec4 raw[6] = {r3 + r0, r3 - r0, r3 + r1, r3 - r1, r3 + r2, r3 - r2};
    for (int i = 0; i < 6; ++i) {
        float n = glm::length(glm::vec3(raw[i]));
        gFrustumPlanes[i] = n > 0.000001f ? raw[i] / n : raw[i];
    }
}

static bool sphereInRenderFrustum(const glm::vec3& center, float radius) {
    for (const auto& p : gFrustumPlanes) {
        if (glm::dot(glm::vec3(p), center) + p.w < -radius) return false;
    }
    return true;
}

static bool boxInRenderFrustum(const Box& b) {
    float c = std::cos(b.rotY);
    float sn = std::sin(b.rotY);
    glm::vec3 h(std::fabs(c) * b.scale.x * 0.5f + std::fabs(sn) * b.scale.z * 0.5f,
                b.scale.y * 0.5f,
                std::fabs(sn) * b.scale.x * 0.5f + std::fabs(c) * b.scale.z * 0.5f);
    for (const auto& p : gFrustumPlanes) {
        glm::vec3 n(p);
        float r = glm::dot(glm::abs(n), h);
        if (glm::dot(n, b.pos) + p.w < -r) return false;
    }
    return true;
}


static void recreateTargets() {
    int sw = std::max((int)(gWidth * gRenderScale), 320);
    int sh = std::max((int)(gHeight * gRenderScale), 180);
    makeSceneRT(gScene, sw, sh);
    makeSceneRT(gRefl, std::max(sw / 2, 160), std::max(sh / 2, 90));
    int bw = std::max(sw / 6, 1), bh = std::max(sh / 6, 1);
    makeBloomRT(gBloomA, bw, bh);
    makeBloomRT(gBloomB, bw, bh);
}

static void applySettings(bool rebuild) {
    QualityPreset q = qualityPreset(gSettings.quality);
    gShadowOn = q.shadowSize > 0;
    gBloomAmount = q.bloom ? 1.0f : 0.0f;
    gReflectOn = q.reflect;
    gLampBudget = q.lamps;
    gFov = gSettings.fov;
    gSens = gSettings.sens;
    gPostGrain = gSettings.grain / 100.0f;
    gPostDistort = gSettings.distort / 100.0f;
    gPostAberr = gSettings.aberr / 100.0f;
    gPostVignette = gSettings.vignette / 100.0f;
    gAudio.setVolume((int)std::round(gSettings.vol));
    if (rebuild) {
        gRenderScale = std::min(gRenderScale, q.maxScale);
        recreateTargets();
        if (gShadowOn) makeShadowRT(gShadow, q.shadowSize);
    }
}

// --------------------------------------------------------------- utilities --
static GLint U(int p, const char* name) {
    auto& cache = gUni[p];
    auto it = cache.find(name);
    if (it != cache.end()) return it->second;
    GLint loc = glGetUniformLocation(gProg[p], name);
    cache[name] = loc;
    return loc;
}

static GLuint compileShader(GLenum type, const char* src, const char* label) {
    GLuint s = glCreateShader(type);
    glShaderSource(s, 1, &src, nullptr);
    glCompileShader(s);
    GLint ok = 0;
    glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[4096];
        glGetShaderInfoLog(s, 4096, nullptr, log);
        std::fprintf(stderr, "[shader] %s compile error:\n%s\n", label, log);
    }
    return s;
}

static bool makeProgram(int slot, const char* vs, const char* fs, const char* label) {
    GLuint v = compileShader(GL_VERTEX_SHADER, vs, label);
    GLuint f = compileShader(GL_FRAGMENT_SHADER, fs, label);
    gProg[slot] = glCreateProgram();
    glAttachShader(gProg[slot], v);
    glAttachShader(gProg[slot], f);
    glLinkProgram(gProg[slot]);
    GLint ok = 0;
    glGetProgramiv(gProg[slot], GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[4096];
        glGetProgramInfoLog(gProg[slot], 4096, nullptr, log);
        std::fprintf(stderr, "[shader] %s link error:\n%s\n", label, log);
    }
    glDeleteShader(v);
    glDeleteShader(f);
    gUni[slot].clear();
    return ok == GL_TRUE;
}

static void destroyRT(RT& rt) {
    if (rt.fbo) glDeleteFramebuffers(1, &rt.fbo);
    if (rt.color) glDeleteTextures(1, &rt.color);
    if (rt.depth) glDeleteTextures(1, &rt.depth);
    rt = RT{};
}

static bool makeSceneRT(RT& rt, int w, int h) {
    destroyRT(rt);
    rt.w = w; rt.h = h;
    glGenFramebuffers(1, &rt.fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, rt.fbo);

    glGenTextures(1, &rt.color);
    glBindTexture(GL_TEXTURE_2D, rt.color);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, w, h, 0, GL_RGBA, GL_HALF_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, rt.color, 0);

    glGenTextures(1, &rt.depth);
    glBindTexture(GL_TEXTURE_2D, rt.depth);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, w, h, 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, rt.depth, 0);

    bool ok = glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    return ok;
}

static bool makeBloomRT(RT& rt, int w, int h) {
    destroyRT(rt);
    rt.w = w; rt.h = h;
    glGenFramebuffers(1, &rt.fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, rt.fbo);
    glGenTextures(1, &rt.color);
    glBindTexture(GL_TEXTURE_2D, rt.color);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, w, h, 0, GL_RGBA, GL_HALF_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, rt.color, 0);
    bool ok = glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    return ok;
}

static bool makeShadowRT(RT& rt, int size) {
    destroyRT(rt);
    rt.w = rt.h = size;
    glGenFramebuffers(1, &rt.fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, rt.fbo);
    glGenTextures(1, &rt.depth);
    glBindTexture(GL_TEXTURE_2D, rt.depth);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, size, size, 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
    const GLfloat border[4] = {1.0f, 1.0f, 1.0f, 1.0f};
    glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, border);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, rt.depth, 0);
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
    bool ok = glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    return ok;
}

static void makeCylinderMesh() {
    std::vector<Vertex> verts;
    const int segments = 20;
    auto triangle = [&](Vertex a, Vertex b, Vertex c) {
        verts.push_back(a);
        verts.push_back(b);
        verts.push_back(c);
    };
    for (int i = 0; i < segments; ++i) {
        float u0 = (float)i / segments;
        float u1 = (float)(i + 1) / segments;
        float a0 = u0 * 6.2831853f;
        float a1 = u1 * 6.2831853f;
        glm::vec3 n0(std::cos(a0), 0.0f, std::sin(a0));
        glm::vec3 n1(std::cos(a1), 0.0f, std::sin(a1));
        glm::vec3 b0(n0.x * 0.5f, -0.5f, n0.z * 0.5f);
        glm::vec3 t0(n0.x * 0.5f, 0.5f, n0.z * 0.5f);
        glm::vec3 b1(n1.x * 0.5f, -0.5f, n1.z * 0.5f);
        glm::vec3 t1(n1.x * 0.5f, 0.5f, n1.z * 0.5f);
        Vertex vb0{b0, n0, {u0, 0.0f}};
        Vertex vt0{t0, n0, {u0, 1.0f}};
        Vertex vb1{b1, n1, {u1, 0.0f}};
        Vertex vt1{t1, n1, {u1, 1.0f}};
        triangle(vb0, vt0, vt1);
        triangle(vb0, vt1, vb1);

        Vertex topCenter{{0.0f, 0.5f, 0.0f}, {0.0f, 1.0f, 0.0f}, {0.5f, 0.5f}};
        Vertex topA{t0, {0.0f, 1.0f, 0.0f}, {n0.x * 0.5f + 0.5f, n0.z * 0.5f + 0.5f}};
        Vertex topB{t1, {0.0f, 1.0f, 0.0f}, {n1.x * 0.5f + 0.5f, n1.z * 0.5f + 0.5f}};
        triangle(topCenter, topB, topA);

        Vertex bottomCenter{{0.0f, -0.5f, 0.0f}, {0.0f, -1.0f, 0.0f}, {0.5f, 0.5f}};
        Vertex bottomA{b0, {0.0f, -1.0f, 0.0f}, {n0.x * 0.5f + 0.5f, n0.z * 0.5f + 0.5f}};
        Vertex bottomB{b1, {0.0f, -1.0f, 0.0f}, {n1.x * 0.5f + 0.5f, n1.z * 0.5f + 0.5f}};
        triangle(bottomCenter, bottomA, bottomB);
    }

    gCylinderVertexCount = (GLsizei)verts.size();
    glGenVertexArrays(1, &gCylinderVAO);
    glGenBuffers(1, &gCylinderVBO);
    glBindVertexArray(gCylinderVAO);
    glBindBuffer(GL_ARRAY_BUFFER, gCylinderVBO);
    glBufferData(GL_ARRAY_BUFFER, verts.size() * sizeof(Vertex), verts.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, p));
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, n));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, uv));
    glEnableVertexAttribArray(2);
    glBindVertexArray(0);
}

static glm::mat4 cylinderModel(const Cylinder& cylinder) {
    glm::mat4 model = glm::translate(glm::mat4(1.0f), cylinder.pos);
    model = glm::rotate(model, cylinder.rotation.y, glm::vec3(0.0f, 1.0f, 0.0f));
    model = glm::rotate(model, cylinder.rotation.x, glm::vec3(1.0f, 0.0f, 0.0f));
    model = glm::rotate(model, cylinder.rotation.z, glm::vec3(0.0f, 0.0f, 1.0f));
    return glm::scale(model, cylinder.scale);
}

static glm::mat4 sphereModel(const Sphere& sphere) {
    return glm::scale(glm::translate(glm::mat4(1.0f), sphere.pos), sphere.scale);
}

static void drawAssetShadows(const glm::mat4& lightSpace) {
    if (!gAssetScene.loaded) return;
    glUseProgram(gProg[P_SHADOW]);
    glUniformMatrix4fv(U(P_SHADOW, "uLightSpace"), 1, GL_FALSE, glm::value_ptr(lightSpace));
    glUniform1f(U(P_SHADOW, "uInstanced"), 0.0f);
    glUniform1f(U(P_SHADOW, "uAssetInstanced"), 1.0f);
    static std::vector<glm::mat4> transforms;
    for (const auto& batch : gAssetScene.batches) {
        if (batch.primitiveIndex >= gAssetScene.primitives.size() || batch.placements.empty()) continue;
        const auto& primitive = gAssetScene.primitives[batch.primitiveIndex];
        transforms.clear();
        for (const auto& placement : batch.placements)
            transforms.push_back(gAssetScene.rootTransform * placement);
        glBindBuffer(GL_ARRAY_BUFFER, gAssetInstanceVBO);
        glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(transforms.size() * sizeof(glm::mat4)),
                     transforms.data(), GL_STREAM_DRAW);
        glBindVertexArray(primitive.vao);
        glDrawElementsInstanced(GL_TRIANGLES, primitive.indexCount, GL_UNSIGNED_INT, nullptr,
                                (GLsizei)transforms.size());
    }
    glUniform1f(U(P_SHADOW, "uAssetInstanced"), 0.0f);
    glBindVertexArray(0);
}

static void drawAssetScene(const glm::mat4& view, const glm::mat4& projection,
                           const glm::mat4& lightSpace, const glm::vec3& eye,
                           const glm::vec3& front, const glm::vec3& fogColor,
                           float fogDensity, const glm::vec3& ambient,
                           const glm::vec3* lampPos, const glm::vec3* lampColor,
                           const float* lampPower, int lampCount, float clipY) {
    if (!gAssetScene.loaded) return;
    glUseProgram(gProg[P_ASSET]);
    glUniformMatrix4fv(U(P_ASSET, "uView"), 1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(U(P_ASSET, "uProjection"), 1, GL_FALSE, glm::value_ptr(projection));
    glUniformMatrix4fv(U(P_ASSET, "uLightSpace"), 1, GL_FALSE, glm::value_ptr(lightSpace));
    glUniform3fv(U(P_ASSET, "uViewPos"), 1, glm::value_ptr(eye));
    glUniform3fv(U(P_ASSET, "uCameraDir"), 1, glm::value_ptr(front));
    glUniform3fv(U(P_ASSET, "uAmbient"), 1, glm::value_ptr(ambient));
    glUniform3fv(U(P_ASSET, "uFogColor"), 1, glm::value_ptr(fogColor));
    glUniform1f(U(P_ASSET, "uFogDensity"), fogDensity);
    glUniform1f(U(P_ASSET, "uFlashlightOn"), gFlashPower);
    glUniform1f(U(P_ASSET, "uShadowOn"), gShadowOn ? 1.0f : 0.0f);
    glUniform1f(U(P_ASSET, "uClipY"), clipY);
    glUniform1i(U(P_ASSET, "uBaseColorTexture"), 0);
    glUniform1i(U(P_ASSET, "uNormalTexture"), 1);
    glUniform1i(U(P_ASSET, "uMetallicRoughnessTexture"), 2);
    glUniform1i(U(P_ASSET, "uOcclusionTexture"), 3);
    glUniform1i(U(P_ASSET, "uEmissiveTexture"), 4);
    glUniform1i(U(P_ASSET, "uShadowMap"), 5);
    glUniform1i(U(P_ASSET, "uLampCount"), lampCount);
    if (lampCount > 0) {
        glUniform3fv(U(P_ASSET, "uLampPos[0]"), lampCount, glm::value_ptr(lampPos[0]));
        glUniform3fv(U(P_ASSET, "uLampColor[0]"), lampCount, glm::value_ptr(lampColor[0]));
        glUniform1fv(U(P_ASSET, "uLampPower[0]"), lampCount, lampPower);
    }
    glActiveTexture(GL_TEXTURE5);
    glBindTexture(GL_TEXTURE_2D, gShadow.depth);

    auto applyMaterial = [&](const asset::Material& material) {
        glUniform4fv(U(P_ASSET, "uBaseColorFactor"), 1, glm::value_ptr(material.baseColor));
        glUniform3fv(U(P_ASSET, "uEmissiveFactor"), 1, glm::value_ptr(material.emissive));
        glUniform1f(U(P_ASSET, "uMetallicFactor"), material.metallic);
        glUniform1f(U(P_ASSET, "uRoughnessFactor"), material.roughness);
        glUniform1f(U(P_ASSET, "uAlphaCutoff"), material.alphaCutoff);
        glUniform1i(U(P_ASSET, "uAlphaMode"), material.alphaMode);
        glUniform1i(U(P_ASSET, "uDoubleSided"), material.doubleSided ? 1 : 0);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, material.baseColorTexture);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, material.normalTexture);
        glActiveTexture(GL_TEXTURE2);
        glBindTexture(GL_TEXTURE_2D, material.metallicRoughnessTexture);
        glActiveTexture(GL_TEXTURE3);
        glBindTexture(GL_TEXTURE_2D, material.occlusionTexture);
        glActiveTexture(GL_TEXTURE4);
        glBindTexture(GL_TEXTURE_2D, material.emissiveTexture);
        if (material.doubleSided) glDisable(GL_CULL_FACE);
        else glEnable(GL_CULL_FACE);
    };

    auto drawMaterial = [&](const asset::Primitive& primitive) {
        glm::mat4 model = gAssetScene.rootTransform * primitive.placement;
        glUniform1f(U(P_ASSET, "uInstanced"), 0.0f);
        glUniformMatrix4fv(U(P_ASSET, "uModel"), 1, GL_FALSE, glm::value_ptr(model));
        applyMaterial(gAssetScene.materials[primitive.material]);
        glBindVertexArray(primitive.vao);
        glDrawElements(GL_TRIANGLES, primitive.indexCount, GL_UNSIGNED_INT, nullptr);
    };

    glDisable(GL_BLEND);
    glDepthMask(GL_TRUE);
    glEnable(GL_DEPTH_TEST);
    glUniform1f(U(P_ASSET, "uInstanced"), 1.0f);
    static std::vector<glm::mat4> transforms;
    for (const auto& batch : gAssetScene.batches) {
        if (batch.primitiveIndex >= gAssetScene.primitives.size() || batch.placements.empty()) continue;
        const auto& primitive = gAssetScene.primitives[batch.primitiveIndex];
        const auto& material = gAssetScene.materials[primitive.material];
        if (material.alphaMode == 2) continue;
        applyMaterial(material);
        transforms.clear();
        for (const auto& placement : batch.placements)
            transforms.push_back(gAssetScene.rootTransform * placement);
        glBindBuffer(GL_ARRAY_BUFFER, gAssetInstanceVBO);
        glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(transforms.size() * sizeof(glm::mat4)),
                     transforms.data(), GL_STREAM_DRAW);
        glBindVertexArray(primitive.vao);
        glDrawElementsInstanced(GL_TRIANGLES, primitive.indexCount, GL_UNSIGNED_INT, nullptr,
                                (GLsizei)transforms.size());
    }
    glUniform1f(U(P_ASSET, "uInstanced"), 0.0f);

    static std::vector<size_t> transparent;
    transparent.clear();
    for (size_t i = 0; i < gAssetScene.primitives.size(); ++i) {
        if (gAssetScene.materials[gAssetScene.primitives[i].material].alphaMode == 2)
            transparent.push_back(i);
    }
    std::sort(transparent.begin(), transparent.end(), [&](size_t a, size_t b) {
        glm::vec3 deltaA = glm::vec3(gAssetScene.rootTransform * glm::vec4(gAssetScene.primitives[a].center, 1.0f)) - eye;
        glm::vec3 deltaB = glm::vec3(gAssetScene.rootTransform * glm::vec4(gAssetScene.primitives[b].center, 1.0f)) - eye;
        float da = glm::dot(deltaA, deltaA);
        float db = glm::dot(deltaB, deltaB);
        return da > db;
    });
    if (!transparent.empty()) {
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);
        for (size_t index : transparent) drawMaterial(gAssetScene.primitives[index]);
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
    }
    glDisable(GL_CULL_FACE);
    glBindVertexArray(0);
}

static void makeSphereMesh() {
    std::vector<Vertex> verts;
    const int segments = 24;
    const int rings = 16;
    auto point = [&](int iy, int ix, glm::vec3& p, glm::vec3& n, glm::vec2& uv) {
        float v = (float)iy / (float)rings;
        float u = (float)ix / (float)segments;
        float phi = v * 3.14159265f;
        float theta = u * 6.2831853f;
        n = glm::vec3(std::sin(phi) * std::cos(theta),
                      std::cos(phi),
                      std::sin(phi) * std::sin(theta));
        p = n * 0.5f;
        uv = {u, v};
    };
    for (int iy = 0; iy < rings; ++iy) {
        for (int ix = 0; ix < segments; ++ix) {
            glm::vec3 p00, n00, p10, n10, p01, n01, p11, n11;
            glm::vec2 uv00, uv10, uv01, uv11;
            point(iy, ix, p00, n00, uv00);
            point(iy + 1, ix, p10, n10, uv10);
            point(iy, ix + 1, p01, n01, uv01);
            point(iy + 1, ix + 1, p11, n11, uv11);
            verts.push_back({p00, n00, uv00});
            verts.push_back({p10, n10, uv10});
            verts.push_back({p01, n01, uv01});
            verts.push_back({p01, n01, uv01});
            verts.push_back({p10, n10, uv10});
            verts.push_back({p11, n11, uv11});
        }
    }
    gSphereVertexCount = (GLsizei)verts.size();
    glGenVertexArrays(1, &gSphereVAO);
    glGenBuffers(1, &gSphereVBO);
    glBindVertexArray(gSphereVAO);
    glBindBuffer(GL_ARRAY_BUFFER, gSphereVBO);
    glBufferData(GL_ARRAY_BUFFER, verts.size() * sizeof(Vertex), verts.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, p));
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, n));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, uv));
    glEnableVertexAttribArray(2);
    glBindVertexArray(0);
}

static void makeCube() {
    std::vector<Vertex> verts;
    auto face = [&](glm::vec3 a, glm::vec3 b, glm::vec3 c, glm::vec3 d, glm::vec3 n) {
        Vertex v[] = {{a, n, {0, 0}}, {b, n, {1, 0}}, {c, n, {1, 1}},
                      {a, n, {0, 0}}, {c, n, {1, 1}}, {d, n, {0, 1}}};
        verts.insert(verts.end(), std::begin(v), std::end(v));
    };
    face({-.5f, -.5f, .5f}, {.5f, -.5f, .5f}, {.5f, .5f, .5f}, {-.5f, .5f, .5f}, {0, 0, 1});
    face({.5f, -.5f, -.5f}, {-.5f, -.5f, -.5f}, {-.5f, .5f, -.5f}, {.5f, .5f, -.5f}, {0, 0, -1});
    face({-.5f, -.5f, -.5f}, {-.5f, -.5f, .5f}, {-.5f, .5f, .5f}, {-.5f, .5f, -.5f}, {-1, 0, 0});
    face({.5f, -.5f, .5f}, {.5f, -.5f, -.5f}, {.5f, .5f, -.5f}, {.5f, .5f, .5f}, {1, 0, 0});
    face({-.5f, .5f, .5f}, {.5f, .5f, .5f}, {.5f, .5f, -.5f}, {-.5f, .5f, -.5f}, {0, 1, 0});
    face({-.5f, -.5f, -.5f}, {.5f, -.5f, -.5f}, {.5f, -.5f, .5f}, {-.5f, -.5f, .5f}, {0, -1, 0});

    glGenVertexArrays(1, &gCubeVAO);
    glGenBuffers(1, &gCubeVBO);
    glBindVertexArray(gCubeVAO);
    glBindBuffer(GL_ARRAY_BUFFER, gCubeVBO);
    glBufferData(GL_ARRAY_BUFFER, verts.size() * sizeof(Vertex), verts.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, p));
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, n));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, uv));
    glEnableVertexAttribArray(2);

    glGenBuffers(1, &gInstanceVBO);
    glBindBuffer(GL_ARRAY_BUFFER, gInstanceVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(BoxInstance), nullptr, GL_STREAM_DRAW);
    for (GLuint column = 0; column < 4; ++column) {
        GLuint location = 3 + column;
        glEnableVertexAttribArray(location);
        glVertexAttribPointer(location, 4, GL_FLOAT, GL_FALSE, sizeof(BoxInstance),
                              (void*)(offsetof(BoxInstance, model) + column * sizeof(glm::vec4)));
        glVertexAttribDivisor(location, 1);
    }
    glEnableVertexAttribArray(7);
    glVertexAttribPointer(7, 4, GL_FLOAT, GL_FALSE, sizeof(BoxInstance), (void*)offsetof(BoxInstance, color));
    glVertexAttribDivisor(7, 1);
    glEnableVertexAttribArray(8);
    glVertexAttribPointer(8, 4, GL_FLOAT, GL_FALSE, sizeof(BoxInstance), (void*)offsetof(BoxInstance, material));
    glVertexAttribDivisor(8, 1);
    glEnableVertexAttribArray(9);
    glVertexAttribPointer(9, 4, GL_FLOAT, GL_FALSE, sizeof(BoxInstance), (void*)offsetof(BoxInstance, extra));
    glVertexAttribDivisor(9, 1);
    gBoxInstances.reserve(2048);

    const float quad[] = {-1, -1, 1, -1, 1, 1, -1, -1, 1, 1, -1, 1};
    glGenVertexArrays(1, &gQuadVAO);
    glGenBuffers(1, &gQuadVBO);
    glBindVertexArray(gQuadVAO);
    glBindBuffer(GL_ARRAY_BUFFER, gQuadVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(quad), quad, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glBindVertexArray(0);
}

// ---------------------------------------------------------------- UI art ----
static void makeSpriteAssets() {
    gFontTex = font::makeAtlas();
    gGlowTex = sprites::buildGlow();

    glGenVertexArrays(1, &gSpriteVAO);
    glGenBuffers(1, &gSpriteVBO);
    glBindVertexArray(gSpriteVAO);
    glBindBuffer(GL_ARRAY_BUFFER, gSpriteVBO);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(SpriteVertex), (void*)offsetof(SpriteVertex, p));
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(SpriteVertex), (void*)offsetof(SpriteVertex, uv));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, sizeof(SpriteVertex), (void*)offsetof(SpriteVertex, color));
    glEnableVertexAttribArray(2);
    glBindVertexArray(0);
}

static void makeViewmodel() {
    monsters::MeshBuilder b;
    // Flashlight body, head and lens.
    b.tube({0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, -0.42f}, 0.036f, 0.032f, 0, 10, 4);
    b.tube({0.0f, 0.0f, -0.42f}, {0.0f, 0.0f, -0.54f}, 0.052f, 0.060f, 0, 12, 3);
    b.ellipsoid({0.0f, 0.0f, -0.55f}, {0.058f, 0.058f, 0.022f}, 0, 12, 6, 1.0f);
    // Grip.
    b.box({0.0f, -0.070f, -0.16f}, {0.036f, 0.062f, 0.09f}, 0);
    // Hands.
    b.ellipsoid({0.050f, -0.078f, -0.18f}, {0.044f, 0.036f, 0.062f}, 0, 10, 6, 2.0f);
    b.ellipsoid({-0.050f, -0.086f, -0.28f}, {0.044f, 0.036f, 0.062f}, 0, 10, 6, 2.0f);
    // Arms.
    b.tube({0.050f, -0.078f, -0.18f}, {0.22f, -0.30f, 0.10f}, 0.034f, 0.052f, 0, 8, 3, 2.0f);
    b.tube({-0.050f, -0.086f, -0.28f}, {-0.22f, -0.32f, 0.10f}, 0.034f, 0.052f, 0, 8, 3, 2.0f);
    gViewmodelMesh.upload(b.v);
}

static void drawSpriteBatch(Batch& b, GLuint tex, const glm::mat4& viewProj, bool world,
                            const glm::vec3& camPos, const glm::vec3& fogColor, float fogDensity,
                            bool additive, float emissive) {
    if (b.empty()) return;
    glUseProgram(gProg[P_SPRITE]);
    glUniformMatrix4fv(U(P_SPRITE, "uViewProj"), 1, GL_FALSE, glm::value_ptr(viewProj));
    glUniform3fv(U(P_SPRITE, "uCamPos"), 1, glm::value_ptr(camPos));
    glUniform3fv(U(P_SPRITE, "uFogColor"), 1, glm::value_ptr(fogColor));
    glUniform1f(U(P_SPRITE, "uFogDensity"), fogDensity);
    glUniform1f(U(P_SPRITE, "uFogged"), world ? 1.0f : 0.0f);
    glUniform1f(U(P_SPRITE, "uEmissive"), emissive);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, tex);
    glUniform1i(U(P_SPRITE, "uTex"), 0);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, additive ? GL_ONE : GL_ONE_MINUS_SRC_ALPHA);
    glBindVertexArray(gSpriteVAO);
    glBindBuffer(GL_ARRAY_BUFFER, gSpriteVBO);
    glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(b.verts.size() * sizeof(SpriteVertex)),
                 b.verts.data(), GL_STREAM_DRAW);
    glDrawArrays(GL_TRIANGLES, 0, (GLsizei)b.verts.size());
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

static void buildHud(int w, int h, const glm::vec3& eye) {
    Batch& b = gHud;
    b.clear();
    const float W = (float)w, H = (float)h;
    const float k = std::max(0.55f, std::min(W / 1600.0f, H / 900.0f));
    const float margin = 28.0f * k;
    const glm::vec4 white(0.91f, 0.90f, 0.82f, 0.96f);
    const glm::vec4 muted(0.72f, 0.70f, 0.61f, 0.90f);
    const glm::vec4 faint(0.52f, 0.50f, 0.43f, 0.82f);
    const glm::vec4 warning(0.88f, 0.34f, 0.25f, 0.98f);
    const float small = 2.8f * k;

    // Reference-style field HUD: sparse text, no opaque dashboard panels.
    gfx::text(b, margin, margin, small, std::string("MILXROOMS v") + MILX_VERSION, white, W, H);
    gfx::text(b, margin, margin + 34.0f * k, small, "OBJECTIVE:", white, W, H);
    gfx::text(b, margin, margin + 58.0f * k, small, "EXPLORE AND ESCAPE", white, W, H);
    std::string objective = gGame.won ? "YOU ESCAPED" :
        (gGame.exitUnlocked() ? "EXIT OPEN - FIND IT" :
         "FIND " + std::to_string(Game::PART_TOTAL - gGame.parts) + " FUSE PARTS");
    gfx::text(b, margin, margin + 108.0f * k, small, objective, muted, W, H);
    gfx::text(b, margin, margin + 132.0f * k, small, "AVOID ENTITIES", muted, W, H);

    // Five outlined inventory cells, matching the original MILXROOMS HUD.
    const float slot = 48.0f * k, gap = 16.0f * k;
    const float total = slot * 5.0f + gap * 4.0f;
    const float sx = (W - total) * 0.5f;
    const float sy = H - 82.0f * k;
    for (int i = 0; i < 5; ++i) {
        const float x = sx + i * (slot + gap);
        gfx::solidRect(b, x, sy, slot, 1.0f * k, W, H, faint);
        gfx::solidRect(b, x, sy + slot - 1.0f * k, slot, 1.0f * k, W, H, faint);
        gfx::solidRect(b, x, sy, 1.0f * k, slot, W, H, faint);
        gfx::solidRect(b, x + slot - 1.0f * k, sy, 1.0f * k, slot, W, H, faint);
        gfx::textCentered(b, x + slot * 0.5f, sy + slot + 7.0f * k, 1.8f * k,
                          std::to_string(i + 1), white, W, H);
    }

    char health[48];
    std::snprintf(health, sizeof(health), "HEALTH: %d", (int)std::round(gGame.health));
    gfx::text(b, margin, H - 54.0f * k, small,
              health, gGame.health < 35.0f ? warning : white, W, H);
    bool underwaterHud = gWorld.waterAt(eye.x, eye.z) && eye.y < gWorld.waterLevel;
    if (underwaterHud || gOxygen < 99.9f) {
        float airX = margin;
        float airY = H - 88.0f * k;
        float airW = 150.0f * k;
        gfx::text(b, airX, airY - 22.0f * k, small, "AIR", {0.48f, 0.82f, 0.92f, 0.96f}, W, H);
        gfx::solidRect(b, airX, airY, airW, 5.0f * k, W, H, {0.14f, 0.20f, 0.22f, 0.92f});
        glm::vec4 airColor = gOxygen < 25.0f ? warning : glm::vec4(0.36f, 0.78f, 0.90f, 0.96f);
        gfx::solidRect(b, airX, airY, airW * (gOxygen / 100.0f), 5.0f * k, W, H, airColor);
    }
    char perf[48];
    std::snprintf(perf, sizeof(perf), "FPS: %.0f", gFps);
    gfx::text(b, W - margin - font::textWidth(perf, small), H - 54.0f * k,
              small, perf, white, W, H);

    if (gGame.toastTimer > 0.0f && !gGame.toast.empty()) {
        const float alpha = std::min(1.0f, gGame.toastTimer * 1.6f);
        gfx::textCentered(b, W * 0.5f, H * 0.70f, 3.0f * k, gGame.toast,
                          glm::vec4(0.94f, 0.84f, 0.60f, alpha), W, H);
    }
    if (gGame.hurtFlash > 0.01f)
        gfx::solidRect(b, 0, 0, W, H, W, H, {0.55f, 0.02f, 0.02f, gGame.hurtFlash * 0.22f});
    if (gWet > 0.01f)
        gfx::solidRect(b, 0, 0, W, H, W, H, {0.10f, 0.22f, 0.30f, gWet * 0.08f});
    (void)eye;
}

static void buildDynamicBoxes() {
    gDynamic.clear();
    auto push = [](glm::vec3 pos, glm::vec3 scale, glm::vec3 color, int mat,
                   float rough, float metal, float emissive) {
        Box box;
        box.pos = pos; box.scale = scale; box.color = color; box.mat = mat;
        box.uv = 1.6f; box.rough = rough; box.metal = metal; box.emissive = emissive;
        box.collide = false;
        gDynamic.push_back(box);
    };

    float open = gGame.exitOpen;
    glm::vec3 dp = gWorld.doorPos;
    float dw = gWorld.doorWidth, dh = gWorld.doorHeight;
    glm::vec3 panelCol(0.80f, 0.82f, 0.83f);
    glm::vec3 lamp = gGame.exitUnlocked() ? glm::vec3(0.35f, 1.0f, 0.45f) : glm::vec3(1.0f, 0.18f, 0.12f);
    if (gWorld.doorAxis < 0.5f) {
        push({dp.x, dh * 0.5f, dp.z - dw * 0.25f - open * 1.45f}, {0.13f, dh, dw * 0.47f}, panelCol, tex::METAL, 0.35f, 0.55f, 0.0f);
        push({dp.x, dh * 0.5f, dp.z + dw * 0.25f + open * 1.45f}, {0.13f, dh, dw * 0.47f}, panelCol, tex::METAL, 0.35f, 0.55f, 0.0f);
        push({dp.x - 0.09f, dh - 0.30f, dp.z}, {0.08f, 0.09f, 0.12f}, lamp, tex::METAL, 0.4f, 0.2f, 1.1f);
    } else {
        push({dp.x - dw * 0.25f - open * 1.6f, dh * 0.5f, dp.z}, {dw * 0.47f, dh, 0.13f}, panelCol, tex::METAL, 0.35f, 0.55f, 0.0f);
        push({dp.x + dw * 0.25f + open * 1.6f, dh * 0.5f, dp.z}, {dw * 0.47f, dh, 0.13f}, panelCol, tex::METAL, 0.35f, 0.55f, 0.0f);
        push({dp.x, dh - 0.30f, dp.z - 0.09f}, {0.12f, 0.09f, 0.08f}, lamp, tex::METAL, 0.4f, 0.2f, 1.1f);
    }

    auto pushPart = [](glm::vec3 pos, glm::vec3 scale, glm::vec3 color, int mat,
                       float rough, float metal, float emissive, float rotY) {
        Box b;
        b.pos = pos; b.scale = scale; b.color = color; b.mat = mat;
        b.uv = 1.6f; b.rough = rough; b.metal = metal; b.emissive = emissive;
        b.collide = false; b.rotY = rotY;
        gDynamic.push_back(b);
    };

    if (!gGame.won) {
        for (size_t i = 0; i < gGame.partPos.size(); ++i) {
            if (gGame.partTaken[i]) continue;
            glm::vec3 base = gGame.partPos[i] + glm::vec3(0.0f, 0.16f + std::sin(gTime * 1.9f + i) * 0.06f, 0.0f);
            float rot = gTime * 1.4f + i;
            pushPart(base, {0.085f, 0.26f, 0.085f}, {0.30f, 0.27f, 0.20f}, tex::METAL, 0.35f, 0.55f, 0.0f, rot);
            pushPart(base + glm::vec3(0.0f, 0.145f, 0.0f), {0.11f, 0.035f, 0.11f}, {0.92f, 0.76f, 0.40f}, tex::METAL, 0.22f, 0.85f, 0.0f, rot);
            pushPart(base - glm::vec3(0.0f, 0.145f, 0.0f), {0.11f, 0.035f, 0.11f}, {0.92f, 0.76f, 0.40f}, tex::METAL, 0.22f, 0.85f, 0.0f, rot);
            pushPart(base, {0.095f, 0.055f, 0.095f}, {1.0f, 0.72f, 0.28f}, tex::METAL, 0.20f, 0.20f, 1.15f, rot);
        }
        for (size_t i = 0; i < gGame.batteryPos.size(); ++i) {
            if (gGame.batteryTaken[i]) continue;
            glm::vec3 base = gGame.batteryPos[i] + glm::vec3(0.0f, 0.14f + std::sin(gTime * 1.9f + i + 2.0f) * 0.05f, 0.0f);
            float rot = -gTime * 1.2f + i;
            pushPart(base, {0.12f, 0.22f, 0.12f}, {0.16f, 0.32f, 0.52f}, tex::METAL, 0.30f, 0.45f, 0.10f, rot);
            pushPart(base + glm::vec3(0.0f, 0.13f, 0.0f), {0.05f, 0.04f, 0.05f}, {0.82f, 0.82f, 0.76f}, tex::METAL, 0.18f, 0.90f, 0.0f, rot);
            pushPart(base, {0.125f, 0.04f, 0.125f}, {0.35f, 0.75f, 1.0f}, tex::METAL, 0.20f, 0.20f, 0.85f, rot);
        }
    }
}

// ---------------------------------------------------------------- monsters --
static void updateRigs(float dt) {
    if (gRigs.size() != gGame.entities.size()) {
        gRigs.clear();
        gRigs.resize(gGame.entities.size());
        for (size_t i = 0; i < gGame.entities.size(); ++i) gRigs[i].build(gGame.entities[i].kind);
    }
    for (size_t i = 0; i < gGame.entities.size(); ++i) {
        const Entity& e = gGame.entities[i];
        gRigs[i].update(dt, e.pos, e.yaw, gEye, e.frozen > 0.5f, e.attack > 0.4f,
                        e.scream > 0.4f, e.speedNow);
    }
}

static void drawMonsterShadows(const glm::mat4& lightSpace) {
    if (gRigs.empty() || gMenu.screen != SCR_PLAY) return;
    glUseProgram(gProg[P_MSHADOW]);
    glUniformMatrix4fv(U(P_MSHADOW, "uLightSpace"), 1, GL_FALSE, glm::value_ptr(lightSpace));
    for (const auto& rig : gRigs) {
        glm::mat4 model = rig.model();
        glUniformMatrix4fv(U(P_MSHADOW, "uModel"), 1, GL_FALSE, glm::value_ptr(model));
        glUniformMatrix4fv(U(P_MSHADOW, "uPart[0]"), monsters::MAX_NODES, GL_FALSE,
                           glm::value_ptr(rig.part[0]));
        glBindVertexArray(gMonsters.mesh[rig.kind].vao);
        glDrawArrays(GL_TRIANGLES, 0, gMonsters.mesh[rig.kind].count);
    }
    glBindVertexArray(0);
}

static void drawViewmodel(const glm::mat4& view, const glm::mat4& proj,
                          const glm::vec3& eye, const glm::vec3& front,
                          const glm::vec3& right, const glm::vec3& up, float time) {
    if (gMenu.screen != SCR_PLAY || gViewmodelMesh.count == 0) return;
    float swayAmp = gSettings.sway / 100.0f;
    float bobAmp = gSettings.bob / 100.0f;
    float swayX = std::sin(gBob) * 0.012f * swayAmp + gVelX * 0.004f;
    float swayY = std::sin(gBob * 2.0f) * 0.010f * bobAmp + std::fabs(gVelZ) * 0.002f;
    float swayRoll = std::sin(gBob * 0.5f) * 0.025f * swayAmp;
    float breathe = std::sin(time * 1.4f) * 0.004f * (gSettings.breath / 100.0f);
    glm::mat4 local = glm::rotate(glm::mat4(1.0f), swayRoll, glm::vec3(0.0f, 0.0f, 1.0f));
    local = glm::rotate(local, 0.05f + swayY, glm::vec3(1.0f, 0.0f, 0.0f));
    local = glm::rotate(local, -0.10f + swayX, glm::vec3(0.0f, 1.0f, 0.0f));
    local = glm::scale(local, glm::vec3(0.50f));
    glm::mat4 basis(1.0f);
    basis[0] = glm::vec4(right, 0.0f);
    basis[1] = glm::vec4(up, 0.0f);
    basis[2] = glm::vec4(-front, 0.0f);
    basis[3] = glm::vec4(eye + front * 0.62f + right * 0.34f - up * (0.32f + breathe), 1.0f);
    glm::mat4 model = basis * local;
    glUseProgram(gProg[P_VIEWMODEL]);
    glUniformMatrix4fv(U(P_VIEWMODEL, "uModel"), 1, GL_FALSE, glm::value_ptr(model));
    glUniformMatrix4fv(U(P_VIEWMODEL, "uView"), 1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(U(P_VIEWMODEL, "uProjection"), 1, GL_FALSE, glm::value_ptr(proj));
    glUniform3fv(U(P_VIEWMODEL, "uViewPos"), 1, glm::value_ptr(eye));
    glm::vec3 lightDir = glm::normalize(front * 0.4f + up * 0.8f + right * 0.2f);
    glUniform3fv(U(P_VIEWMODEL, "uLightDir"), 1, glm::value_ptr(lightDir));
    glUniform3f(U(P_VIEWMODEL, "uTint"), 0.16f, 0.17f, 0.18f);
    glUniform1f(U(P_VIEWMODEL, "uPower"), gFlashPower);
    glUniform1f(U(P_VIEWMODEL, "uTime"), time);
    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);
    glBindVertexArray(gViewmodelMesh.vao);
    glDrawArrays(GL_TRIANGLES, 0, gViewmodelMesh.count);
    glBindVertexArray(0);
    glDepthMask(GL_TRUE);
    glEnable(GL_DEPTH_TEST);
}

static void drawMonsters(const glm::mat4& view, const glm::mat4& proj, const glm::mat4& lightSpace,
                         const glm::vec3& eye, const glm::vec3& front, float clipY,
                         const glm::vec3& fogColor, float fogDensity,
                         const glm::vec3* lampPos, const glm::vec3* lampCol, const float* lampPower,
                         int lampCount) {
    if (gRigs.empty() || gMenu.screen != SCR_PLAY) return;
    glUseProgram(gProg[P_MONSTER]);
    glUniformMatrix4fv(U(P_MONSTER, "uView"), 1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(U(P_MONSTER, "uProjection"), 1, GL_FALSE, glm::value_ptr(proj));
    glUniformMatrix4fv(U(P_MONSTER, "uLightSpace"), 1, GL_FALSE, glm::value_ptr(lightSpace));
    glUniform3fv(U(P_MONSTER, "uViewPos"), 1, glm::value_ptr(eye));
    glUniform3fv(U(P_MONSTER, "uCameraDir"), 1, glm::value_ptr(front));
    glUniform1f(U(P_MONSTER, "uFlashlightOn"), gFlashPower);
    glUniform1f(U(P_MONSTER, "uClipY"), clipY);
    glUniform3fv(U(P_MONSTER, "uFogColor"), 1, glm::value_ptr(fogColor));
    glUniform1f(U(P_MONSTER, "uFogDensity"), fogDensity);
    glm::vec3 amb = ambientFor(eye);
    glUniform3fv(U(P_MONSTER, "uAmbient"), 1, glm::value_ptr(amb));
    glUniform1i(U(P_MONSTER, "uLampCount"), lampCount);
    if (lampCount > 0) {
        glUniform3fv(U(P_MONSTER, "uLampPos[0]"), lampCount, glm::value_ptr(lampPos[0]));
        glUniform3fv(U(P_MONSTER, "uLampColor[0]"), lampCount, glm::value_ptr(lampCol[0]));
        glUniform1fv(U(P_MONSTER, "uLampPower[0]"), lampCount, lampPower);
    }
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, gMonsters.skin);
    glUniform1i(U(P_MONSTER, "uSkin"), 0);
    glUniform1f(U(P_MONSTER, "uShadowOn"), gShadowOn ? 1.0f : 0.0f);
    glUniform1f(U(P_MONSTER, "uTime"), gTime);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, gShadow.depth);
    glUniform1i(U(P_MONSTER, "uShadowMap"), 1);
    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D, gMonsters.wailerFace);
    glUniform1i(U(P_MONSTER, "uFace"), 2);

    for (const auto& rig : gRigs) {
        glm::mat4 model = rig.model();
        glUniformMatrix4fv(U(P_MONSTER, "uModel"), 1, GL_FALSE, glm::value_ptr(model));
        glUniformMatrix4fv(U(P_MONSTER, "uPart[0]"), monsters::MAX_NODES, GL_FALSE,
                           glm::value_ptr(rig.part[0]));
        glm::vec3 tint = rig.kind == 0 ? glm::vec3(0.96f, 0.96f, 0.96f) : glm::vec3(0.48f, 0.42f, 0.38f);
        glm::vec3 eyeCol = rig.kind == 0 ? glm::vec3(1.0f, 0.20f, 0.10f) : glm::vec3(1.0f, 0.34f, 0.08f);
        glUniform3fv(U(P_MONSTER, "uTint"), 1, glm::value_ptr(tint));
        glUniform3fv(U(P_MONSTER, "uEyeColor"), 1, glm::value_ptr(eyeCol));
        glUniform1f(U(P_MONSTER, "uFaceEnabled"),
                    rig.kind == 0 && gMonsters.wailerFace ? 1.0f : 0.0f);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, rig.kind == 0 ? gMonsters.skin : gMonsters.houndSkin);
        glBindVertexArray(gMonsters.mesh[rig.kind].vao);
        glDrawArrays(GL_TRIANGLES, 0, gMonsters.mesh[rig.kind].count);
    }
    glBindVertexArray(0);
}

// ------------------------------------------------------------------ camera --
static glm::vec3 frontFrom(float yawDeg, float pitchDeg) {
    float cy = std::cos(glm::radians(yawDeg));
    float sy = std::sin(glm::radians(yawDeg));
    float cp = std::cos(glm::radians(pitchDeg));
    float sp = std::sin(glm::radians(pitchDeg));
    return glm::normalize(glm::vec3(cy * cp, sp, sy * cp));
}

static bool boxBlocks(const Box& b, float x, float z, float feet, float height) {
    if (!b.collide || b.water) return false;
    float top = b.pos.y + b.scale.y * 0.5f;
    float bottom = b.pos.y - b.scale.y * 0.5f;
    if (top < feet + 0.54f) return false;
    if (bottom > feet + height) return false;

    float dx = x - b.pos.x;
    float dz = z - b.pos.z;
    float c = std::cos(b.rotY);
    float s = std::sin(b.rotY);
    float localX = c * dx - s * dz;
    float localZ = s * dx + c * dz;
    float hx = std::max(0.0f, b.scale.x * 0.5f);
    float hz = std::max(0.0f, b.scale.z * 0.5f);
    float nearestX = std::clamp(localX, -hx, hx);
    float nearestZ = std::clamp(localZ, -hz, hz);
    float qx = localX - nearestX;
    float qz = localZ - nearestZ;
    constexpr float PLAYER_RADIUS = 0.34f;
    return qx * qx + qz * qz < PLAYER_RADIUS * PLAYER_RADIUS;
}

static void rebuildAssetCollision() {
    gAssetCollisionBoxes.clear();
    if (!gAssetScene.loaded) return;
    gAssetCollisionBoxes.reserve(gAssetScene.primitives.size() / 2);
    size_t taggedPrimitives = 0;
    size_t rejectedBounds = 0;
    for (const auto& primitive : gAssetScene.primitives) {
        if (!primitive.collidable) continue;
        ++taggedPrimitives;
        glm::mat4 transform = gAssetScene.rootTransform;
        glm::vec3 lo(std::numeric_limits<float>::max());
        glm::vec3 hi(std::numeric_limits<float>::lowest());
        for (int mask = 0; mask < 8; ++mask) {
            glm::vec3 corner(
                (mask & 1) ? primitive.boundsMax.x : primitive.boundsMin.x,
                (mask & 2) ? primitive.boundsMax.y : primitive.boundsMin.y,
                (mask & 4) ? primitive.boundsMax.z : primitive.boundsMin.z);
            glm::vec3 world = glm::vec3(transform * glm::vec4(corner, 1.0f));
            lo = glm::min(lo, world);
            hi = glm::max(hi, world);
        }
        glm::vec3 extent = hi - lo;
        if (extent.y < 0.55f || extent.x < 0.025f || extent.z < 0.025f) {
            ++rejectedBounds;
            continue;
        }
        Box collider;
        collider.pos = (lo + hi) * 0.5f;
        collider.scale = extent;
        collider.collide = true;
        collider.water = false;
        gAssetCollisionBoxes.push_back(collider);
    }
    std::printf("[assets] collision candidates=%zu rejected=%zu proxies=%zu\n",
                taggedPrimitives, rejectedBounds, gAssetCollisionBoxes.size());
}

static bool cylinderBlocks(const Cylinder& cylinder, float x, float z, float feet, float height) {
    if (!cylinder.collide) return false;
    glm::mat4 rotation(1.0f);
    rotation = glm::rotate(rotation, cylinder.rotation.y, glm::vec3(0.0f, 1.0f, 0.0f));
    rotation = glm::rotate(rotation, cylinder.rotation.x, glm::vec3(1.0f, 0.0f, 0.0f));
    rotation = glm::rotate(rotation, cylinder.rotation.z, glm::vec3(0.0f, 0.0f, 1.0f));
    glm::vec3 half = glm::abs(glm::vec3(rotation[0])) * (cylinder.scale.x * 0.5f) +
                     glm::abs(glm::vec3(rotation[1])) * (cylinder.scale.y * 0.5f) +
                     glm::abs(glm::vec3(rotation[2])) * (cylinder.scale.z * 0.5f);
    if (cylinder.pos.y + half.y < feet + 0.58f) return false;
    if (cylinder.pos.y - half.y > feet + height) return false;
    float radius = std::max(half.x, half.z) + 0.30f;
    float dx = x - cylinder.pos.x;
    float dz = z - cylinder.pos.z;
    return dx * dx + dz * dz < radius * radius;
}

static void drawWorldBoxInstances(int program, const std::vector<Box>& boxes, bool shadowPass) {
    gBoxInstances.clear();
    for (const auto& b : boxes) {
        if (b.water || (shadowPass && b.emissive > 0.0f) || !boxInRenderFrustum(b)) continue;
        glm::mat4 model = glm::translate(glm::mat4(1.0f), b.pos);
        if (b.rotY != 0.0f) model = glm::rotate(model, b.rotY, glm::vec3(0.0f, 1.0f, 0.0f));
        model = glm::scale(model, b.scale);
        BoxInstance instance;
        instance.model = model;
        instance.color = glm::vec4(b.color, 1.0f);
        instance.material = glm::vec4((float)b.mat, b.uv, b.rough, b.metal);
        instance.extra = glm::vec4(b.emissive, 0.0f, 0.0f, 0.0f);
        gBoxInstances.push_back(instance);
    }
    if (gBoxInstances.empty()) return;
    glBindBuffer(GL_ARRAY_BUFFER, gInstanceVBO);
    glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(gBoxInstances.size() * sizeof(BoxInstance)),
                 gBoxInstances.data(), GL_STREAM_DRAW);
    glUniform1f(U(program, "uInstanced"), 1.0f);
    glBindVertexArray(gCubeVAO);
    glDrawArraysInstanced(GL_TRIANGLES, 0, 36, (GLsizei)gBoxInstances.size());
    glUniform1f(U(program, "uInstanced"), 0.0f);
}

static bool blockedAt(float x, float z, float feet, float height = 1.78f) {
    if (gAssetScene.loaded) {
        for (const auto& b : gAssetCollisionBoxes) {
            if (boxBlocks(b, x, z, feet, height)) return true;
        }
        for (const auto& b : gWorld.blockers) {
            if (boxBlocks(b, x, z, feet, height)) return true;
        }
    } else {
        for (const auto& b : gWorld.boxes) {
            if (boxBlocks(b, x, z, feet, height)) return true;
        }
        for (const auto& b : gWorld.blockers) {
            if (boxBlocks(b, x, z, feet, height)) return true;
        }
        for (const auto& cylinder : gWorld.cylinders) {
            if (cylinderBlocks(cylinder, x, z, feet, height)) return true;
        }
    }
    for (const auto& b : gDynamic) {
        if (boxBlocks(b, x, z, feet, height)) return true;
    }
    return boxBlocks(gDoorBox, x, z, feet, height);
}

// ------------------------------------------------------------------ render --
static glm::vec3 ambientFor(const glm::vec3& eye) {
    if (gWorld.map == MAP_NEIGHBORHOOD) {
        float wetStreet = std::clamp((std::fabs(eye.x) - 3.5f) * 0.06f, 0.0f, 0.12f);
        return glm::vec3(0.22f, 0.255f, 0.34f) + glm::vec3(wetStreet * 0.28f, wetStreet * 0.42f, wetStreet * 0.55f);
    }
    if (gWorld.map == MAP_POOL) {
        if (gWorld.waterAt(eye.x, eye.z) && eye.y < gWorld.waterLevel)
            return glm::vec3(0.025f, 0.052f, 0.050f);
        return glm::vec3(0.078f, 0.071f, 0.047f);
    }
    if (eye.x < -24.0f) return glm::vec3(0.074f, 0.074f, 0.058f);
    return glm::vec3(0.105f, 0.095f, 0.066f);
}

static void renderFrame(glm::vec3 eye, glm::vec3 front, float roll, float time) {
    bool poolZone = gWorld.inPool(eye.x);
    bool underwater = gWorld.waterAt(eye.x, eye.z) && eye.y < gWorld.waterLevel;
    glm::vec3 fogColor = gWorld.fogColorAt(eye.x);
    float fogDensity = gWorld.fogDensityAt(eye.x);
    if (gWorld.map == MAP_BACKROOMS && eye.x < -24.0f) {
        fogColor = glm::vec3(0.27f, 0.27f, 0.22f);
        fogDensity = 0.037f;
    }
    if (underwater) {
        fogColor = glm::vec3(0.018f, 0.105f, 0.145f);
        fogDensity = 0.092f;
    }
    float fogDrift = 0.5f + 0.5f * std::sin(time * 0.19f + eye.x * 0.027f + eye.z * 0.013f);
    fogDensity *= 0.96f + fogDrift * 0.08f;

    float aspect = (float)gScene.w / (float)std::max(gScene.h, 1);
    glm::mat4 proj = glm::perspective(glm::radians(gFov), aspect, 0.05f, gWorld.farPlane);
    glm::mat4 view = glm::lookAt(eye, eye + front, glm::vec3(0.0f, 1.0f, 0.0f));
    view = glm::rotate(view, glm::radians(roll), glm::vec3(0.0f, 0.0f, 1.0f));

    // Flashlight shadow camera covers the whole beam.
    glm::vec3 lightEye = eye + front * 0.08f + glm::vec3(0.0f, -0.05f, 0.0f);
    glm::mat4 lightProj = glm::perspective(glm::radians(92.0f), 1.0f, 0.05f, 38.0f);
    glm::mat4 lightView = glm::lookAt(lightEye, lightEye + front, glm::vec3(0.0f, 1.0f, 0.0f));
    glm::mat4 lightSpace = lightProj * lightView;

    struct Close { float d2; int index; };
    struct Extra { glm::vec3 pos, color; float power; };
    Extra extra[3]{};
    int extraCount = 0;
    if (gMenu.screen == SCR_PLAY && !gGame.dead) {
        for (const auto& e : gGame.entities) {
            if (extraCount >= 3) break;
            float d = glm::length(e.pos - eye);
            if (d >= 15.0f) continue;
            float fade = std::clamp((15.0f - d) / 6.0f, 0.0f, 1.0f);
            glm::vec3 glow = e.kind == 0 ? glm::vec3(1.0f, 0.16f, 0.10f) : glm::vec3(1.0f, 0.44f, 0.13f);
            float h = e.kind == 0 ? 1.95f : 1.45f;
            extra[extraCount++] = {e.pos + glm::vec3(0.0f, h, 0.0f), glow,
                                   (e.kind == 0 ? 0.34f : 0.28f) * fade};
        }
    }

    // Keep only the nearest lights in a fixed-size buffer; this avoids a heap
    // allocation and a full sort on every rendered frame.
    Close close[12]{};
    int lampTarget = std::max(0, std::min(gLampBudget, 12) - extraCount);
    int lampCount = 0;
    for (int i = 0; i < (int)gWorld.lamps.size() && lampTarget > 0; ++i) {
        float d2 = glm::dot(gWorld.lamps[i].pos - eye, gWorld.lamps[i].pos - eye);
        if (lampCount >= lampTarget && d2 >= close[lampCount - 1].d2) continue;
        int pos = std::min(lampCount, lampTarget - 1);
        if (lampCount < lampTarget) ++lampCount;
        while (pos > 0 && close[pos - 1].d2 > d2) {
            if (pos < lampTarget) close[pos] = close[pos - 1];
            --pos;
        }
        close[pos] = {d2, i};
    }
    glm::vec3 lampPos[12]{}, lampCol[12]{};
    float lampPower[12]{};
    for (int i = 0; i < lampCount; ++i) {
        const Lamp& l = gWorld.lamps[close[i].index];
        float power = l.power;
        if (l.flicker) {
            float t = time + l.seed;
            if (gSettings.reduceFlicker) {
                power *= 0.96f + 0.04f * std::sin(t * 9.0f);
            } else {
                float s = std::sin(t * 2.3f) * std::sin(t * 7.9f + 1.7f);
                if (s > 0.86f) power *= 0.22f;
                power *= 0.972f + 0.028f * std::sin(t * 33.0f);
            }
        }
        float ld = std::sqrt(close[i].d2);
        lampPos[i] = l.pos;
        lampCol[i] = l.color;
        lampPower[i] = power * std::clamp((34.0f - ld) / 8.0f, 0.0f, 1.0f);
    }
    for (int i = 0; i < extraCount; ++i) {
        lampPos[lampCount] = extra[i].pos;
        lampCol[lampCount] = extra[i].color;
        lampPower[lampCount] = extra[i].power;
        ++lampCount;
    }

    // ---- shadow pass ------------------------------------------------------
    if (gShadowOn && gFlashPower > 0.12f) {
        setRenderFrustum(lightSpace);
        glBindFramebuffer(GL_FRAMEBUFFER, gShadow.fbo);
        glViewport(0, 0, gShadow.w, gShadow.h);
        glClear(GL_DEPTH_BUFFER_BIT);
        glDisable(GL_BLEND);
        glEnable(GL_DEPTH_TEST);
        glDepthMask(GL_TRUE);
        glUseProgram(gProg[P_SHADOW]);
        glUniformMatrix4fv(U(P_SHADOW, "uLightSpace"), 1, GL_FALSE, glm::value_ptr(lightSpace));
        glBindVertexArray(gCubeVAO);
        auto shadowBox = [&](const Box& b) {
            if (b.water || b.emissive > 0.0f || !boxInRenderFrustum(b)) return;
            glm::mat4 model = glm::translate(glm::mat4(1.0f), b.pos);
            if (b.rotY != 0.0f) model = glm::rotate(model, b.rotY, glm::vec3(0.0f, 1.0f, 0.0f));
            model = glm::scale(model, b.scale);
            glUniformMatrix4fv(U(P_SHADOW, "uModel"), 1, GL_FALSE, glm::value_ptr(model));
            glDrawArrays(GL_TRIANGLES, 0, 36);
        };
        if (gAssetScene.loaded) drawAssetShadows(lightSpace);
        else drawWorldBoxInstances(P_SHADOW, gWorld.boxes, true);
        for (const auto& b : gDynamic) shadowBox(b);
        auto shadowCylinder = [&](const Cylinder& cylinder) {
            if (cylinder.emissive > 0.0f || !sphereInRenderFrustum(cylinder.pos, glm::length(cylinder.scale) * 0.5f)) return;
            glm::mat4 model = cylinderModel(cylinder);
            glUniformMatrix4fv(U(P_SHADOW, "uModel"), 1, GL_FALSE, glm::value_ptr(model));
            glBindVertexArray(gCylinderVAO);
            glDrawArrays(GL_TRIANGLES, 0, gCylinderVertexCount);
        };
        if (!gAssetScene.loaded) for (const auto& cylinder : gWorld.cylinders) shadowCylinder(cylinder);
        auto shadowSphere = [&](const Sphere& sphere) {
            if (sphere.emissive > 0.0f || !sphereInRenderFrustum(sphere.pos, glm::length(sphere.scale) * 0.5f)) return;
            glm::mat4 model = sphereModel(sphere);
            glUniformMatrix4fv(U(P_SHADOW, "uModel"), 1, GL_FALSE, glm::value_ptr(model));
            glBindVertexArray(gSphereVAO);
            glDrawArrays(GL_TRIANGLES, 0, gSphereVertexCount);
        };
        if (!gAssetScene.loaded) for (const auto& sphere : gWorld.spheres) shadowSphere(sphere);
        drawMonsterShadows(lightSpace);
    }

    auto drawBox = [&](const Box& b) {
        if (!boxInRenderFrustum(b)) return;
        glm::mat4 model = glm::translate(glm::mat4(1.0f), b.pos);
        if (b.rotY != 0.0f) model = glm::rotate(model, b.rotY, glm::vec3(0.0f, 1.0f, 0.0f));
        model = glm::scale(model, b.scale);
        glUniformMatrix4fv(U(P_SCENE, "uModel"), 1, GL_FALSE, glm::value_ptr(model));
        glUniform3fv(U(P_SCENE, "uObjectColor"), 1, glm::value_ptr(b.color));
        glUniform1i(U(P_SCENE, "uLayer"), b.mat);
        glUniform1f(U(P_SCENE, "uUVScale"), b.uv);
        glUniform1f(U(P_SCENE, "uRoughness"), b.rough);
        glUniform1f(U(P_SCENE, "uMetal"), b.metal);
        glUniform1f(U(P_SCENE, "uEmissive"), b.emissive);
        glDrawArrays(GL_TRIANGLES, 0, 36);
    };

    auto drawCylinder = [&](const Cylinder& cylinder) {
        if (!sphereInRenderFrustum(cylinder.pos, glm::length(cylinder.scale) * 0.5f)) return;
        glm::mat4 model = cylinderModel(cylinder);
        glUniformMatrix4fv(U(P_SCENE, "uModel"), 1, GL_FALSE, glm::value_ptr(model));
        glUniform3fv(U(P_SCENE, "uObjectColor"), 1, glm::value_ptr(cylinder.color));
        glUniform1i(U(P_SCENE, "uLayer"), cylinder.mat);
        glUniform1f(U(P_SCENE, "uUVScale"), cylinder.uv);
        glUniform1f(U(P_SCENE, "uRoughness"), cylinder.rough);
        glUniform1f(U(P_SCENE, "uMetal"), cylinder.metal);
        glUniform1f(U(P_SCENE, "uEmissive"), cylinder.emissive);
        glBindVertexArray(gCylinderVAO);
        glDrawArrays(GL_TRIANGLES, 0, gCylinderVertexCount);
    };

    auto drawSphere = [&](const Sphere& sphere) {
        if (!sphereInRenderFrustum(sphere.pos, glm::length(sphere.scale) * 0.5f)) return;
        glm::mat4 model = sphereModel(sphere);
        glUniformMatrix4fv(U(P_SCENE, "uModel"), 1, GL_FALSE, glm::value_ptr(model));
        glUniform3fv(U(P_SCENE, "uObjectColor"), 1, glm::value_ptr(sphere.color));
        glUniform1i(U(P_SCENE, "uLayer"), sphere.mat);
        glUniform1f(U(P_SCENE, "uUVScale"), sphere.uv);
        glUniform1f(U(P_SCENE, "uRoughness"), sphere.rough);
        glUniform1f(U(P_SCENE, "uMetal"), sphere.metal);
        glUniform1f(U(P_SCENE, "uEmissive"), sphere.emissive);
        glBindVertexArray(gSphereVAO);
        glDrawArrays(GL_TRIANGLES, 0, gSphereVertexCount);
    };

    // ---- water reflection pass -------------------------------------------
    const float kWaterY = gWorld.waterLevel;
    bool haveRefl = false;
    if (gReflectOn && gWorld.hasWater && poolZone && gRefl.fbo != 0) {
        glm::mat4 mirror(1.0f);
        mirror[1][1] = -1.0f;
        mirror[3][1] = 2.0f * kWaterY;
        glm::mat4 reflView = view * mirror;
        setRenderFrustum(proj * reflView);

        glBindFramebuffer(GL_FRAMEBUFFER, gRefl.fbo);
        glViewport(0, 0, gRefl.w, gRefl.h);
        glClearColor(fogColor.r, fogColor.g, fogColor.b, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glEnable(GL_DEPTH_TEST);
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
        glFrontFace(GL_CW);   // the mirror inverts the winding

        glUseProgram(gProg[P_SCENE]);
        glUniformMatrix4fv(U(P_SCENE, "uView"), 1, GL_FALSE, glm::value_ptr(reflView));
        glUniformMatrix4fv(U(P_SCENE, "uProjection"), 1, GL_FALSE, glm::value_ptr(proj));
        glUniformMatrix4fv(U(P_SCENE, "uLightSpace"), 1, GL_FALSE, glm::value_ptr(lightSpace));
        glUniform3fv(U(P_SCENE, "uViewPos"), 1, glm::value_ptr(eye));
        glUniform3fv(U(P_SCENE, "uCameraDir"), 1, glm::value_ptr(front));
        glUniform1f(U(P_SCENE, "uTime"), time);
        glUniform1f(U(P_SCENE, "uFlashlightOn"), gFlashPower);
        glUniform1f(U(P_SCENE, "uShadowOn"), gShadowOn ? 1.0f : 0.0f);
        glUniform1f(U(P_SCENE, "uWaterLevel"), kWaterY);
        glUniform1f(U(P_SCENE, "uPoolZone"), 1.0f);
        glUniform4fv(U(P_SCENE, "uWaterBounds"), 1, glm::value_ptr(gWorld.waterBounds));
        glUniform3fv(U(P_SCENE, "uFogColor"), 1, glm::value_ptr(fogColor));
        glUniform1f(U(P_SCENE, "uFogDensity"), fogDensity);
        glm::vec3 amb = ambientFor(eye);
        glUniform3fv(U(P_SCENE, "uAmbient"), 1, glm::value_ptr(amb));
        glUniform1i(U(P_SCENE, "uLampCount"), lampCount);
        if (lampCount > 0) {
            glUniform3fv(U(P_SCENE, "uLampPos[0]"), lampCount, glm::value_ptr(lampPos[0]));
            glUniform3fv(U(P_SCENE, "uLampColor[0]"), lampCount, glm::value_ptr(lampCol[0]));
            glUniform1fv(U(P_SCENE, "uLampPower[0]"), lampCount, lampPower);
        }
        glUniform1f(U(P_SCENE, "uWater"), 0.0f);
        glUniform2f(U(P_SCENE, "uPlayerPos"), eye.x, eye.z);
        glUniform1f(U(P_SCENE, "uPlayerSpeed"), gPlayerSpeed);
        glUniform1f(U(P_SCENE, "uClipY"), kWaterY - 0.02f);
        glUniform1f(U(P_SCENE, "uHasRefl"), 0.0f);
        glUniform2f(U(P_SCENE, "uScreenSize"), (float)gRefl.w, (float)gRefl.h);

        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D_ARRAY, gTextures.albedo);
        glUniform1i(U(P_SCENE, "uAlbedo"), 0);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D_ARRAY, gTextures.normal);
        glUniform1i(U(P_SCENE, "uNormalTex"), 1);
        glActiveTexture(GL_TEXTURE2);
        glBindTexture(GL_TEXTURE_2D, gShadow.depth);
        glUniform1i(U(P_SCENE, "uShadowMap"), 2);

        if (gAssetScene.loaded) {
            for (const auto& b : gDynamic) drawBox(b);
            drawAssetScene(reflView, proj, lightSpace, eye, front, fogColor, fogDensity,
                           amb, lampPos, lampCol, lampPower, lampCount, kWaterY - 0.02f);
        } else {
            drawWorldBoxInstances(P_SCENE, gWorld.boxes, false);
            for (const auto& b : gDynamic) drawBox(b);
            for (const auto& cylinder : gWorld.cylinders) drawCylinder(cylinder);
            for (const auto& sphere : gWorld.spheres) drawSphere(sphere);
        }
        drawMonsters(reflView, proj, lightSpace, eye, front, kWaterY - 0.02f, fogColor, fogDensity,
                     lampPos, lampCol, lampPower, lampCount);

        glFrontFace(GL_CCW);
        haveRefl = true;
    }

    // ---- scene pass -------------------------------------------------------
    setRenderFrustum(proj * view);
    glBindFramebuffer(GL_FRAMEBUFFER, gScene.fbo);
    glViewport(0, 0, gScene.w, gScene.h);
    glClearColor(fogColor.r, fogColor.g, fogColor.b, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);

    if (gWorld.map == MAP_NEIGHBORHOOD) {
        glDisable(GL_DEPTH_TEST);
        glDepthMask(GL_FALSE);
        glUseProgram(gProg[P_SKY]);
        glm::mat4 invVP = glm::inverse(proj * view);
        glUniformMatrix4fv(U(P_SKY, "uInvViewProj"), 1, GL_FALSE, glm::value_ptr(invVP));
        glUniform3fv(U(P_SKY, "uCamPos"), 1, glm::value_ptr(eye));
        glUniform3f(U(P_SKY, "uZenith"), 0.012f, 0.020f, 0.055f);
        glUniform3f(U(P_SKY, "uHorizon"), 0.055f, 0.085f, 0.145f);
        glUniform3f(U(P_SKY, "uGround"), 0.012f, 0.014f, 0.018f);
        glUniform1f(U(P_SKY, "uTime"), time);
        glBindVertexArray(gQuadVAO);
        glDrawArrays(GL_TRIANGLES, 0, 6);
        glDepthMask(GL_TRUE);
        glEnable(GL_DEPTH_TEST);
    }

    glUseProgram(gProg[P_SCENE]);
    glUniformMatrix4fv(U(P_SCENE, "uView"), 1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(U(P_SCENE, "uProjection"), 1, GL_FALSE, glm::value_ptr(proj));
    glUniformMatrix4fv(U(P_SCENE, "uLightSpace"), 1, GL_FALSE, glm::value_ptr(lightSpace));
    glUniform3fv(U(P_SCENE, "uViewPos"), 1, glm::value_ptr(eye));
    glUniform3fv(U(P_SCENE, "uCameraDir"), 1, glm::value_ptr(front));
    glUniform1f(U(P_SCENE, "uTime"), time);
    glUniform1f(U(P_SCENE, "uFlashlightOn"), gFlashPower);
    glUniform1f(U(P_SCENE, "uShadowOn"), gShadowOn ? 1.0f : 0.0f);
    glUniform1f(U(P_SCENE, "uWaterLevel"), gWorld.waterLevel);
    glUniform1f(U(P_SCENE, "uPoolZone"), poolZone ? 1.0f : 0.0f);
    glUniform4fv(U(P_SCENE, "uWaterBounds"), 1, glm::value_ptr(gWorld.waterBounds));
    glUniform3fv(U(P_SCENE, "uFogColor"), 1, glm::value_ptr(fogColor));
    glUniform1f(U(P_SCENE, "uFogDensity"), fogDensity);
    glm::vec3 amb = ambientFor(eye);
    glUniform3fv(U(P_SCENE, "uAmbient"), 1, glm::value_ptr(amb));
    glUniform1i(U(P_SCENE, "uLampCount"), lampCount);
    if (lampCount > 0) {
        glUniform3fv(U(P_SCENE, "uLampPos[0]"), lampCount, glm::value_ptr(lampPos[0]));
        glUniform3fv(U(P_SCENE, "uLampColor[0]"), lampCount, glm::value_ptr(lampCol[0]));
        glUniform1fv(U(P_SCENE, "uLampPower[0]"), lampCount, lampPower);
    }
    glUniform1f(U(P_SCENE, "uWater"), 0.0f);
    glUniform2f(U(P_SCENE, "uPlayerPos"), eye.x, eye.z);
    glUniform1f(U(P_SCENE, "uPlayerSpeed"), gPlayerSpeed);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D_ARRAY, gTextures.albedo);
    glUniform1i(U(P_SCENE, "uAlbedo"), 0);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D_ARRAY, gTextures.normal);
    glUniform1i(U(P_SCENE, "uNormalTex"), 1);
    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D, gShadow.depth);
    glUniform1i(U(P_SCENE, "uShadowMap"), 2);
    glActiveTexture(GL_TEXTURE3);
    glBindTexture(GL_TEXTURE_2D, haveRefl ? gRefl.color : 0);
    glUniform1i(U(P_SCENE, "uRefl"), 3);
    glUniform1f(U(P_SCENE, "uClipY"), -1000.0f);
    glUniform1f(U(P_SCENE, "uHasRefl"), haveRefl ? 1.0f : 0.0f);
    glUniform2f(U(P_SCENE, "uScreenSize"), (float)gScene.w, (float)gScene.h);

    if (gAssetScene.loaded) {
        for (const auto& b : gDynamic) drawBox(b);
        drawAssetScene(view, proj, lightSpace, eye, front, fogColor, fogDensity,
                       amb, lampPos, lampCol, lampPower, lampCount, -1000.0f);
    } else {
        drawWorldBoxInstances(P_SCENE, gWorld.boxes, false);
        for (const auto& b : gDynamic) drawBox(b);
        for (const auto& cylinder : gWorld.cylinders) drawCylinder(cylinder);
        for (const auto& sphere : gWorld.spheres) drawSphere(sphere);
    }

    drawMonsters(view, proj, lightSpace, eye, front, -1000.0f, fogColor, fogDensity,
                 lampPos, lampCol, lampPower, lampCount);

    // Transparent water last, with depth writes off. The monster pass changed
    // the active program and texture units, so restore the scene state first.
    glUseProgram(gProg[P_SCENE]);
    glBindVertexArray(gCubeVAO);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D_ARRAY, gTextures.albedo);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D_ARRAY, gTextures.normal);
    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D, gShadow.depth);
    glActiveTexture(GL_TEXTURE3);
    glBindTexture(GL_TEXTURE_2D, haveRefl ? gRefl.color : 0);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    if (!gAssetScene.loaded) {
        glUniform1f(U(P_SCENE, "uWater"), 1.0f);
        for (const auto& b : gWorld.boxes) {
            if (!b.water) continue;
            drawBox(b);
        }
    }
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);

    // ---- world sprites: graffiti, entities, pickup glow -------------------
    gTextWorld.clear();
    gGlowSprites.clear();
    {
        struct Graf { glm::vec3 origin; glm::vec3 right; float size; const char* text; };
        if (gWorld.map == MAP_BACKROOMS || gWorld.map == MAP_POOL) {
            static const Graf graffiti[] = {
                {{-16.0f, 1.28f, -14.84f}, {1.0f, 0.0f, 0.0f}, 0.26f, "TURN BACK"},
                {{-23.84f, 1.52f, 12.7f}, {0.0f, 0.0f, -1.0f}, 0.22f, "IT LISTENS"},
                {{2.0f, 1.34f, 14.84f}, {-1.0f, 0.0f, 0.0f}, 0.30f, "NO EXIT"},
                {{5.84f, 1.40f, 4.9f}, {0.0f, 0.0f, 1.0f}, 0.24f, "IT SEES YOU"},
                {{12.0f, 1.30f, -14.84f}, {1.0f, 0.0f, 0.0f}, 0.24f, "DONT LOOK AWAY"},
                {{-23.84f, 2.28f, -1.4f}, {0.0f, 0.0f, -1.0f}, 0.22f, "LEVEL 0"},
                {{-6.0f, 1.22f, 14.84f}, {-1.0f, 0.0f, 0.0f}, 0.20f, "NO WAY OUT"},
                {{-53.84f, 1.45f, -1.0f}, {0.0f, 0.0f, -1.0f}, 0.24f, "MAINTENANCE"},
                {{-42.0f, 1.35f, -14.84f}, {1.0f, 0.0f, 0.0f}, 0.20f, "STORAGE 03"},
                {{-41.0f, 1.30f, 14.84f}, {-1.0f, 0.0f, 0.0f}, 0.22f, "PLEASE REMAIN"},
            };
            {
                static const Graf poolSigns[] = {
                    {{15.0f, 1.36f, -14.84f}, {1.0f, 0.0f, 0.0f}, 0.20f, "NO RUNNING"},
                    {{32.86f, 1.55f, 3.4f}, {0.0f, 0.0f, 1.0f}, 0.22f, "DEEP END"},
                    {{32.86f, 1.55f, -4.6f}, {0.0f, 0.0f, 1.0f}, 0.20f, "SHALLOW"},
                    {{12.6f, 1.28f, -14.84f}, {1.0f, 0.0f, 0.0f}, 0.18f, "LANE 01 / 02"},
                    {{7.0f, 1.34f, 14.84f}, {-1.0f, 0.0f, 0.0f}, 0.20f, "THE WATER REMEMBERS"},
                    {{19.5f, 1.45f, 44.84f}, {1.0f, 0.0f, 0.0f}, 0.22f, "NO DIVING"},
                    {{6.14f, 1.42f, 30.0f}, {0.0f, 0.0f, 1.0f}, 0.19f, "DEPTH 1.0M"},
                    {{32.86f, 1.48f, 30.0f}, {0.0f, 0.0f, 1.0f}, 0.20f, "FILTER HALL"},
                    {{19.5f, 1.52f, 74.84f}, {-1.0f, 0.0f, 0.0f}, 0.22f, "FILTER ACCESS 02"},
                    {{6.14f, 1.42f, 60.0f}, {0.0f, 0.0f, 1.0f}, 0.18f, "PUMP LINE"},
                    {{32.86f, 1.42f, 60.0f}, {0.0f, 0.0f, 1.0f}, 0.18f, "SERVICE ONLY"},
                };
                for (const auto& g : poolSigns) {
                    gfx::worldText(gTextWorld, g.origin, g.right, {0.0f, 1.0f, 0.0f}, g.size, g.text,
                                   {0.10f, 0.22f, 0.22f, 0.95f});
                }
            }
            if (gWorld.map == MAP_BACKROOMS) {
                for (const auto& g : graffiti) {
                    gfx::worldText(gTextWorld, g.origin, g.right, {0.0f, 1.0f, 0.0f}, g.size, g.text,
                                   {0.30f, 0.035f, 0.025f, 0.95f});
                }
            }
        }
        if (gWorld.map == MAP_NEIGHBORHOOD) {
            gfx::worldText(gTextWorld, {6.02f, 2.38f, -135.63f}, {-1.0f, 0.0f, 0.0f},
                           {0.0f, 1.0f, 0.0f}, 0.10f, "STOP", {0.90f, 0.90f, 0.86f, 0.95f});
            gfx::worldText(gTextWorld, {5.87f, 2.92f, -122.40f}, {0.0f, 0.0f, 1.0f},
                           {0.0f, 1.0f, 0.0f}, 0.16f, "ELM ST", {0.88f, 0.90f, 0.86f, 0.95f});
            gfx::worldText(gTextWorld, {-3.30f, 2.28f, 145.84f}, {-1.0f, 0.0f, 0.0f},
                           {0.0f, 1.0f, 0.0f}, 0.26f, "NO WAY OUT", {0.24f, 0.18f, 0.14f, 0.95f});
            gfx::worldText(gTextWorld, {-4.89f, 2.82f, -108.79f}, {0.0f, 0.0f, -1.0f},
                           {0.0f, 1.0f, 0.0f}, 0.16f, "BUS", {0.92f, 0.94f, 0.92f, 0.95f});
        } else {
            glm::vec3 exitCol = gGame.exitUnlocked() ? glm::vec3(0.35f, 2.4f, 0.80f)
                                                     : glm::vec3(1.4f, 0.18f, 0.14f);
            gfx::worldText(gTextWorld, {32.86f, 2.62f, -0.72f}, {0.0f, 0.0f, 1.0f}, {0.0f, 1.0f, 0.0f},
                           0.42f, "EXIT", {exitCol.x, exitCol.y, exitCol.z, 1.0f});
        }
    }

    glm::vec3 flatFront(front.x, 0.0f, front.z);
    if (glm::length(flatFront) > 0.001f) flatFront = glm::normalize(flatFront);
    glm::vec3 camRight = glm::normalize(glm::cross(flatFront, glm::vec3(0.0f, 1.0f, 0.0f)));
    glm::vec3 camUp = glm::normalize(glm::cross(camRight, front));
    glm::vec3 worldUp(0.0f, 1.0f, 0.0f);
    // Eye glow sprites sit on the animated 3D heads.
    if (gMenu.screen == SCR_PLAY) {
        for (size_t i = 0; i < gGame.entities.size(); ++i) {
            const Entity& e = gGame.entities[i];
            float d = glm::length(e.pos - eye);
            if (d > 13.0f || gGame.dead) continue;
            glm::vec3 head = i < gRigs.size() ? gRigs[i].headWorld() : e.pos + glm::vec3(0.0f, 1.25f, 0.0f);
            float a = 0.10f + 0.08f * (1.0f - d / 13.0f);
            glm::vec4 eyeGlow = e.kind == 0 ? glm::vec4(0.70f, 0.06f, 0.03f, a)
                                             : glm::vec4(0.95f, 0.28f, 0.055f, a * 0.90f);
            gfx::billboard(gGlowSprites, head, camRight, worldUp, 1.1f, 1.1f, eyeGlow);
        }
        for (size_t i = 0; i < gGame.partPos.size(); ++i) {
            if (gGame.partTaken[i]) continue;
            gfx::billboard(gGlowSprites, gGame.partPos[i] + glm::vec3(0.0f, 0.26f, 0.0f), camRight, worldUp,
                           1.05f, 1.05f, {1.0f, 0.72f, 0.28f, 0.55f});
        }
        for (size_t i = 0; i < gGame.batteryPos.size(); ++i) {
            if (gGame.batteryTaken[i]) continue;
            gfx::billboard(gGlowSprites, gGame.batteryPos[i] + glm::vec3(0.0f, 0.22f, 0.0f), camRight, worldUp,
                           0.9f, 0.9f, {0.35f, 0.72f, 1.0f, 0.5f});
        }
    }

    if (underwater && gMenu.screen == SCR_PLAY) {
        for (int i = 0; i < 18; ++i) {
            float cycle = std::fmod(time * (0.22f + (i % 4) * 0.035f) + i * 0.173f, 1.0f);
            float depth = 0.7f + std::fmod(i * 0.61f + time * 0.13f, 4.2f);
            float drift = std::sin(time * 0.8f + i * 1.9f) * 0.36f;
            glm::vec3 p = eye + front * depth + camRight * (drift + std::sin(i * 2.7f) * 0.28f) +
                          worldUp * (-0.7f + cycle * 2.6f);
            float size = 0.025f + (i % 3) * 0.012f;
            float alpha = 0.12f + 0.12f * (0.5f + 0.5f * std::sin(time * 2.0f + i));
            gfx::billboard(gGlowSprites, p, camRight, worldUp, size, size,
                           {0.62f, 0.90f, 1.0f, alpha});
        }
    } else if (gFlashPower > 0.05f && gMenu.screen == SCR_PLAY) {
        for (int i = 0; i < 26; ++i) {
            float t = time * 0.19f + i * 1.37f;
            float depth = 1.3f + std::fmod(i * 0.73f + time * 0.10f, 4.3f);
            float radius = 0.45f + std::fmod(i * 0.37f, 1.55f);
            glm::vec3 p = eye + front * depth
                        + camRight * (std::cos(t * 1.3f + i) * radius)
                        + worldUp * (std::sin(t * 1.7f + i * 2.1f) * radius * 0.7f + 0.10f);
            float a = (0.022f + 0.022f * (0.5f + 0.5f * std::sin(t * 2.3f + i))) * gFlashPower;
            gfx::billboard(gGlowSprites, p, camRight, worldUp, 0.035f, 0.035f,
                           {1.0f, 0.94f, 0.78f, a});
        }
    }

    if (gWorld.map == MAP_NEIGHBORHOOD) {
        glm::vec3 rainUp = glm::normalize(worldUp + glm::vec3(0.055f, 0.0f, 0.025f));
        for (int i = 0; i < 52; ++i) {
            float cycle = std::fmod(time * (7.5f + (i % 5) * 0.45f) + i * 0.73f, 6.2f);
            float depth = 2.0f + std::fmod(i * 1.47f, 16.0f);
            float radius = 1.2f + std::fmod(i * 0.61f, 9.0f);
            float drift = std::sin(time * 0.35f + i * 1.7f) * 0.24f;
            glm::vec3 p = eye + front * depth +
                          camRight * (std::sin(i * 2.2f) * radius + drift) +
                          worldUp * (5.4f - cycle);
            float alpha = 0.055f + 0.035f * (0.5f + 0.5f * std::sin(time * 1.8f + i));
            gfx::billboard(gGlowSprites, p, camRight, rainUp, 0.012f, 0.16f,
                           {0.58f, 0.69f, 0.80f, alpha});
        }
    }

    // Night sky: stars and a soft moon glow, drawn without fog.
    gStars.clear();
    for (const auto& s : gWorld.stars) {
        gfx::billboard(gStars, s, camRight, worldUp, 1.6f, 1.6f, {0.75f, 0.82f, 1.0f, 0.55f});
    }
    if (gWorld.map == MAP_NEIGHBORHOOD) {
        gfx::billboard(gStars, {-80.0f, 120.0f, 150.0f}, camRight, worldUp, 46.0f, 46.0f,
                       {0.55f, 0.62f, 0.80f, 0.30f});
    }

    {
        glm::mat4 vp = proj * view;
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);
        drawSpriteBatch(gTextWorld, gFontTex, vp, true, eye, fogColor, fogDensity, false, 0.0f);
        drawSpriteBatch(gGlowSprites, gGlowTex, vp, true, eye, fogColor, fogDensity, true, 0.7f);
        drawSpriteBatch(gStars, gGlowTex, vp, false, eye, fogColor, 0.0f, true, 1.0f);
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
    }

    drawViewmodel(view, proj, eye, front, camRight, camUp, time);

    // ---- bloom ------------------------------------------------------------
    glDisable(GL_DEPTH_TEST);
    glBindVertexArray(gQuadVAO);

    if (gBloomAmount > 0.001f) {
        glBindFramebuffer(GL_FRAMEBUFFER, gBloomA.fbo);
        glViewport(0, 0, gBloomA.w, gBloomA.h);
        glUseProgram(gProg[P_BRIGHT]);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, gScene.color);
        glUniform1i(U(P_BRIGHT, "uScene"), 0);
        glUniform2f(U(P_BRIGHT, "uTexel"), 1.0f / gScene.w, 1.0f / gScene.h);
        glUniform1f(U(P_BRIGHT, "uThreshold"), 0.90f);
        glDrawArrays(GL_TRIANGLES, 0, 6);
        for (int pass = 0; pass < 2; ++pass) {
            glBindFramebuffer(GL_FRAMEBUFFER, gBloomB.fbo);
            glViewport(0, 0, gBloomB.w, gBloomB.h);
            glUseProgram(gProg[P_BLUR]);
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, gBloomA.color);
            glUniform1i(U(P_BLUR, "uScene"), 0);
            glUniform2f(U(P_BLUR, "uDir"), 1.0f, 0.0f);
            glUniform2f(U(P_BLUR, "uTexel"), 1.0f / gBloomA.w, 1.0f / gBloomA.h);
            glDrawArrays(GL_TRIANGLES, 0, 6);

            glBindFramebuffer(GL_FRAMEBUFFER, gBloomA.fbo);
            glViewport(0, 0, gBloomA.w, gBloomA.h);
            glBindTexture(GL_TEXTURE_2D, gBloomB.color);
            glUniform2f(U(P_BLUR, "uDir"), 0.0f, 1.0f);
            glUniform2f(U(P_BLUR, "uTexel"), 1.0f / gBloomB.w, 1.0f / gBloomB.h);
            glDrawArrays(GL_TRIANGLES, 0, 6);
        }
    }

    // ---- composite --------------------------------------------------------
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, gWidth, gHeight);
    glUseProgram(gProg[P_POST]);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, gScene.color);
    glUniform1i(U(P_POST, "uScene"), 0);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, gBloomA.color);
    glUniform1i(U(P_POST, "uBloom"), 1);
    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D, gScene.depth);
    glUniform1i(U(P_POST, "uDepth"), 2);
    glUniformMatrix4fv(U(P_POST, "uProj"), 1, GL_FALSE, glm::value_ptr(proj));
    glm::mat4 invProj = glm::inverse(proj);
    glUniformMatrix4fv(U(P_POST, "uInvProj"), 1, GL_FALSE, glm::value_ptr(invProj));
    glUniform2f(U(P_POST, "uRes"), (float)gWidth, (float)gHeight);
    glUniform1f(U(P_POST, "uTime"), time);
    float exposure = gWorld.map == MAP_NEIGHBORHOOD ? 1.24f : (poolZone ? 0.98f : 1.08f);
    glUniform1f(U(P_POST, "uExposure"), exposure);
    glUniform1f(U(P_POST, "uBloomAmount"), gBloomAmount);
    float threat = std::clamp(1.0f - (gDanger - 2.5f) / 18.0f, 0.0f, 1.0f);
    float airPanic = underwater ? std::clamp((40.0f - gOxygen) / 40.0f, 0.0f, 1.0f) : 0.0f;
    float cameraStress = std::max(threat * threat, airPanic * 0.78f);
    glUniform1f(U(P_POST, "uGrain"), gPostGrain + cameraStress * 0.16f);
    glUniform1f(U(P_POST, "uDistort"), gPostDistort + cameraStress * 0.48f + gShake * 0.10f);
    glUniform1f(U(P_POST, "uAberr"), gPostAberr + cameraStress * 0.36f);
    glUniform1f(U(P_POST, "uVignette"), gPostVignette + cameraStress * 0.22f);
    glUniform1f(U(P_POST, "uUnderwater"), underwater ? 1.0f : 0.0f);
    float focusDistance = gDanger < 40.0f ? std::clamp(gDanger, 2.0f, 18.0f) : 12.0f;
    glUniform1f(U(P_POST, "uFocusDistance"), focusDistance);
    glUniform1f(U(P_POST, "uFocusRange"), 5.5f);
    glUniform1f(U(P_POST, "uFocusStrength"), underwater ? 0.34f : 0.62f);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);

    // ---- HUD or menu -------------------------------------------------------
    glDisable(GL_DEPTH_TEST);
    if (gMenu.screen == SCR_PLAY) {
        buildHud(gWidth, gHeight, eye);
    } else {
        gHud.clear();
        gMenu.mx = gMouseX;
        gMenu.my = gMouseY;
        gMenu.time = time;
        gMenu.clicked = gClick;
        gMenu.draw(gHud, (float)gWidth, (float)gHeight, gSettings);
    }
    drawSpriteBatch(gHud, gFontTex, glm::mat4(1.0f), false, eye, fogColor, 0.0f, false, 0.0f);
    gClick = false;
    glEnable(GL_DEPTH_TEST);
}

// -------------------------------------------------------------------- input --
static void mouseCallback(GLFWwindow* win, double x, double y) {
    (void)win;
    int ww = 1, wh = 1;
    glfwGetWindowSize(gWindow, &ww, &wh);
    gMouseX = (float)x * (float)gWidth / (float)std::max(ww, 1);
    gMouseY = (float)y * (float)gHeight / (float)std::max(wh, 1);
    if (gMenu.screen != SCR_PLAY || !gCaptured) return;
    if (gFirstMouse) {
        gLastX = x; gLastY = y; gFirstMouse = false;
    }
    float dx = (float)(x - gLastX);
    float dy = (float)(gLastY - y);
    gLastX = x; gLastY = y;
    float sens = gSens / 22.0f;
    gYaw += dx * 0.068f * sens;
    gPitch = std::clamp(gPitch + dy * 0.068f * sens, -86.0f, 86.0f);
}

static void mouseButtonCallback(GLFWwindow*, int button, int action, int) {
    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS) gClick = true;
}

static void setScreen(Screen s) {
    gMenu.screen = s;
    gMenu.sel = 0;
    gMenu.fade = 1.0f;
    if (s == SCR_PAUSE) {
        gMenu.pauseStats = std::string(gWorld.name) + "  /  " + clockString(gGame.playTime) + "\n" +
                           "PARTS " + std::to_string(gGame.parts) + "/" + std::to_string(Game::PART_TOTAL) +
                           "  /  HEALTH " + std::to_string((int)std::round(gGame.health));
    }
    bool playing = s == SCR_PLAY;
    gCaptured = playing;
    glfwSetInputMode(gWindow, GLFW_CURSOR, playing ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
    gFirstMouse = true;
}

static void interact() {
    float d = glm::length(glm::vec2(gWorld.exitPos.x - gEye.x, gWorld.exitPos.z - gEye.z));
    if (d > 4.2f || gGame.dead || gGame.won) return;
    if (gGame.exitUnlocked()) {
        gGame.setToast("THE DOOR IS OPEN - WALK THROUGH");
    } else {
        int left = Game::PART_TOTAL - gGame.parts;
        gGame.setToast("LOCKED - " + std::to_string(left) + " MORE PART" + (left == 1 ? "" : "S"));
        gAudio.play("locked");
    }
}

static void focusCallback(GLFWwindow*, int focused) {
    if (!focused && gMenu.screen == SCR_PLAY && !gGame.dead && !gGame.won) setScreen(SCR_PAUSE);
}

static void keyCallback(GLFWwindow* win, int key, int, int action, int) {
    if (action != GLFW_PRESS) return;
    (void)win;
    if (gMenu.screen != SCR_PLAY) {
        if (key == GLFW_KEY_UP || key == GLFW_KEY_DOWN || key == GLFW_KEY_LEFT || key == GLFW_KEY_RIGHT ||
            key == GLFW_KEY_ENTER || key == GLFW_KEY_KP_ENTER) {
            gMenu.key(key == GLFW_KEY_KP_ENTER ? GLFW_KEY_ENTER : key);
        } else if (key == GLFW_KEY_ESCAPE) {
            if (gMenu.screen == SCR_SETTINGS || gMenu.screen == SCR_CONTROLS || gMenu.screen == SCR_CREDITS) {
                if (gMenu.screen == SCR_SETTINGS) {
                    gSettings.renderScale = gRenderScale;
                    gSettings.save();
                }
                setScreen(gMenu.back);
            } else if (gMenu.screen == SCR_PAUSE) {
                setScreen(SCR_PLAY);
            }
        } else if (key == GLFW_KEY_R && (gMenu.screen == SCR_DEAD || gMenu.screen == SCR_WON)) {
            gMenu.action = ACT_RESTART;
        }
        return;
    }
    if (key == GLFW_KEY_ESCAPE) { setScreen(SCR_PAUSE); return; }
    if (key == GLFW_KEY_F) {
        gGame.flashlightOn = !gGame.flashlightOn;
        std::printf("[flashlight] %s\n", gGame.flashlightOn ? "on" : "off");
    }
    if (key == GLFW_KEY_E) interact();
    if (key == GLFW_KEY_MINUS || key == GLFW_KEY_KP_SUBTRACT) {
        gRenderScale = std::max(0.55f, gRenderScale - 0.1f);
        recreateTargets();
        gGame.setToast("RENDER SCALE " + std::to_string((int)std::round(gRenderScale * 100.0f)) + "%");
    }
    if (key == GLFW_KEY_EQUAL || key == GLFW_KEY_KP_ADD) {
        gRenderScale = std::min(qualityPreset(gSettings.quality).maxScale, gRenderScale + 0.1f);
        recreateTargets();
        gGame.setToast("RENDER SCALE " + std::to_string((int)std::round(gRenderScale * 100.0f)) + "%");
    }
    if (key == GLFW_KEY_M) {
        gAudio.toggleMute();
        std::printf("[audio] %s\n", gAudio.muted ? "muted" : "on");
        gGame.setToast(gAudio.muted ? "SOUND MUTED" : "SOUND ON");
    }
    if (key == GLFW_KEY_R) gMenu.action = ACT_RESTART;
}

static void resizeCallback(GLFWwindow*, int w, int h) {
    gWidth = std::max(w, 1);
    gHeight = std::max(h, 1);
    recreateTargets();
}

// -------------------------------------------------------------------- frame --
static void updatePlayer(float dt) {
    // Flashlight power, including the low battery stutter.
    float power = 0.0f;
    if (gGame.flashlightOn && gGame.battery > 0.0f && !gGame.dead && !gGame.won) {
        power = 1.0f;
        if (gGame.battery < 18.0f) {
            float t = gTime * 7.0f;
            power = 0.58f + 0.42f * std::max(0.0f, std::sin(t) * std::sin(t * 2.7f + 1.3f));
        }
    }
    gFlashPower = power;
    if (gMenu.screen != SCR_PLAY) { gCameraOffset = glm::vec3(0.0f); return; }

    glm::vec3 front = frontFrom(gYaw, gPitch);
    glm::vec3 flat = glm::normalize(glm::vec3(front.x, 0.0f, front.z));
    glm::vec3 right = glm::normalize(glm::cross(flat, glm::vec3(0.0f, 1.0f, 0.0f)));

    bool crouch = glfwGetKey(gWindow, GLFW_KEY_LEFT_CONTROL) == GLFW_PRESS ||
                  glfwGetKey(gWindow, GLFW_KEY_C) == GLFW_PRESS;
    gCrouch = crouch;
    float targetHeight = crouch ? 1.18f : 1.78f;
    gPlayerHeight += (targetHeight - gPlayerHeight) * std::min(1.0f, dt * 12.0f);
    bool standingInWater = gWorld.waterAt(gEye.x, gEye.z);
    float targetEyeHeight = crouch ? (standingInWater ? 0.72f : 1.02f) : 1.70f;
    gEyeHeight += (targetEyeHeight - gEyeHeight) * std::min(1.0f, dt * 12.0f);

    if (gGame.stamina <= 1.0f) gGame.exhausted = true;
    if (gGame.exhausted && gGame.stamina > 35.0f) gGame.exhausted = false;

    bool wading = gWorld.waterAt(gEye.x, gEye.z);
    bool forward = glfwGetKey(gWindow, GLFW_KEY_W) == GLFW_PRESS;
    bool sprinting = false;
    float speed = 3.15f;
    if (glfwGetKey(gWindow, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS && forward && gGame.canSprint() &&
        !gGame.exhausted && !crouch && !gGame.dead && !gGame.won) {
        speed *= 1.62f;
        sprinting = true;
    }
    if (crouch) speed *= 0.55f;
    if (wading) speed *= 0.55f;
    bool underwater = wading && gEye.y < gWorld.waterLevel;
    if (underwater) speed *= 0.72f;
    if (gGame.dead || gGame.won) speed = 0.0f;

    float targetFov = gSettings.fov + (sprinting ? 4.0f : 0.0f) + (crouch ? -2.0f : 0.0f) + (underwater ? -3.0f : 0.0f);
    gFov += (targetFov - gFov) * std::min(1.0f, dt * 5.0f);

    if (sprinting) gGame.stamina = std::max(0.0f, gGame.stamina - dt * 22.0f);
    else gGame.stamina = std::min(100.0f, gGame.stamina + dt * 13.0f);

    glm::vec3 move(0.0f);
    if (glfwGetKey(gWindow, GLFW_KEY_W) == GLFW_PRESS) move += flat;
    if (glfwGetKey(gWindow, GLFW_KEY_S) == GLFW_PRESS) move -= flat;
    if (glfwGetKey(gWindow, GLFW_KEY_D) == GLFW_PRESS) move += right;
    if (glfwGetKey(gWindow, GLFW_KEY_A) == GLFW_PRESS) move -= right;

    bool moving = glm::length(move) > 0.01f && speed > 0.0f;
    glm::vec3 target(0.0f);
    if (moving) target = glm::normalize(move) * speed;
    float accel = moving ? 11.0f : 14.0f;
    gVelX += (target.x - gVelX) * std::min(1.0f, accel * dt);
    gVelZ += (target.z - gVelZ) * std::min(1.0f, accel * dt);
    if (std::fabs(gVelX) < 0.01f) gVelX = 0.0f;
    if (std::fabs(gVelZ) < 0.01f) gVelZ = 0.0f;

    float stepX = gVelX * dt, stepZ = gVelZ * dt;
    int substeps = std::max(1, (int)std::ceil(glm::length(glm::vec2(stepX, stepZ)) / 0.12f));
    for (int i = 0; i < substeps; ++i) {
        float sx = stepX / (float)substeps;
        float sz = stepZ / (float)substeps;
        if (!blockedAt(gEye.x + sx, gEye.z, gFeet, gPlayerHeight)) gEye.x += sx;
        if (!blockedAt(gEye.x, gEye.z + sz, gFeet, gPlayerHeight)) gEye.z += sz;
    }

    // Feet follow the basin floor; the smoothing hides the step down.
    float targetFeet = gWorld.floorAt(gEye.x, gEye.z);
    float feetDelta = targetFeet - gFeet;
    gFeet += feetDelta * std::min(1.0f, dt * 9.0f);
    gLandDip += (feetDelta * 0.35f - gLandDip) * std::min(1.0f, dt * 8.0f);
    gLandDip = std::clamp(gLandDip, -0.10f, 0.06f);

    float travelled = glm::length(glm::vec2(gVelX, gVelZ)) * dt;
    gPlayerSpeed = moving ? (wading ? 1.0f : 0.35f) : 0.0f;
    if (travelled > 0.0005f) {
        float before = gBob;
        gBob += travelled * (sprinting ? 3.5f : 4.4f);
        gStep = (int)(gBob / 3.14159f) != (int)(before / 3.14159f);
    } else {
        gStep = false;
    }

    float bobAmp = (gSettings.bob / 100.0f) * (crouch ? 0.6f : 1.0f);
    float swayAmp = gSettings.sway / 100.0f;
    float breathAmp = gSettings.breath / 100.0f;
    float bobY = moving ? std::sin(gBob * 2.0f) * 0.035f * bobAmp
                        : std::sin(gTime * 1.5f) * 0.012f * breathAmp;
    float side = moving ? std::cos(gBob) * 0.03f * bobAmp
                        : std::sin(gTime * 0.6f) * 0.006f * swayAmp;
    float targetRoll = moving ? std::cos(gBob) * 0.006f * swayAmp
                              : std::sin(gTime * 0.63f) * 0.10f * swayAmp;
    if (underwater) {
        bobY += std::sin(gTime * 1.65f) * 0.028f;
        side += std::sin(gTime * 0.72f) * 0.004f;
        targetRoll += std::sin(gTime * 0.82f) * 0.012f;
    } else if (wading) {
        bobY += std::sin(gTime * 1.1f) * 0.006f;
    }

    gShake = std::max(0.0f, gShake - dt * 1.6f);
    float shakeAmt = gShake * (gSettings.shake / 100.0f);
    float shX = std::sin(gTime * 47.3f) * shakeAmt * 0.06f;
    float shY = std::sin(gTime * 39.1f + 1.7f) * shakeAmt * 0.06f;

    gEye.y = gFeet + gEyeHeight + bobY + shY + gLandDip;
    gCameraOffset = right * (side + shX);
    gRoll += (targetRoll - gRoll) * std::min(1.0f, dt * 6.0f);

    bool nowWading = gWorld.waterAt(gEye.x, gEye.z);
    if (nowWading != gWasWading) gAudio.play("splash");
    gWasWading = nowWading;

    float wetTarget = underwater ? 1.0f : (wading ? 0.65f : 0.0f);
    gWet += (wetTarget - gWet) * std::min(1.0f, dt * 3.0f);
    if (underwater) gOxygen = std::max(0.0f, gOxygen - dt * 9.0f);
    else gOxygen = std::min(100.0f, gOxygen + dt * 24.0f);
    if (gOxygen <= 0.0f && !gGame.dead && !gGame.won) {
        gGame.health = std::max(0.0f, gGame.health - dt * 12.0f);
        gGame.hurtFlash = std::min(1.0f, gGame.hurtFlash + dt * 0.18f);
        if (gGame.health <= 0.0f) {
            gGame.dead = true;
            gGame.cause = "YOU DROWNED IN THE DEEP END";
            gGame.events.push_back("death");
        }
    }

    // Gameplay: pickups, battery, entities, exit doors.
    gDoorBox.collide = gGame.exitOpen < 0.55f;
    gGame.update(dt, gEye, front, gSettings,
                 [](float x, float z, float feet) { return blockedAt(x, z, feet); });
    updateRigs(dt);

    for (const auto& ev : gGame.events) gAudio.play(ev);
    gGame.events.clear();
    if (gGame.shake > gShake) gShake = gGame.shake;
    gGame.shake = 0.0f;

    // The way out.
    float exitDistNow = glm::length(glm::vec2(gWorld.exitPos.x - gEye.x, gWorld.exitPos.z - gEye.z));
    if (!gGame.won && !gGame.dead && gGame.exitUnlocked() && exitDistNow < gWorld.exitRadius) {
        gGame.won = true;
        gAudio.play("win");
        gMenu.stats = std::string("LOCATION: ") + gWorld.name + " - TIME: " + clockString(gGame.playTime) +
                      "\nPARTS: " + std::to_string(gGame.parts) + "/" + std::to_string(Game::PART_TOTAL) +
                      " - " + (gSettings.difficulty == 0 ? "CALM" : (gSettings.difficulty == 2 ? "HARD" : "STANDARD"));
        setScreen(SCR_WON);
        std::printf("[game] escaped in %.1f s with %d/%d parts\n",
                    gGame.playTime, gGame.parts, Game::PART_TOTAL);
    }
    if (gGame.dead && gMenu.screen == SCR_PLAY) {
        gMenu.cause = gGame.cause;
        gMenu.stats = std::string("TIME ") + clockString(gGame.playTime) +
                      "  /  PARTS " + std::to_string(gGame.parts) + "/" + std::to_string(Game::PART_TOTAL);
        setScreen(SCR_DEAD);
    }

    buildDynamicBoxes();

    // Nearest entity drives the danger tone and the heartbeat.
    float nearest = 999.0f;
    for (const auto& e : gGame.entities) nearest = std::min(nearest, glm::length(e.pos - gEye));
    gDanger = nearest;
    float danger = std::clamp(1.0f - (nearest - 2.0f) / 22.0f, 0.0f, 1.0f);
    float airPanic = underwater ? std::clamp((40.0f - gOxygen) / 40.0f, 0.0f, 1.0f) : 0.0f;
    danger = std::max(danger, airPanic * 0.62f);
    if (gWorld.map == MAP_POOL && gEye.z > 45.0f && !gGame.dead && !gGame.won) {
        gPumpTimer -= dt;
        if (gPumpTimer <= 0.0f) {
            gAudio.play("pump");
            gPumpTimer = 9.0f + (std::sin(gTime * 0.83f) * 0.5f + 0.5f) * 5.0f;
        }
    } else {
        gPumpTimer = 4.0f;
    }
    gAudio.update(danger, wading, underwater, moving, sprinting, gStep);
}

static void saveScreenshot(const char* path, int w, int h) {
    std::vector<uint8_t> pixels((size_t)w * h * 4);
    glReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());

    // Box-filter downscale so the PNG stays small enough to inspect easily.
    int scale = std::max(1, (int)std::ceil(w / 700.0f));
    int tw = std::max(1, w / scale);
    int th = std::max(1, h / scale);
    std::vector<uint8_t> small((size_t)tw * th * 4);
    for (int y = 0; y < th; ++y) {
        for (int x = 0; x < tw; ++x) {
            unsigned acc[4] = {0, 0, 0, 0};
            for (int sy = 0; sy < scale; ++sy) {
                for (int sx = 0; sx < scale; ++sx) {
                    int px = std::min(w - 1, x * scale + sx);
                    int py = std::min(h - 1, y * scale + sy);
                    const uint8_t* src = &pixels[((size_t)py * w + px) * 4];
                    for (int c = 0; c < 4; ++c) acc[c] += src[c];
                }
            }
            size_t n = (size_t)scale * scale;
            for (int c = 0; c < 4; ++c) {
                small[((size_t)y * tw + x) * 4 + c] = (uint8_t)(acc[c] / n);
            }
        }
    }

    std::vector<uint8_t> flipped((size_t)tw * th * 4);
    for (int y = 0; y < th; ++y) {
        std::memcpy(&flipped[(size_t)y * tw * 4], &small[(size_t)(th - 1 - y) * tw * 4], (size_t)tw * 4);
    }
    if (png::write(path, tw, th, flipped)) std::printf("[selftest] wrote %s (%dx%d)\n", path, tw, th);
    else std::printf("[selftest] could not write %s\n", path);
}

static void resetPlayer() {
    gEye = gWorld.spawn;
    gCameraOffset = glm::vec3(0.0f);
    gYaw = gWorld.spawnYaw * 57.2958f;
    gPitch = 0.0f;
    gFeet = gWorld.floorAt(gWorld.spawn.x, gWorld.spawn.z);
    gVelX = gVelZ = 0.0f;
    gBob = 0.0f;
    gLandDip = 0.0f;
    gPlayerHeight = 1.78f;
    gEyeHeight = 1.70f;
    gCrouch = false;
    gWet = 0.0f;
    gOxygen = 100.0f;
    gWasWading = false;
    gPumpTimer = 4.0f;
    gShake = 0.0f;
    gRoll = 0.0f;
    gFov = gSettings.fov;
}

static void resetRunState() {
    resetPlayer();
    gGame.reset(gWorld);
    buildDynamicBoxes();
    gAudio.setLevel(gMap);
}

static void startRun() {
    resetRunState();
    setScreen(SCR_PLAY);
}

static void rebuildAssetCollision();
static void loadMap(int m) {
    gMap = m;
    gMenu.map = m;
    gAssetScene.destroy();
    gAssetCollisionBoxes.clear();
    gWorld = buildWorld(m);
    const char* layoutPath = m == MAP_POOL ? "assets/maps/poolrooms.layout" :
                             m == MAP_NEIGHBORHOOD ? "assets/maps/neighborhood.layout" :
                             "assets/maps/backrooms.layout";
    const char* assetPath = m == MAP_POOL ? "assets/maps/poolrooms.glb" :
                            m == MAP_NEIGHBORHOOD ? "assets/maps/neighborhood.glb" :
                            "assets/maps/backrooms.glb";
    std::string assetError;
    bool assetLoaded = false;
    if (std::filesystem::exists(layoutPath))
        assetLoaded = gAssetScene.loadLayout(layoutPath, assetError);
    else if (std::filesystem::exists(assetPath))
        assetLoaded = gAssetScene.load(assetPath, assetError);
    if (std::filesystem::exists(layoutPath) || std::filesystem::exists(assetPath)) {
        if (!assetLoaded) {
            std::fprintf(stderr, "[assets] %s: %s\n",
                         std::filesystem::exists(layoutPath) ? layoutPath : assetPath, assetError.c_str());
        } else {
            if (!gAssetInstanceVBO) glGenBuffers(1, &gAssetInstanceVBO);
            gAssetScene.prepareInstancing(gAssetInstanceVBO);
            glm::vec3 assetCenter = (gAssetScene.boundsMin + gAssetScene.boundsMax) * 0.5f;
            glm::vec3 assetGroundCenter(assetCenter.x, 0.0f, assetCenter.z);
            glm::vec3 targetGroundCenter = m == MAP_BACKROOMS ? glm::vec3(-24.0f, 0.0f, 0.0f) :
                                           m == MAP_POOL ? glm::vec3(17.0f, 0.0f, 0.0f) :
                                           glm::vec3(gWorld.spawn.x, 0.0f, gWorld.spawn.z);
            gAssetScene.rootTransform = glm::translate(glm::mat4(1.0f), targetGroundCenter - assetGroundCenter);
            rebuildAssetCollision();
            std::printf("[assets] loaded %s: %d mesh instances, bounds %.1f x %.1f x %.1f m\n",
                        std::filesystem::exists(layoutPath) ? layoutPath : assetPath,
                        (int)gAssetScene.primitives.size(),
                        gAssetScene.boundsMax.x - gAssetScene.boundsMin.x,
                        gAssetScene.boundsMax.y - gAssetScene.boundsMin.y,
                        gAssetScene.boundsMax.z - gAssetScene.boundsMin.z);
        }
    }
    gRigs.clear();
    gDoorBox.pos = {gWorld.doorPos.x, gWorld.doorHeight * 0.5f, gWorld.doorPos.z};
    gDoorBox.scale = gWorld.doorAxis < 0.5f
        ? glm::vec3(0.18f, gWorld.doorHeight, gWorld.doorWidth)
        : glm::vec3(gWorld.doorWidth, gWorld.doorHeight, 0.18f);
    gDoorBox.collide = true;
    gDoorBox.water = false;
    gDoorBox.emissive = 0.0f;
    resetRunState();
    updateRigs(0.016f);
    glfwSetWindowTitle(gWindow, (std::string(MILX_TITLE) + " | " + gWorld.name + " | " + MILX_VERSION).c_str());
    std::printf("[level] %s: %d surfaces, %d lamps, %d stars\n",
                gWorld.name.c_str(), (int)gWorld.boxes.size(), (int)gWorld.lamps.size(),
                (int)gWorld.stars.size());
}

int main(int argc, char** argv) {
    std::error_code pathError;
    std::filesystem::path executablePath;
#ifdef _WIN32
    std::vector<char> executableBuffer(32768);
    DWORD executableLength = GetModuleFileNameA(nullptr, executableBuffer.data(),
                                                (DWORD)executableBuffer.size());
    if (executableLength > 0 && executableLength < executableBuffer.size())
        executablePath = std::string(executableBuffer.data(), executableLength);
#elif defined(__APPLE__)
    uint32_t executableLength = 0;
    _NSGetExecutablePath(nullptr, &executableLength);
    std::vector<char> executableBuffer((size_t)executableLength + 1);
    if (_NSGetExecutablePath(executableBuffer.data(), &executableLength) == 0)
        executablePath = std::filesystem::weakly_canonical(executableBuffer.data(), pathError);
#endif
    if (!executablePath.empty()) {
        std::filesystem::current_path(executablePath.parent_path(), pathError);
    }

    gSelfTest = (argc > 1 && std::string(argv[1]) == "--selftest");
    std::printf("%s | Prototype %s\n", MILX_TITLE, MILX_VERSION);

    if (!glfwInit()) {
        fatal("GLFW initialization failed.");
        return 1;
    }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    if (gSelfTest) glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);

    std::string windowTitle = std::string(MILX_TITLE) + " | MENU | " + MILX_VERSION;
    gWindow = glfwCreateWindow(START_W, START_H, windowTitle.c_str(), nullptr, nullptr);
    if (!gWindow) {
        fatal("Could not create an OpenGL 3.3 window.");
        glfwTerminate();
        return 1;
    }
    glfwMakeContextCurrent(gWindow);
    glfwSwapInterval(gSelfTest ? 0 : 1);

    glewExperimental = GL_TRUE;
    GLenum glewStatus = glewInit();
    if (glewStatus != GLEW_OK) {
        std::string msg = std::string("GLEW: ") + reinterpret_cast<const char*>(glewGetErrorString(glewStatus));
        fatal(msg.c_str());
        glfwTerminate();
        return 1;
    }
    glGetError(); // GLEW raises one harmless core-profile error.

    glfwSetFramebufferSizeCallback(gWindow, resizeCallback);
    glfwSetCursorPosCallback(gWindow, mouseCallback);
    glfwSetMouseButtonCallback(gWindow, mouseButtonCallback);
    glfwSetKeyCallback(gWindow, keyCallback);
    glfwSetWindowFocusCallback(gWindow, focusCallback);
    glfwGetFramebufferSize(gWindow, &gWidth, &gHeight);
    if (gWidth < 1) gWidth = START_W;
    if (gHeight < 1) gHeight = START_H;

    if (!gSelfTest) glfwSetInputMode(gWindow, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    glEnable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);

    makeCube();
    makeCylinderMesh();
    makeSphereMesh();
    makeSpriteAssets();
    gMonsters.init();
    makeViewmodel();
    std::printf("[engine] monster meshes %d / %d verts\n", gMonsters.mesh[0].count, gMonsters.mesh[1].count);

    bool shadersOk = true;
    shadersOk &= makeProgram(P_SCENE, shaders::SCENE_VS, shaders::SCENE_FS, "scene");
    shadersOk &= makeProgram(P_SHADOW, shaders::SHADOW_VS, shaders::SHADOW_FS, "shadow");
    shadersOk &= makeProgram(P_BRIGHT, shaders::QUAD_VS, shaders::BRIGHT_FS, "bright");
    shadersOk &= makeProgram(P_BLUR, shaders::QUAD_VS, shaders::BLUR_FS, "blur");
    shadersOk &= makeProgram(P_POST, shaders::QUAD_VS, shaders::POST_FS, "post");
    shadersOk &= makeProgram(P_SPRITE, shaders::SPRITE_VS, shaders::SPRITE_FS, "sprite");
    shadersOk &= makeProgram(P_MONSTER, shaders::MONSTER_VS, shaders::MONSTER_FS, "monster");
    shadersOk &= makeProgram(P_MSHADOW, shaders::MONSTER_SHADOW_VS, shaders::MONSTER_SHADOW_FS, "monster-shadow");
    shadersOk &= makeProgram(P_SKY, shaders::SKY_VS, shaders::SKY_FS, "sky");
    shadersOk &= makeProgram(P_VIEWMODEL, shaders::VIEWMODEL_VS, shaders::VIEWMODEL_FS, "viewmodel");
    shadersOk &= makeProgram(P_ASSET, asset_shaders::VERTEX, asset_shaders::FRAGMENT, "asset-pbr");
    if (!shadersOk) {
        fatal("Shader setup failed.");
        glfwTerminate();
        return 1;
    }

    std::printf("[engine] generating procedural materials...\n");
    gTextures = tex::generate();
    gSettings.load();
    std::printf("[engine] building level...\n");
    loadMap(gMenu.map);
    gMenu.renderer = std::string("RENDERER: ") + (const char*)glGetString(GL_RENDERER);
    applySettings(false);
    gRenderScale = std::clamp(gSettings.renderScale, 0.55f, qualityPreset(gSettings.quality).maxScale);
    std::printf("[game] %d fuse parts, %d batteries, %d entities\n",
                (int)gGame.partPos.size(), (int)gGame.batteryPos.size(), (int)gGame.entities.size());

    // Weak integrated graphics get a lower internal resolution by default.
    {
        const char* renderer = (const char*)glGetString(GL_RENDERER);
        std::string name = renderer ? renderer : "";
        if (name.find("HD Graphics") != std::string::npos ||
            name.find("UHD Graphics") != std::string::npos ||
            name.find("Basic Render") != std::string::npos) {
            if (gRenderScale > 0.85f) gRenderScale = 0.70f;
        }
        std::printf("[video] %s | render scale %.2f (keys - and = change it)\n",
                    name.c_str(), gRenderScale);
    }

    gRenderScale = std::min(gRenderScale, qualityPreset(gSettings.quality).maxScale);
    bool rtOk = true;
    recreateTargets();
    rtOk &= gScene.fbo != 0;
    if (gShadowOn) rtOk &= makeShadowRT(gShadow, qualityPreset(gSettings.quality).shadowSize);
    if (!rtOk) {
        std::fprintf(stderr, "Framebuffer setup failed.\n");
        glfwTerminate();
        return 1;
    }

    GLenum err = glGetError();
    if (err != GL_NO_ERROR) std::fprintf(stderr, "[gl] error 0x%04X after setup\n", err);

    if (gSelfTest) {
        loadMap(MAP_BACKROOMS);
        struct Shot { const char* name; glm::vec3 eye; float yaw; float pitch; float time; };
        const char* tmp = std::getenv("TEMP");
        std::string dir = tmp ? tmp : ".";
        gGame.entities[0].pos = {-18.4f, 0.0f, 0.9f};
        gGame.entities[1].pos = {2.6f, 0.0f, -5.2f};
        gGame.entities[2].pos = {-16.0f, 0.0f, 6.0f};
        updateRigs(0.016f);
        const Shot shots[] = {
            {"milx_rooms.png",   {-22.00f, 1.70f, 0.00f},   2.0f,  -1.0f, 3.0f},
            {"milx_door.png",    {-2.00f, 1.70f, 0.00f},    0.0f,  -3.0f, 6.0f},
            {"milx_pool.png",    {8.40f, 1.70f, 8.60f},   -38.0f,  -7.0f, 9.0f},
            {"milx_basin.png",   {19.00f, 1.20f, 3.40f},   -95.0f, -12.0f, 12.0f},
            {"milx_exit.png",    {29.60f, 1.70f, 0.00f},     0.0f,  -2.0f, 15.0f},
            {"milx_sign.png",    {29.00f, 1.70f, 0.00f},     0.0f,  12.0f, 15.0f},
            {"milx_graf.png",    {2.60f, 1.60f, 6.20f},     0.0f,   2.0f, 15.0f},
            {"milx_monster.png", {-20.30f, 1.70f, 0.90f},   0.0f,   0.0f, 4.0f},
        };
        gAudio.stop();
        {
            int fw = 0, fh = 0, ww = 0, wh = 0;
            glfwGetFramebufferSize(gWindow, &fw, &fh);
            glfwGetWindowSize(gWindow, &ww, &wh);
            GLint vp[4] = {0, 0, 0, 0};
            glGetIntegerv(GL_VIEWPORT, vp);
            std::printf("[selftest] window %dx%d framebuffer %dx%d viewport %d,%d %dx%d sceneRT %dx%d\n",
                        ww, wh, fw, fh, vp[0], vp[1], vp[2], vp[3], gScene.w, gScene.h);
            std::printf("[selftest] GL renderer: %s | %s | %s\n",
                        (const char*)glGetString(GL_RENDERER), (const char*)glGetString(GL_VENDOR),
                        (const char*)glGetString(GL_VERSION));
        }
        gMenu.screen = SCR_PLAY;
        int shotIndex = 0;
        int shotCounter = 0;
        for (const auto& s : shots) {
            if (shotCounter == 4) gGame.parts = Game::PART_TOTAL; // show the unlocked exit
            gGame.exitOpen = gGame.exitUnlocked() ? 1.0f : 0.0f;
            gPlayerSpeed = std::string(s.name) == "milx_basin.png" ? 1.0f : 0.0f;
            buildDynamicBoxes();
            glm::vec3 front = frontFrom(s.yaw, s.pitch);
            renderFrame(s.eye, front, 0.0f, s.time);
            glFinish();
            std::string path = dir + "/" + s.name;
            saveScreenshot(path.c_str(), gWidth, gHeight);
            GLenum e = glGetError();
            if (e != GL_NO_ERROR) std::fprintf(stderr, "[selftest] GL error 0x%04X on %s\n", e, s.name);

            if (shotIndex == 0 || shotIndex == 2) {
                const float probes[5][2] = {{0.5f, 0.8f}, {0.5f, 0.45f}, {0.5f, 0.15f}, {0.2f, 0.3f}, {0.8f, 0.3f}};
                glBindFramebuffer(GL_FRAMEBUFFER, gScene.fbo);
                for (int i = 0; i < 5; ++i) {
                    float px[4] = {0, 0, 0, 0};
                    glReadPixels((int)(probes[i][0] * gScene.w), (int)(probes[i][1] * gScene.h), 1, 1,
                                 GL_RGBA, GL_FLOAT, px);
                    std::printf("[selftest] %s scene probe (%.2f,%.2f) = %.3f %.3f %.3f\n",
                                s.name, probes[i][0], probes[i][1], px[0], px[1], px[2]);
                }
                glBindFramebuffer(GL_FRAMEBUFFER, 0);
            }
            ++shotIndex;
            ++shotCounter;
        }
        // Rough frame cost for the first view.
        glFinish();
        float t0 = (float)glfwGetTime();
        const int benchFrames = 40;
        for (int i = 0; i < benchFrames; ++i) {
            renderFrame(shots[0].eye, frontFrom(shots[0].yaw, shots[0].pitch), 0.0f, 20.0f + i * 0.016f);
        }
        glFinish();
        float t1 = (float)glfwGetTime();
        std::printf("[selftest] %.2f ms per frame at %dx%d (%.0f fps)\n",
                    (t1 - t0) * 1000.0f / benchFrames, gWidth, gHeight,
                    benchFrames / std::max(t1 - t0, 1e-4f));

        // Menu screen and the other two maps.
        loadMap(MAP_POOL);
        bool poolAssetExpected = std::filesystem::exists("assets/maps/poolrooms.glb");
        bool poolLayoutExpected = std::filesystem::exists("assets/maps/poolrooms.layout");
        bool poolWallBlocks = gAssetScene.loaded && !gAssetCollisionBoxes.empty() &&
                              blockedAt(80.0f, 0.0f, 18.0f);
        bool poolSpawnOpen = !blockedAt(gWorld.spawn.x, gWorld.spawn.z, 0.0f);
        bool poolCollisionProxyOk = poolWallBlocks && poolSpawnOpen;
        std::printf("[selftest] Poolrooms collision proxies=%d count=%zu spawnOpen=%d eastWall=%d\n",
                    (int)poolCollisionProxyOk, gAssetCollisionBoxes.size(),
                    (int)poolSpawnOpen, (int)poolWallBlocks);
        bool poolAssetOk = (!poolAssetExpected && !poolLayoutExpected) ||
                           (gAssetScene.loaded && !gAssetScene.primitives.empty());
        if (poolLayoutExpected) {
            poolAssetOk = poolAssetOk && gAssetScene.primitives.size() > 100 &&
                          gAssetScene.boundsMax.x - gAssetScene.boundsMin.x > 120.0f &&
                          gAssetScene.boundsMax.z - gAssetScene.boundsMin.z > 50.0f;
        }
        std::printf("[selftest] imported Poolrooms scene=%d primitives=%zu\n",
                    (int)poolAssetOk, gAssetScene.primitives.size());
        gMenu.screen = SCR_MAIN;
        gMenu.map = MAP_POOL;
        const glm::vec3 menuEye = gWorld.spawn;
        const glm::vec3 menuFront = frontFrom(gWorld.spawnYaw * 57.2958f - 21.0f, -8.0f);
        renderFrame(menuEye, menuFront, 0.0f, 3.0f);
        glFinish();
        saveScreenshot((dir + "/milx_menu.png").c_str(), gWidth, gHeight);
        gMenu.screen = SCR_SETTINGS;
        renderFrame(menuEye, menuFront, 0.0f, 3.0f);
        glFinish();
        saveScreenshot((dir + "/milx_settings.png").c_str(), gWidth, gHeight);
        gMenu.screen = SCR_CONTROLS;
        renderFrame(menuEye, menuFront, 0.0f, 3.0f);
        glFinish();
        saveScreenshot((dir + "/milx_controls.png").c_str(), gWidth, gHeight);
        gMenu.screen = SCR_PAUSE;
        gMenu.pauseStats = "THE BACKROOMS  /  00:00:00\nPARTS 0/8  /  HEALTH 100";
        renderFrame(menuEye, menuFront, 0.0f, 3.0f);
        glFinish();
        saveScreenshot((dir + "/milx_pause.png").c_str(), gWidth, gHeight);
        gMenu.screen = SCR_DEAD;
        gMenu.cause = "THE WAILER FOUND YOU IN THE HALL.";
        gMenu.stats = "TIME 00:00:00  /  PARTS 0/8";
        renderFrame(menuEye, menuFront, 0.0f, 3.0f);
        glFinish();
        saveScreenshot((dir + "/milx_dead.png").c_str(), gWidth, gHeight);
        gMenu.screen = SCR_WON;
        gMenu.stats = "LOCATION: THE BACKROOMS - TIME: 00:00:00\nPARTS: 8/8 - STANDARD";
        renderFrame(menuEye, menuFront, 0.0f, 3.0f);
        glFinish();
        saveScreenshot((dir + "/milx_won.png").c_str(), gWidth, gHeight);
        gMenu.screen = SCR_PLAY;
        for (int m = 1; m < MAP_COUNT; ++m) {
            loadMap(m);
            glm::vec3 me = gWorld.spawn;
            glm::vec3 mf = frontFrom(gWorld.spawnYaw * 57.2958f, 0.0f);
            renderFrame(me, mf, 0.0f, 5.0f);
            glFinish();
            saveScreenshot((dir + "/milx_map" + std::to_string(m) + ".png").c_str(), gWidth, gHeight);
            if (m == MAP_POOL || m == MAP_NEIGHBORHOOD) {
                glFinish();
                float n0 = (float)glfwGetTime();
                for (int i = 0; i < 30; ++i) renderFrame(me, mf, 0.0f, 20.0f + i * 0.016f);
                glFinish();
                float n1 = (float)glfwGetTime();
                std::printf("[selftest] %s %.2f ms per frame (%.0f fps)\n",
                            m == MAP_POOL ? "pool" : "neighborhood",
                            (n1 - n0) * 1000.0f / 30.0f, 30.0f / std::max(n1 - n0, 1e-4f));
            }
        }
        // Restore the Backrooms scene for the rule checks.
        gMenu.screen = SCR_PLAY;
        loadMap(MAP_BACKROOMS);
        bool backroomsAssetExpected = std::filesystem::exists("assets/maps/backrooms.glb");
        bool backroomsLayoutExpected = std::filesystem::exists("assets/maps/backrooms.layout");
        bool backroomsWallBlocks = gAssetScene.loaded && !gAssetCollisionBoxes.empty() &&
                                   blockedAt(-24.0f, 0.0f, 0.0f);
        bool backroomsSpawnOpen = !blockedAt(gWorld.spawn.x, gWorld.spawn.z, 0.0f);
        bool backroomsCollisionProxyOk = backroomsWallBlocks && backroomsSpawnOpen;
        std::printf("[selftest] Backrooms collision proxies=%d count=%zu spawnOpen=%d wall=%d\n",
                    (int)backroomsCollisionProxyOk, gAssetCollisionBoxes.size(),
                    (int)backroomsSpawnOpen, (int)backroomsWallBlocks);
        bool backroomsAssetOk = (!backroomsAssetExpected && !backroomsLayoutExpected) ||
                                (gAssetScene.loaded && !gAssetScene.primitives.empty());
        if (backroomsLayoutExpected) {
            backroomsAssetOk = backroomsAssetOk && gAssetScene.primitives.size() > 150 &&
                               gAssetScene.boundsMax.x - gAssetScene.boundsMin.x > 58.0f &&
                               gAssetScene.boundsMax.z - gAssetScene.boundsMin.z > 26.0f;
        }
        std::printf("[selftest] imported Backrooms scene=%d primitives=%zu\n",
                    (int)backroomsAssetOk, gAssetScene.primitives.size());

        // Game rules that do not need interactive play.
        auto noBlock = [](float, float, float) { return false; };
        gGame.reset(gWorld);
        glm::vec3 partEye = gGame.partPos[0] + glm::vec3(0.0f, 1.70f, 0.0f);
        gGame.update(0.016f, partEye, glm::vec3(0.0f, 0.0f, -1.0f), gSettings, noBlock);
        bool pickupOk = gGame.parts == 1;

        gGame.reset(gWorld);
        gGame.entities.clear();
        Entity stalker;
        stalker.kind = 1;
        gGame.entities.push_back(stalker);
        float hpBefore = gGame.health;
        gGame.update(0.5f, glm::vec3(0.0f, 1.70f, 0.90f), glm::vec3(0.0f, 0.0f, -1.0f), gSettings, noBlock);
        bool watchedHurt = gGame.health < hpBefore && !gGame.entities.empty() && gGame.entities[0].frozen > 0.85f;

        World poolMap = buildWorld(MAP_POOL);
        World savedCollisionWorld = gWorld;
        Box savedCollisionDoor = gDoorBox;
        gWorld = poolMap;
        gDoorBox.collide = false;
        gDynamic.clear();
        bool importedSceneForBasinTest = gAssetScene.loaded;
        gAssetScene.loaded = false;

        // The shallow shelf remains traversable at the intended wading height.
        bool leaveBasin = !blockedAt(12.20f, 0.0f, -0.50f);
        // The far basin is a real deep-water zone, not a walkable dry floor.
        float deepFloor = poolMap.floorAt(29.75f, 5.00f);
        bool deepBasinOk = poolMap.waterAt(29.75f, 5.00f) && deepFloor < -2.5f;
        std::printf("[selftest] pool shelf=%d deepBasin=%d floor=%.2f\n",
                    (int)leaveBasin, (int)deepBasinOk, deepFloor);

        gWorld = savedCollisionWorld;
        gDoorBox = savedCollisionDoor;
        gAssetScene.loaded = importedSceneForBasinTest;
        buildDynamicBoxes();

        std::printf("[selftest] blockers: wall=%d curb=%d rim=%d boxes=%zu\n",
                    (int)blockedAt(0.0f, -14.6f, 0.0f), (int)blockedAt(29.75f, 5.00f, 0.0f),
                    (int)blockedAt(11.92f, 0.0f, -0.50f), gWorld.boxes.size());
        // The win trigger sits at x = 4.65 inside the vestibule; it must be open floor.
        bool exitReachable = !blockedAt(4.90f, 0.0f, 0.0f);

        // A short synthetic divider keeps this path test deterministic: a
        // creature must back off, flank the wall end, then reach the player.
        World savedPathWorld = gWorld;
        Box savedPathDoor = gDoorBox;
        bool importedSceneForPathTest = gAssetScene.loaded;
        gAssetScene.loaded = false;
        World pathWorld = gWorld;
        pathWorld.boxes.erase(std::remove_if(pathWorld.boxes.begin(), pathWorld.boxes.end(),
            [](const Box& b) {
                return b.collide && std::fabs(b.pos.x - 6.0f) < 0.20f && b.scale.z > 20.0f;
            }), pathWorld.boxes.end());
        Box pathBarrier;
        pathBarrier.pos = {6.0f, 1.22f, 0.0f};
        pathBarrier.scale = {0.18f, 2.44f, 1.8f};
        pathBarrier.collide = true;
        pathWorld.blockers.push_back(pathBarrier);
        gWorld = pathWorld;
        gDoorBox.collide = false;
        gDynamic.clear();
        gGame.reset(gWorld);
        gGame.entities.clear();
        Entity runner;
        runner.pos = glm::vec3(5.45f, 0.0f, 0.0f);
        runner.phase = 0.0f;
        gGame.entities.push_back(runner);
        auto worldBlocked = [](float x, float z, float f) { return blockedAt(x, z, f); };
        for (int i = 0; i < 180; ++i) {
            gGame.update(0.05f, glm::vec3(8.50f, 1.70f, 0.0f), glm::vec3(1.0f, 0.0f, 0.0f), gSettings, worldBlocked);
        }
        glm::vec3 runnerFinal = gGame.entities.empty() ? glm::vec3(0.0f) : gGame.entities[0].pos;
        bool slideOk = runnerFinal.x > 6.2f;
        gWorld = savedPathWorld;
        gDoorBox = savedPathDoor;
        gAssetScene.loaded = importedSceneForPathTest;
        buildDynamicBoxes();

        // 3D monsters: meshes uploaded, joints finite, animation moves the rig.
        bool meshOk = gMonsters.mesh[0].count > 0 && gMonsters.mesh[1].count > 0 && gMonsters.skin != 0;
        gGame.reset(gWorld);
        updateRigs(0.016f);
        bool rigOk = gRigs.size() == gGame.entities.size() && !gRigs.empty();
        glm::vec3 headBefore(0.0f);
        if (rigOk) headBefore = glm::vec3(gRigs[0].part[monsters::N_HEAD][3]);
        for (int i = 0; i < 20; ++i) updateRigs(0.05f);
        bool animOk = rigOk && glm::length(glm::vec3(gRigs[0].part[monsters::N_HEAD][3]) - headBefore) > 1e-4f;
        bool finiteOk = rigOk;
        for (const auto& r : gRigs) {
            for (int i = 0; i < monsters::MAX_NODES; ++i) {
                for (int c = 0; c < 4; ++c) {
                    if (!std::isfinite(r.part[i][c].x) || !std::isfinite(r.part[i][c].w)) finiteOk = false;
                }
            }
        }

        // All three maps build with parts, batteries and monsters.
        World hoodMap = buildWorld(MAP_NEIGHBORHOOD);
        World savedWorld = gWorld;
        Box savedDoor = gDoorBox;
        gWorld = poolMap;
        gDoorBox.collide = false;
        bool importedSceneForLegacyPoolTest = gAssetScene.loaded;
        gAssetScene.loaded = false;
        bool poolWestWall = blockedAt(-46.0f, 0.0f, 0.0f);
        bool poolEastWall = blockedAt(80.0f, -12.0f, 0.0f);
        bool poolNorthWall = blockedAt(0.0f, -26.0f, 0.0f);
        bool poolSouthWall = blockedAt(0.0f, 26.0f, 0.0f);
        bool poolNorthEdge = blockedAt(0.0f, -14.0f, 0.0f);
        bool poolSouthEdge = blockedAt(0.0f, 14.0f, 0.0f);
        bool poolEastEdge = blockedAt(34.0f, 0.0f, 0.0f);
        bool poolRoomOpen = !blockedAt(17.0f, 23.8f, 0.0f);
        bool poolRampOpen = !blockedAt(-35.0f, 0.0f, -0.4f);
        bool lazyRiverWorks = poolMap.waterAt(0.0f, 20.0f) &&
                              std::fabs(poolMap.floorAt(0.0f, 20.0f) + 1.2f) < 0.01f;
        bool poolCollisionOk = poolWestWall && poolEastWall && poolNorthWall && poolSouthWall &&
                               poolNorthEdge && poolSouthEdge && poolEastEdge && poolRoomOpen &&
                               poolRampOpen && lazyRiverWorks;
        gWorld = savedWorld;
        gDoorBox = savedDoor;
        gAssetScene.loaded = importedSceneForLegacyPoolTest;
        bool mapsOk = poolMap.boxes.size() > 50 && hoodMap.boxes.size() > 200 &&
                      hoodMap.stars.size() > 50 && hoodMap.partSpots.size() == 8 &&
                      hoodMap.monsterSpots.size() == 2 && hoodMap.hasWater == false;
        // The menu builds a full batch of text and buttons on two screens.
        gMenu.screen = SCR_MAIN;
        gMenu.map = 0;
        gMenu.clicked = false;
        gMenu.draw(gHud, (float)gWidth, (float)gHeight, gSettings);
        bool menuOk = gHud.verts.size() > 200;
        gHud.clear();
        gMenu.screen = SCR_SETTINGS;
        gMenu.draw(gHud, (float)gWidth, (float)gHeight, gSettings);
        menuOk = menuOk && gHud.verts.size() > 200;
        gHud.clear();
        gMenu.screen = SCR_CONTROLS;
        gMenu.draw(gHud, (float)gWidth, (float)gHeight, gSettings);
        menuOk = menuOk && gHud.verts.size() > 200;
        gHud.clear();
        gMenu.screen = SCR_PAUSE;
        gMenu.pauseStats = "THE BACKROOMS  /  00:00:00\nPARTS 0/8  /  HEALTH 100";
        gMenu.draw(gHud, (float)gWidth, (float)gHeight, gSettings);
        menuOk = menuOk && gHud.verts.size() > 200;
        gHud.clear();
        gMenu.screen = SCR_DEAD;
        gMenu.cause = "THE WAILER FOUND YOU IN THE HALL.";
        gMenu.stats = "TIME 00:00:00  /  PARTS 0/8";
        gMenu.draw(gHud, (float)gWidth, (float)gHeight, gSettings);
        menuOk = menuOk && gHud.verts.size() > 200;
        gHud.clear();
        gMenu.screen = SCR_WON;
        gMenu.stats = "LOCATION: THE BACKROOMS - TIME: 00:00:00\nPARTS: 8/8 - STANDARD";
        gMenu.draw(gHud, (float)gWidth, (float)gHeight, gSettings);
        menuOk = menuOk && gHud.verts.size() > 200;
        gHud.clear();
        gMenu.screen = SCR_PLAY;

        std::printf("[selftest] rules: pickup=%d watchedDamage=%d leaveBasin=%d deepBasin=%d exitOpen=%d slide=%d pos=(%.2f,%.2f)\n",
                    (int)pickupOk, (int)watchedHurt, (int)leaveBasin, (int)deepBasinOk,
                    (int)exitReachable, (int)slideOk, runnerFinal.x, runnerFinal.z);
        std::printf("[selftest] monsters: mesh=%d rig=%d anim=%d finite=%d\n",
                    (int)meshOk, (int)rigOk, (int)animOk, (int)finiteOk);
        std::printf("[selftest] pool collision=%d walls=%d%d%d%d edges=%d%d%d open=%d ramp=%d river=%d\\n",
                    (int)poolCollisionOk, (int)poolWestWall, (int)poolEastWall, (int)poolNorthWall,
                    (int)poolSouthWall, (int)poolNorthEdge, (int)poolSouthEdge, (int)poolEastEdge,
                    (int)poolRoomOpen, (int)poolRampOpen, (int)lazyRiverWorks);
        std::printf("[selftest] maps=%d menu=%d (pool %d boxes, hood %d boxes, %d stars)\\n",
                    (int)mapsOk, (int)menuOk, (int)poolMap.boxes.size(), (int)hoodMap.boxes.size(),
                    (int)hoodMap.stars.size());
        glm::mat4 cullProjection = glm::perspective(glm::radians(70.0f), 16.0f / 9.0f, 0.1f, 60.0f);
        glm::mat4 cullView = glm::lookAt(glm::vec3(0.0f), glm::vec3(0.0f, 0.0f, -1.0f),
                                         glm::vec3(0.0f, 1.0f, 0.0f));
        setRenderFrustum(cullProjection * cullView);
        Box cullVisible, cullHidden;
        cullVisible.pos = {0.0f, 0.0f, -5.0f};
        cullVisible.scale = glm::vec3(1.0f);
        cullHidden.pos = {100.0f, 0.0f, -5.0f};
        cullHidden.scale = glm::vec3(1.0f);
        bool frustumOk = boxInRenderFrustum(cullVisible) && !boxInRenderFrustum(cullHidden) &&
                         sphereInRenderFrustum(glm::vec3(0.0f, 0.0f, -4.0f), 0.5f);

        asset::Scene importTest;
        std::string importError;
        bool importLoaded = importTest.load("tests/assets/triangle.glb", importError);
        bool assetImportOk = importLoaded && importTest.primitives.size() == 1 &&
                             importTest.materials.size() == 2 &&
                             importTest.primitives[0].material == 1 &&
                             std::fabs(importTest.boundsMin.x - 2.0f) < 0.001f &&
                             std::fabs(importTest.boundsMax.x - 3.0f) < 0.001f &&
                             std::fabs(importTest.materials[1].baseColor.r - 0.8f) < 0.001f;
        std::printf("[selftest] glTF import=%d primitives=%zu materials=%zu error=%s\n",
                    (int)assetImportOk, importTest.primitives.size(), importTest.materials.size(),
                    importError.c_str());
        importTest.destroy();

        asset::Scene layoutTest;
        std::string layoutError;
        bool layoutLoaded = layoutTest.loadLayout("tests/assets/triangle.layout", layoutError);
        bool modularLayoutOk = layoutLoaded && layoutTest.primitives.size() == 2 &&
                               layoutTest.primitives[0].vao == layoutTest.primitives[1].vao &&
                               layoutTest.primitives[0].ownsGpu && !layoutTest.primitives[1].ownsGpu &&
                               std::fabs(layoutTest.boundsMin.x - 2.0f) < 0.001f &&
                               std::fabs(layoutTest.boundsMin.z + 3.0f) < 0.001f &&
                               std::fabs(layoutTest.boundsMax.z) < 0.001f;
        std::printf("[selftest] modular layout=%d instances=%zu sharedGPU=%d error=%s\n",
                    (int)modularLayoutOk, layoutTest.primitives.size(),
                    layoutTest.primitives.size() == 2 && layoutTest.primitives[0].vao == layoutTest.primitives[1].vao,
                    layoutError.c_str());
        layoutTest.destroy();

        bool rulesOk = pickupOk && watchedHurt && leaveBasin && deepBasinOk && exitReachable && slideOk &&
                       meshOk && rigOk && animOk && finiteOk && mapsOk && poolCollisionOk && menuOk &&
                       frustumOk && assetImportOk && modularLayoutOk && poolAssetOk && backroomsAssetOk &&
                       poolCollisionProxyOk && backroomsCollisionProxyOk;
        std::printf("[selftest] %s\n", rulesOk ? "OK" : "RULE CHECKS FAILED");
        glDeleteTextures(1, &gFontTex);
        glDeleteTextures(1, &gGlowTex);
        gViewmodelMesh.destroy();
        gMonsters.destroy();
        glDeleteBuffers(1, &gSpriteVBO);
        glDeleteVertexArrays(1, &gSpriteVAO);
        glfwDestroyWindow(gWindow);
        glfwTerminate();
        return rulesOk ? 0 : 1;
    }

    gAudio.init();
    gAudio.setVolume((int)std::round(gSettings.vol));
    gMenu.screen = SCR_MAIN;
    gCaptured = false;
    glfwSetInputMode(gWindow, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
    std::printf("Controls: WASD move | mouse look | Shift sprint | E use | F flashlight | M mute | R reset | -/= render scale | Esc pause\n");
    std::printf("Choose a location, then find 8 fuse parts and reach the exit.\n");

    gLastFrame = (float)glfwGetTime();
    while (!glfwWindowShouldClose(gWindow)) {
        float now = (float)glfwGetTime();
        gDelta = std::min(now - gLastFrame, 0.05f);
        gLastFrame = now;
        gTime = now;
        gFps = gFps * 0.9f + (1.0f / std::max(gDelta, 1e-4f)) * 0.1f;
        gMenu.toastTimer = std::max(0.0f, gMenu.toastTimer - gDelta);
        gMenu.fade = std::max(0.0f, gMenu.fade - gDelta * 3.5f);

        if (gMenu.action != ACT_NONE) {
            int act = gMenu.action;
            gMenu.action = ACT_NONE;
            if (act == ACT_PLAY) {
                gSettings.renderScale = gRenderScale;
                gSettings.save();
                if (gMenu.map != gMap) loadMap(gMenu.map);
                else resetRunState();
                setScreen(SCR_PLAY);
            } else if (act == ACT_NEXT_MAP) {
                gMenu.map = (gMenu.map + 1) % MAP_COUNT;
                loadMap(gMenu.map);
            } else if (act == ACT_MAP) {
                if (gMenu.map != gMap) loadMap(gMenu.map);
            } else if (act == ACT_SETTINGS) {
                gMenu.back = gMenu.screen;
                setScreen(SCR_SETTINGS);
            } else if (act == ACT_CONTROLS) {
                gMenu.back = gMenu.screen;
                setScreen(SCR_CONTROLS);
            } else if (act == ACT_CREDITS) {
                gMenu.back = gMenu.screen;
                setScreen(SCR_CREDITS);
            } else if (act == ACT_BACK) {
                gSettings.renderScale = gRenderScale;
                gSettings.save();
                setScreen(gMenu.back);
            } else if (act == ACT_RESUME) {
                setScreen(SCR_PLAY);
            } else if (act == ACT_RESTART) {
                startRun();
            } else if (act == ACT_MENU) {
                resetRunState();
                gMenu.map = gMap;
                setScreen(SCR_MAIN);
            } else if (act == ACT_QUIT) {
                glfwSetWindowShouldClose(gWindow, 1);
            } else if (act == ACT_SETTING) {
                if (gSettings.profile != gLastProfile) {
                    gLastProfile = gSettings.profile;
                    if (gSettings.profile < 3) gSettings.applyProfile(gSettings.profile);
                }
                bool qualityChanged = gSettings.quality != gLastQuality;
                gLastQuality = gSettings.quality;
                applySettings(qualityChanged);
                gSettings.renderScale = gRenderScale;
                gSettings.save();
            } else if (act == ACT_RESET_SETTINGS) {
                gSettings = Settings{};
                gLastProfile = gSettings.profile;
                gLastQuality = gSettings.quality;
                gRenderScale = 1.0f;
                applySettings(true);
                gSettings.save();
                gMenu.toast = "SETTINGS RESET";
                gMenu.toastTimer = 2.2f;
            }
        }

        // Auto resolution keeps the frame rate near the target.
        gFrameAvg = gFrameAvg * 0.95f + gDelta * 1000.0f * 0.05f;
        gAutoTimer += gDelta;
        if (gSettings.autoRes && gMenu.screen == SCR_PLAY && gAutoTimer > 2.0f) {
            gAutoTimer = 0.0f;
            QualityPreset q = qualityPreset(gSettings.quality);
            if (gFrameAvg > 22.0f && gRenderScale > 0.55f) {
                gRenderScale = std::max(0.55f, gRenderScale - 0.05f);
                recreateTargets();
            } else if (gFrameAvg < 12.0f && gRenderScale < q.maxScale) {
                gRenderScale = std::min(q.maxScale, gRenderScale + 0.05f);
                recreateTargets();
            }
        }

        updatePlayer(gDelta);
        glm::vec3 front = frontFrom(gYaw, gPitch);
        if (gMenu.screen == SCR_MAIN) {
            glm::vec3 spawnFront = frontFrom(gWorld.spawnYaw * 57.2958f, 0.0f);
            float dolly = 0.38f + 0.36f * std::sin(gTime * 0.11f);
            gEye = gWorld.spawn + spawnFront * dolly;
            gEye.y = gWorld.spawn.y + std::sin(gTime * 0.37f) * 0.015f;
            gYaw = gWorld.spawnYaw * 57.2958f - 21.0f + std::sin(gTime * 0.083f) * 18.0f;
            gPitch = -8.0f + std::sin(gTime * 0.061f) * 0.45f;
            gRoll = std::sin(gTime * 0.05f) * 0.22f;
            front = frontFrom(gYaw, gPitch);
        }
        renderFrame(gEye + gCameraOffset, front, gRoll, gTime);
        glfwSwapBuffers(gWindow);
        glfwPollEvents();
    }

    gAudio.stop();
    gAssetScene.destroy();
    if (gAssetInstanceVBO) glDeleteBuffers(1, &gAssetInstanceVBO);
    glDeleteTextures(1, &gFontTex);
    glDeleteTextures(1, &gGlowTex);
    gViewmodelMesh.destroy();
    gMonsters.destroy();
    glDeleteBuffers(1, &gSpriteVBO);
    glDeleteVertexArrays(1, &gSpriteVAO);
    destroyRT(gScene);
    destroyRT(gRefl);
    destroyRT(gBloomA);
    destroyRT(gBloomB);
    destroyRT(gShadow);
    glDeleteBuffers(1, &gInstanceVBO);
    glDeleteBuffers(1, &gCubeVBO);
    glDeleteVertexArrays(1, &gCubeVAO);
    glDeleteBuffers(1, &gCylinderVBO);
    glDeleteVertexArrays(1, &gCylinderVAO);
    glDeleteBuffers(1, &gSphereVBO);
    glDeleteVertexArrays(1, &gSphereVAO);
    glDeleteBuffers(1, &gQuadVBO);
    glDeleteVertexArrays(1, &gQuadVAO);
    for (int i = 0; i < P_COUNT; ++i) glDeleteProgram(gProg[i]);
    gSettings.renderScale = gRenderScale;
    gSettings.save();
    glfwDestroyWindow(gWindow);
    glfwTerminate();
    return 0;
}
