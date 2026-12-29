#pragma once
// GLSL sources for MILXROOMS 0.9.0
namespace shaders {

// ------------------------------------------------------------------ sky ----
inline const char* SKY_VS = R"GLSL(
#version 330 core
layout(location=0) in vec2 aPos;
out vec2 vUV;
void main() {
    vUV = aPos * 0.5 + 0.5;
    gl_Position = vec4(aPos, 1.0, 1.0);
}
)GLSL";

inline const char* SKY_FS = R"GLSL(
#version 330 core
in vec2 vUV;
out vec4 FragColor;
uniform mat4 uInvViewProj;
uniform vec3 uCamPos;
uniform vec3 uZenith;
uniform vec3 uHorizon;
uniform vec3 uGround;
uniform float uTime;

float hash(vec2 p) {
    p = fract(p * vec2(443.897, 441.423));
    p += dot(p, p.yx + 19.19);
    return fract((p.x + p.y) * p.x);
}

void main() {
    vec4 p = uInvViewProj * vec4(vUV * 2.0 - 1.0, 1.0, 1.0);
    vec3 dir = normalize(p.xyz / p.w - uCamPos);
    float h = clamp(dir.y, -1.0, 1.0);
    float altitude = smoothstep(-0.10, 0.62, h);
    vec3 sky = mix(uHorizon, uZenith, altitude);
    sky = mix(uGround, sky, smoothstep(-0.10, 0.02, h));

    float horizonPath = exp(-abs(h + 0.025) * 8.5);
    vec3 atmosphericHaze = vec3(0.070, 0.086, 0.125) * horizonPath;
    sky = mix(sky, sky + atmosphericHaze, 0.44);

    vec3 moonDir = normalize(vec3(-80.0, 120.0, 150.0) - uCamPos);
    float moonCos = max(dot(dir, moonDir), 0.0);
    float moonHalo = pow(moonCos, 8.0);
    float moonGlow = pow(moonCos, 38.0);
    sky += vec3(0.034, 0.047, 0.078) * moonHalo;
    sky += vec3(0.090, 0.105, 0.145) * moonGlow;

    float band = sin(dir.x * 3.0 + uTime * 0.01) * sin(dir.z * 2.0 - uTime * 0.008);
    sky += vec3(0.018, 0.022, 0.032) * smoothstep(0.15, 0.7, h) * (0.5 + 0.5 * band);
    float dither = (hash(vUV * 1024.0) - 0.5) / 255.0;
    FragColor = vec4(sky + dither, 1.0);
}
)GLSL";

// ---------------------------------------------------------------- scene ----
inline const char* SCENE_VS = R"GLSL(
#version 330 core
layout(location=0) in vec3 aPos;
layout(location=1) in vec3 aNormal;
layout(location=2) in vec2 aUV;
layout(location=3) in mat4 aInstanceModel;
layout(location=7) in vec4 aInstanceColor;
layout(location=8) in vec4 aInstanceMaterial;
layout(location=9) in vec4 aInstanceExtra;

uniform mat4 uModel, uView, uProjection;
uniform vec3 uObjectColor;
uniform int uLayer;
uniform float uUVScale;
uniform float uRoughness;
uniform float uMetal;
uniform float uEmissive;
uniform float uInstanced;

out vec3 vWorld;
out vec3 vNormal;
out vec3 vObjectColor;
flat out int vLayer;
out float vUVScale;
out float vRoughness;
out float vMetal;
out float vEmissive;

void main() {
    bool instanced = uInstanced > 0.5;
    mat4 model = instanced ? aInstanceModel : uModel;
    vWorld = (model * vec4(aPos, 1.0)).xyz;
    vNormal = normalize(mat3(transpose(inverse(model))) * aNormal);
    vObjectColor = instanced ? aInstanceColor.rgb : uObjectColor;
    vLayer = instanced ? int(aInstanceMaterial.x + 0.5) : uLayer;
    vUVScale = instanced ? aInstanceMaterial.y : uUVScale;
    vRoughness = instanced ? aInstanceMaterial.z : uRoughness;
    vMetal = instanced ? aInstanceMaterial.w : uMetal;
    vEmissive = instanced ? aInstanceExtra.x : uEmissive;
    gl_Position = uProjection * uView * vec4(vWorld, 1.0);
}
)GLSL";

inline const char* SCENE_FS = R"GLSL(
#version 330 core
in vec3 vWorld;
in vec3 vNormal;
in vec3 vObjectColor;
flat in int vLayer;
in float vUVScale;
in float vRoughness;
in float vMetal;
in float vEmissive;
out vec4 FragColor;

uniform sampler2DArray uAlbedo;
uniform sampler2DArray uNormalTex;
uniform sampler2D uShadowMap;

uniform mat4 uLightSpace;
uniform vec3 uViewPos;
uniform vec3 uCameraDir;
uniform float uTime;
uniform float uFlashlightOn;
uniform float uWater;
uniform float uWaterLevel;
uniform float uPoolZone;
uniform vec4 uWaterBounds;
uniform sampler2D uRefl;
uniform float uHasRefl;
uniform vec2 uScreenSize;
uniform float uClipY;
uniform float uShadowOn;

uniform vec3 uLampPos[12];
uniform vec3 uLampColor[12];
uniform float uLampPower[12];
uniform int uLampCount;

uniform vec3 uFogColor;
uniform float uFogDensity;
uniform vec3 uAmbient;
uniform vec2 uPlayerPos;
uniform float uPlayerSpeed;

float shadowFactor(vec3 N) {
    if (uFlashlightOn < 0.04 || uShadowOn < 0.5) return 1.0;
    vec4 ls = uLightSpace * vec4(vWorld, 1.0);
    vec3 p = ls.xyz / ls.w * 0.5 + 0.5;
    if (p.z > 1.0 || p.x < 0.0 || p.x > 1.0 || p.y < 0.0 || p.y > 1.0) return 1.0;
    float ndl = clamp(dot(N, normalize(uViewPos - vWorld)), 0.0, 1.0);
    float bias = 0.0018 + 0.0060 * (1.0 - ndl);
    vec2 texel = 1.0 / vec2(textureSize(uShadowMap, 0));
    // Rotated 12 tap filter with a soft depth compare. This widens the penumbra
    // and removes the hard stair-step edge of a 3x3 binary test.
    float sum = 0.0;
    for (int i = 0; i < 12; ++i) {
        float fi = float(i);
        float a = fi * 2.39996323;
        float r = sqrt((fi + 0.5) / 12.0) * 2.6;
        vec2 o = vec2(cos(a), sin(a)) * r * texel;
        float d = texture(uShadowMap, p.xy + o).r;
        sum += smoothstep(-0.0026, 0.0026, (p.z - bias) - d);
    }
    return sum / 12.0;
}

float waterNoise(vec2 p) {
    vec2 i = floor(p);
    vec2 f = fract(p);
    f = f * f * (3.0 - 2.0 * f);
    float a = fract(sin(dot(i, vec2(127.1, 311.7))) * 43758.5453);
    float b = fract(sin(dot(i + vec2(1.0, 0.0), vec2(127.1, 311.7))) * 43758.5453);
    float c = fract(sin(dot(i + vec2(0.0, 1.0), vec2(127.1, 311.7))) * 43758.5453);
    float d = fract(sin(dot(i + vec2(1.0, 1.0), vec2(127.1, 311.7))) * 43758.5453);
    return mix(mix(a, b, f.x), mix(c, d, f.x), f.y);
}

vec4 waterShade(vec3 V) {
    vec2 worldXZ = vWorld.xz;
    float t = uTime;
    vec2 flowA = worldXZ * 0.72 + vec2(t * 0.055, -t * 0.038);
    vec2 flowB = worldXZ * 1.63 + vec2(-t * 0.082, t * 0.061);
    float nA = waterNoise(flowA);
    float nB = waterNoise(flowB);
    float nC = waterNoise(worldXZ * 3.8 + vec2(t * 0.14, -t * 0.11));
    vec3 N = normalize(vec3(
        0.040 * sin(vWorld.x * 0.78 + t * 0.34) + 0.022 * sin(vWorld.z * 1.52 - t * 0.51)
            + (nA - 0.5) * 0.075 + (nC - 0.5) * 0.026,
        1.0,
        0.038 * sin(vWorld.z * 0.72 + t * 0.31) + 0.020 * sin(vWorld.x * 1.31 + t * 0.47)
            + (nB - 0.5) * 0.072 + (nC - 0.5) * 0.024));

    vec2 toP = worldXZ - uPlayerPos;
    float pd = length(toP);
    float ringPhase = pd * 13.0 - t * 6.5;
    float ring = sin(ringPhase) * exp(-pd * 1.05) * clamp(uPlayerSpeed, 0.0, 2.5);
    N.xz += normalize(toP + vec2(0.001)) * ring * 0.075;
    N = normalize(N);

    float underwaterView = uViewPos.y < uWaterLevel ? 1.0 : 0.0;
    N = mix(N, -N, underwaterView);
    float ndv = clamp(dot(N, V), 0.0, 1.0);
    float fres = 0.020 + 0.980 * pow(1.0 - ndv, 5.0);

    vec4 bounds = uWaterBounds;
    vec2 edgeDist = min(worldXZ - bounds.xy, bounds.zw - worldXZ);
    float edgeDistance = max(0.0, min(edgeDist.x, edgeDist.y));
    float basinDepth = smoothstep(0.35, 7.5, edgeDistance);
    float shallow = 1.0 - basinDepth;
    vec3 shallowColor = vec3(0.045, 0.145, 0.132);
    vec3 deepColor = vec3(0.006, 0.035, 0.034);
    vec3 body = mix(shallowColor, deepColor, basinDepth);
    float viewDistance = length(uViewPos - vWorld);
    vec3 absorption = vec3(0.105, 0.043, 0.026);
    float underwaterAbsorb = 1.0 - exp(-viewDistance * absorption.r * 0.34);
    body = mix(body, vec3(0.006, 0.026, 0.030), underwaterView * clamp(underwaterAbsorb, 0.0, 0.92));

    vec3 refl = vec3(0.30, 0.42, 0.44);
    if (uHasRefl > 0.5) {
        vec2 suv = gl_FragCoord.xy / max(uScreenSize, vec2(1.0));
        vec2 texel = 1.0 / vec2(textureSize(uRefl, 0));
        vec2 distortion = N.xz * (0.010 + 0.004 * (1.0 - basinDepth));
        vec3 r0 = texture(uRefl, clamp(suv + distortion, vec2(0.002), vec2(0.998))).rgb;
        vec3 r1 = texture(uRefl, clamp(suv + distortion + vec2(texel.x * 2.0, 0.0), vec2(0.002), vec2(0.998))).rgb;
        vec3 r2 = texture(uRefl, clamp(suv + distortion + vec2(0.0, texel.y * 2.0), vec2(0.002), vec2(0.998))).rgb;
        refl = (r0 * 2.0 + r1 + r2) * 0.25;
    }

    float mirrorAmt = mix(clamp(0.22 + fres * 1.72, 0.0, 0.96), 0.035, underwaterView);
    vec3 col = mix(body, refl, mirrorAmt);
    float roughness = mix(0.16, 0.34, shallow);
    for (int i = 0; i < uLampCount; ++i) {
        vec3 toL = uLampPos[i] - vWorld;
        float d = max(length(toL), 0.001);
        vec3 H = normalize(toL / d + V);
        float spec = pow(max(dot(N, H), 0.0), mix(900.0, 180.0, roughness));
        float sheen = pow(max(dot(N, H), 0.0), 38.0);
        col += uLampColor[i] * uLampPower[i] * (spec * 0.32 + sheen * 0.045) / (1.0 + 0.075 * d * d);
    }

    if (uFlashlightOn > 0.02) {
        vec3 Hf = normalize(normalize(uCameraDir) + V);
        float fspec = pow(max(dot(N, Hf), 0.0), 180.0);
        col += vec3(0.78, 0.91, 0.94) * fspec * 0.42 * uFlashlightOn;
    }

    float edgeMask = 1.0 - smoothstep(0.0, 0.58, edgeDistance);
    float foamNoise = waterNoise(worldXZ * 5.4 + vec2(t * 0.18, -t * 0.13));
    float foam = edgeMask * smoothstep(0.34, 0.82, foamNoise + 0.22 * sin(worldXZ.x * 4.5 + worldXZ.y * 3.2 + t));
    float microFoam = smoothstep(0.76, 0.94, waterNoise(worldXZ * 12.0 + t * 0.23)) * edgeMask * 0.24;
    col = mix(col, vec3(0.72, 0.84, 0.83), clamp(foam * 0.48 + microFoam, 0.0, 0.58));

    float caustic = sin(worldXZ.x * 2.1 + t * 0.55) * sin(worldXZ.y * 2.5 - t * 0.48)
                  + sin((worldXZ.x + worldXZ.y) * 3.2 - t * 0.72);
    caustic = pow(max(caustic * 0.22 + 0.54, 0.0), 5.0);
    col += vec3(0.025, 0.085, 0.088) * caustic * (0.18 + 0.32 * basinDepth) * (1.0 - underwaterView);

    float alpha = mix(0.68, 0.97, clamp(fres * 1.55, 0.0, 1.0));
    alpha = mix(alpha, 0.94, underwaterView);
    alpha = clamp(alpha + foam * 0.10, 0.0, 1.0);
    return vec4(col, alpha);
}
float distributionGGX(float nDotH, float roughness) {
    float a = roughness * roughness;
    float a2 = a * a;
    float d = nDotH * nDotH * (a2 - 1.0) + 1.0;
    return a2 / max(3.14159265 * d * d, 0.0001);
}

float geometrySchlickGGX(float nDotV, float roughness) {
    float r = roughness + 1.0;
    float k = (r * r) * 0.125;
    return nDotV / max(nDotV * (1.0 - k) + k, 0.0001);
}

float geometrySmith(float nDotV, float nDotL, float roughness) {
    return geometrySchlickGGX(nDotV, roughness) * geometrySchlickGGX(nDotL, roughness);
}

vec3 fresnelSchlick(float cosTheta, vec3 f0) {
    return f0 + (1.0 - f0) * pow(clamp(1.0 - cosTheta, 0.0, 1.0), 5.0);
}

void main() {
    if (vWorld.y < uClipY) discard;   // reflection pass: drop everything under the water

    // Emissive ceiling diffusers.
    if (vEmissive > 0.5) {
        vec3 c = vObjectColor * (1.15 + 1.35 * vEmissive);
        float ripple = 0.965 + 0.035 * sin(vWorld.x * 11.0) * sin(vWorld.z * 9.0);
        FragColor = vec4(c * ripple, 1.0);
        return;
    }

    vec3 V = normalize(uViewPos - vWorld);

    if (uWater > 0.5) {
        vec4 wc = waterShade(V);
        if (any(isnan(wc))) FragColor = vec4(1.0, 0.0, 1.0, 1.0);
        else FragColor = wc;
        return;
    }

    // World-projected UVs so texture scale stays constant in metres on every face.
    vec3 baseN = normalize(vNormal);
    vec3 an = abs(baseN);
    vec2 uv;
    if (an.y > an.x && an.y > an.z)      uv = vWorld.xz;
    else if (an.x > an.z)                uv = vWorld.zy;
    else                                 uv = vWorld.xy;
    uv *= vUVScale;

    vec3 albedo = texture(uAlbedo, vec3(uv, float(vLayer))).rgb * vObjectColor;

    // Dirt band and a darker skirting board along the bottom of vertical surfaces.
    if (an.y < 0.5) {
        float band = clamp(vWorld.y / 0.85, 0.0, 1.0);
        albedo *= mix(0.78, 1.0, band);
        float skirt = 1.0 - smoothstep(0.10, 0.13, vWorld.y);
        albedo = mix(albedo, albedo * 0.62 + vec3(0.018, 0.016, 0.012), skirt * 0.85);
    }

    // Tangent frame from screen derivatives; robust for any box face.
    vec3 dp1 = dFdx(vWorld);
    vec3 dp2 = dFdy(vWorld);
    vec2 d1 = dFdx(uv);
    vec2 d2 = dFdy(uv);
    vec3 Traw = dp1 * d2.y - dp2 * d1.y;
    vec3 T = Traw - baseN * dot(baseN, Traw);
    vec3 helper = (abs(baseN.y) > 0.9) ? vec3(0.0, 0.0, 1.0) : vec3(0.0, 1.0, 0.0);
    if (dot(T, T) < 1e-8) T = cross(baseN, helper);
    if (dot(T, T) < 1e-8) T = vec3(1.0, 0.0, 0.0);
    T = normalize(T);
    vec3 B = cross(baseN, T);
    vec3 nTex = texture(uNormalTex, vec3(uv, float(vLayer))).xyz * 2.0 - 1.0;
    vec3 N = normalize(mat3(T, B, baseN) * vec3(nTex.xy * 0.62, nTex.z));

    float rough = clamp(vRoughness, 0.08, 1.0);
    float gloss = pow(clamp(1.0 - rough, 0.0, 1.0), 2.0);
    float metal = clamp(vMetal, 0.0, 1.0);
    vec3 f0 = mix(vec3(0.04), albedo, metal);
    vec3 specTint = mix(vec3(1.0), albedo, metal);

    vec3 ambient = uAmbient;
    vec3 lighting = albedo * ambient;
    vec3 bounce = mix(vec3(0.55, 0.50, 0.37), vec3(0.42, 0.39, 0.25), uPoolZone);
    lighting += albedo * bounce * clamp(-N.y, 0.0, 1.0);
    lighting += albedo * mix(vec3(0.075, 0.070, 0.055), vec3(0.12, 0.105, 0.065), uPoolZone) * clamp(N.y, 0.0, 1.0);

    float viewDistance = length(vWorld - uViewPos);
    float heightFog = 0.78 + 0.22 * exp(-max(vWorld.y - 0.15, 0.0) * 0.22);
    float fogAmount = 1.0 - exp(-uFogDensity * heightFog * viewDistance);
    vec3 fogScatter = vec3(0.0);
    float nDotV = max(dot(N, V), 0.001);
    for (int i = 0; i < uLampCount; ++i) {
        vec3 toL = uLampPos[i] - vWorld;
        float d = max(length(toL), 0.001);
        vec3 L = toL / d;
        float att = uLampPower[i] / (1.0 + 0.30 * d + 0.80 * d * d);
        float nDotL = max(dot(N, L), 0.0);
        vec3 H = normalize(L + V);
        float nDotH = max(dot(N, H), 0.0);
        float vDotH = max(dot(V, H), 0.0);
        float D = distributionGGX(nDotH, rough);
        float G = geometrySmith(nDotV, nDotL, rough);
        vec3 F = fresnelSchlick(vDotH, f0);
        vec3 specular = (D * G * F) / max(4.0 * nDotV * nDotL, 0.001);
        vec3 diffuse = (1.0 - F) * (1.0 - metal) * albedo * 0.31830989;
        vec3 radiance = uLampColor[i] * att;
        lighting += (diffuse + specular) * radiance * nDotL;
        lighting += albedo * (dot(N, L) * 0.35 + 0.65) * radiance * 0.10;

        float phaseCos = clamp(dot(L, V), -1.0, 1.0);
        float phaseG = 0.42;
        float phaseDenom = max(1.0 + phaseG * phaseG - 2.0 * phaseG * phaseCos, 0.08);
        float phase = (1.0 - phaseG * phaseG) / (12.56637 * pow(phaseDenom, 1.5));
        fogScatter += radiance * phase * fogAmount * 0.85;
    }

    if (uHasRefl > 0.5 && uPoolZone > 0.5 && baseN.y > 0.82 &&
        vWorld.y > uWaterLevel + 0.02 && vWorld.y < 0.08 && vRoughness < 0.48) {
        vec2 suv = gl_FragCoord.xy / max(uScreenSize, vec2(1.0));
        vec2 ripple = N.xz * (0.0018 + vRoughness * 0.0025);
        vec3 reflectedRoom = texture(uRefl, clamp(suv + ripple, vec2(0.002), vec2(0.998))).rgb;
        float wetReflect = clamp((0.50 - vRoughness) * 0.62, 0.0, 0.28);
        float viewFresnel = pow(1.0 - clamp(dot(N, V), 0.0, 1.0), 3.0);
        lighting = mix(lighting, reflectedRoom, wetReflect * (0.68 + viewFresnel * 0.32));
    }

    if (uFlashlightOn > 0.02) {
        vec3 toP = vWorld - uViewPos;
        float d = max(length(toP), 0.001);
        vec3 ray = toP / d;
        float cosA = dot(normalize(uCameraDir), ray);
        float cone = 1.0 - smoothstep(0.72, 0.955, cosA);
        if (cone > 0.001) {
            float att = 1.0 / (1.0 + 0.22 * d + 0.075 * d * d);
            float ndl = max(dot(N, -ray), 0.0);
            float sh = shadowFactor(N);
            lighting += albedo * ndl * cone * att * sh * vec3(1.0, 0.96, 0.87) * 6.5 * uFlashlightOn;
            vec3 H = normalize(-ray + V);
            float spec = pow(max(dot(N, H), 0.0), 170.0);
            lighting += specTint * spec * cone * att * sh * 0.85 * uFlashlightOn;
        }
    }

    // Animated caustics on submerged pool surfaces.
    if (uPoolZone > 0.5 && vWorld.y < uWaterLevel + 0.02) {
        vec2 q = vWorld.xz * 2.4;
        float c = sin(q.x * 2.1 + uTime * 0.85) * sin(q.y * 2.4 - uTime * 0.70)
                + sin(q.x * 3.7 - uTime * 0.55) * sin(q.y * 3.1 + uTime * 0.95)
                + sin((q.x + q.y) * 1.7 - uTime * 1.20);
        c = pow(max(c * 0.24 + 0.52, 0.0), 4.0);
        float depthFade = clamp((uWaterLevel - vWorld.y) * 2.2, 0.0, 1.0);
        lighting += albedo * vec3(0.52, 0.84, 0.90) * c * 1.55 * (0.35 + 0.65 * depthFade);
    }

    float fogNoise = waterNoise(vWorld.xz * 0.055 + vec2(uTime * 0.012, -uTime * 0.009));
    float fog = clamp(fogAmount * mix(0.92, 1.08, fogNoise), 0.0, 0.965);
    vec3 color = mix(lighting, uFogColor, fog);
    color += fogScatter * (0.22 + fog * 0.78);

    if (any(isnan(vec4(color, 1.0)))) color = uFogColor;
    FragColor = vec4(color, 1.0);
}
)GLSL";

// --------------------------------------------------------------- monsters ---
inline const char* MONSTER_VS = R"GLSL(
#version 330 core
layout(location=0) in vec3 aPos;
layout(location=1) in vec3 aNormal;
layout(location=2) in vec2 aUV;
layout(location=3) in float aPart;
layout(location=4) in float aGlow;

uniform mat4 uModel, uView, uProjection;
uniform mat4 uPart[32];

out vec3 vWorld;
out vec3 vNormal;
out vec2 vUV;
out float vGlow;
out float vPart;

void main() {
    mat4 m = uModel * uPart[int(aPart + 0.5)];
    vec4 world = m * vec4(aPos, 1.0);
    vWorld = world.xyz;
    vNormal = normalize(mat3(m) * aNormal);
    vUV = aUV;
    vGlow = aGlow;
    vPart = aPart;
    gl_Position = uProjection * uView * world;
}
)GLSL";

inline const char* MONSTER_FS = R"GLSL(
#version 330 core
in vec3 vWorld;
in vec3 vNormal;
in vec2 vUV;
in float vGlow;
in float vPart;
out vec4 FragColor;

uniform sampler2D uSkin;
uniform sampler2D uFace;
uniform sampler2D uShadowMap;
uniform float uFaceEnabled;
uniform mat4 uLightSpace;
uniform vec3 uViewPos;
uniform vec3 uCameraDir;
uniform vec3 uTint;
uniform vec3 uEyeColor;
uniform vec3 uFogColor;
uniform float uFogDensity;
uniform vec3 uAmbient;
uniform float uFlashlightOn;
uniform float uClipY;
uniform float uShadowOn;
uniform float uTime;
uniform vec3 uLampPos[12];
uniform vec3 uLampColor[12];
uniform float uLampPower[12];
uniform int uLampCount;

float shadowFactor(vec3 N) {
    if (uFlashlightOn < 0.04 || uShadowOn < 0.5) return 1.0;
    vec4 ls = uLightSpace * vec4(vWorld, 1.0);
    vec3 p = ls.xyz / ls.w * 0.5 + 0.5;
    if (p.z > 1.0 || p.x < 0.0 || p.x > 1.0 || p.y < 0.0 || p.y > 1.0) return 1.0;
    float ndl = clamp(dot(N, normalize(uViewPos - vWorld)), 0.0, 1.0);
    float bias = 0.0018 + 0.0060 * (1.0 - ndl);
    vec2 texel = 1.0 / vec2(textureSize(uShadowMap, 0));
    float sum = 0.0;
    for (int i = 0; i < 12; ++i) {
        float fi = float(i);
        float a = fi * 2.39996323;
        float r = sqrt((fi + 0.5) / 12.0) * 2.6;
        vec2 o = vec2(cos(a), sin(a)) * r * texel;
        float d = texture(uShadowMap, p.xy + o).r;
        sum += smoothstep(-0.0026, 0.0026, (p.z - bias) - d);
    }
    return sum / 12.0;
}

void main() {
    if (vWorld.y < uClipY) discard;

    vec3 N = normalize(vNormal);
    float h0 = texture(uSkin, vUV * 6.0).r;
    float hx = texture(uSkin, vUV * 6.0 + vec2(0.002, 0.0)).r;
    float hy = texture(uSkin, vUV * 6.0 + vec2(0.0, 0.002)).r;
    N = normalize(N + vec3(h0 - hx, h0 - hy, 0.0) * 1.6);
    vec3 V = normalize(uViewPos - vWorld);
    vec3 albedo = texture(uSkin, vUV * vec2(2.0, 2.0)).rgb * uTint;
    if (vPart > 3.5 && vPart < 4.5 && vGlow < 0.5 && uFaceEnabled > 0.5) {
        float maskU = smoothstep(0.145, 0.175, vUV.x) * (1.0 - smoothstep(0.325, 0.355, vUV.x));
        float maskV = smoothstep(0.07, 0.11, vUV.y) * (1.0 - smoothstep(0.89, 0.93, vUV.y));
        vec2 faceUV = vec2((vUV.x - 0.15) / 0.20, (vUV.y - 0.08) / 0.84);
        float faceTone = texture(uFace, clamp(faceUV, vec2(0.0), vec2(1.0))).r;
        vec3 faceAlbedo = vec3(faceTone * 0.96 + 0.018) * uTint;
        albedo = mix(albedo, faceAlbedo, maskU * maskV);
    }
    if (vGlow > 2.5) albedo = vec3(0.80, 0.76, 0.64);
    else if (vGlow > 1.5) albedo = vec3(0.045, 0.018, 0.016);

    vec3 lighting = albedo * uAmbient;
    for (int i = 0; i < uLampCount; ++i) {
        vec3 toL = uLampPos[i] - vWorld;
        float d = max(length(toL), 0.001);
        vec3 L = toL / d;
        float att = uLampPower[i] / (1.0 + 0.30 * d + 0.80 * d * d);
        float ndl = max(dot(N, L), 0.0);
        lighting += albedo * ndl * att * uLampColor[i];
        lighting += albedo * (dot(N, L) * 0.35 + 0.65) * att * uLampColor[i] * 0.14;
        vec3 H = normalize(L + V);
        float spec = pow(max(dot(N, H), 0.0), 42.0);
        lighting += albedo * spec * att * uLampColor[i] * 0.35;
    }

    if (uFlashlightOn > 0.02) {
        vec3 toP = vWorld - uViewPos;
        float d = max(length(toP), 0.001);
        vec3 ray = toP / d;
        float cosA = dot(normalize(uCameraDir), ray);
        float cone = 1.0 - smoothstep(0.72, 0.955, cosA);
        if (cone > 0.001) {
            float att = 1.0 / (1.0 + 0.22 * d + 0.075 * d * d);
            float ndl = max(dot(N, -ray), 0.0);
            float sh = shadowFactor(N);
            lighting += albedo * ndl * cone * att * sh * vec3(1.0, 0.96, 0.87) * 3.4 * uFlashlightOn;
            vec3 H = normalize(-ray + V);
            float spec = pow(max(dot(N, H), 0.0), 120.0);
            lighting += spec * cone * att * sh * 0.55 * uFlashlightOn;
        }
    }

    // Rim light keeps the silhouette readable in the dark.
    float rim = pow(1.0 - clamp(dot(N, V), 0.0, 1.0), 3.0);
    lighting += albedo * rim * 0.10;

    if (vGlow > 0.5 && vGlow < 1.5) lighting = uEyeColor * (2.2 + 0.4 * sin(uTime * 3.0 + vWorld.x));
    else if (vGlow > 1.5 && vGlow < 2.5) lighting += vec3(0.26, 0.025, 0.015);

    float dist = length(vWorld - uViewPos);
    float fog = 1.0 - exp(-uFogDensity * dist);
    vec3 color = mix(lighting, uFogColor, clamp(fog, 0.0, 0.965));
    FragColor = vec4(color, 1.0);
}
)GLSL";

inline const char* MONSTER_SHADOW_VS = R"GLSL(
#version 330 core
layout(location=0) in vec3 aPos;
layout(location=3) in float aPart;
uniform mat4 uModel, uLightSpace;
uniform mat4 uPart[32];
void main() {
    gl_Position = uLightSpace * uModel * uPart[int(aPart + 0.5)] * vec4(aPos, 1.0);
}
)GLSL";

inline const char* MONSTER_SHADOW_FS = R"GLSL(
#version 330 core
void main() { }
)GLSL";

inline const char* SHADOW_VS = R"GLSL(
#version 330 core
layout(location=0) in vec3 aPos;
layout(location=3) in mat4 aInstanceModel;
layout(location=4) in mat4 aAssetInstanceModel;
uniform mat4 uModel, uLightSpace;
uniform float uInstanced;
uniform float uAssetInstanced;
void main() {
    mat4 model = uAssetInstanced > 0.5 ? aAssetInstanceModel :
                 (uInstanced > 0.5 ? aInstanceModel : uModel);
    gl_Position = uLightSpace * model * vec4(aPos, 1.0);
}
)GLSL";

inline const char* SHADOW_FS = R"GLSL(
#version 330 core
void main() { }
)GLSL";

inline const char* SPRITE_VS = R"GLSL(
#version 330 core
layout(location=0) in vec3 aPos;
layout(location=1) in vec2 aUV;
layout(location=2) in vec4 aColor;
uniform mat4 uViewProj;
out vec2 vUV;
out vec4 vColor;
out vec3 vWorld;
void main() {
    vWorld = aPos;
    vUV = aUV;
    vColor = aColor;
    gl_Position = uViewProj * vec4(aPos, 1.0);
}
)GLSL";

inline const char* SPRITE_FS = R"GLSL(
#version 330 core
in vec2 vUV;
in vec4 vColor;
in vec3 vWorld;
out vec4 FragColor;
uniform sampler2D uTex;
uniform vec3 uCamPos;
uniform vec3 uFogColor;
uniform float uFogDensity;
uniform float uFogged;
uniform float uEmissive;

void main() {
    vec4 t = texture(uTex, vUV);
    if (t.a < 0.04) discard;
    vec3 c = t.rgb * vColor.rgb * (1.0 + uEmissive);
    float a = t.a * vColor.a;
    if (uFogged > 0.5) {
        float d = length(vWorld - uCamPos);
        float fog = 1.0 - exp(-uFogDensity * d);
        c = mix(c, uFogColor, clamp(fog, 0.0, 0.92));
    }
    FragColor = vec4(c, a);
}
)GLSL";

// -------------------------------------------------------------- viewmodel --
inline const char* VIEWMODEL_VS = R"GLSL(
#version 330 core
layout(location=0) in vec3 aPos;
layout(location=1) in vec3 aNormal;
layout(location=2) in vec2 aUV;
layout(location=4) in float aGlow;
uniform mat4 uModel, uView, uProjection;
out vec3 vWorld;
out vec3 vNormal;
out vec2 vUV;
out float vGlow;
void main() {
    vec4 world = uModel * vec4(aPos, 1.0);
    vWorld = world.xyz;
    vNormal = normalize(mat3(uModel) * aNormal);
    vUV = aUV;
    vGlow = aGlow;
    gl_Position = uProjection * uView * world;
}
)GLSL";

inline const char* VIEWMODEL_FS = R"GLSL(
#version 330 core
in vec3 vWorld;
in vec3 vNormal;
in vec2 vUV;
in float vGlow;
out vec4 FragColor;
uniform vec3 uViewPos;
uniform vec3 uLightDir;
uniform vec3 uTint;
uniform float uTime;
uniform float uPower;
void main() {
    vec3 N = normalize(vNormal);
    vec3 L = normalize(uLightDir);
    float ndl = max(dot(N, L), 0.0);
    vec3 albedo = uTint;
    if (vGlow > 1.5) albedo = vec3(0.42, 0.30, 0.22);
    else if (vGlow > 0.5) albedo = vec3(1.0, 0.92, 0.72);
    vec3 col = albedo * (0.16 + 0.84 * ndl);
    vec3 V = normalize(uViewPos - vWorld);
    float rim = pow(1.0 - max(dot(N, V), 0.0), 3.0);
    col += vec3(0.35, 0.30, 0.22) * rim * 0.35;
    if (vGlow > 0.5 && vGlow < 1.5) {
        float pulse = 0.9 + 0.1 * sin(uTime * 8.0);
        col = vec3(1.0, 0.93, 0.74) * (0.15 + 1.65 * uPower) * pulse;
    }
    FragColor = vec4(col, 1.0);
}
)GLSL";

inline const char* QUAD_VS = R"GLSL(
#version 330 core
layout(location=0) in vec2 aPos;
out vec2 vUV;
void main() {
    vUV = aPos * 0.5 + 0.5;
    gl_Position = vec4(aPos, 0.0, 1.0);
}
)GLSL";

inline const char* BRIGHT_FS = R"GLSL(
#version 330 core
in vec2 vUV;
out vec4 FragColor;
uniform sampler2D uScene;
uniform vec2 uTexel;
uniform float uThreshold;

void main() {
    vec3 c = vec3(0.0);
    c += texture(uScene, vUV + vec2(-0.5, -0.5) * uTexel).rgb;
    c += texture(uScene, vUV + vec2( 0.5, -0.5) * uTexel).rgb;
    c += texture(uScene, vUV + vec2(-0.5,  0.5) * uTexel).rgb;
    c += texture(uScene, vUV + vec2( 0.5,  0.5) * uTexel).rgb;
    c *= 0.25;
    float br = max(max(c.r, c.g), c.b);
    float w = clamp((br - uThreshold) / max(uThreshold, 0.001), 0.0, 1.0);
    FragColor = vec4(c * w, 1.0);
}
)GLSL";

inline const char* BLUR_FS = R"GLSL(
#version 330 core
in vec2 vUV;
out vec4 FragColor;
uniform sampler2D uScene;
uniform vec2 uDir;
uniform vec2 uTexel;

void main() {
    vec3 sum = texture(uScene, vUV).rgb * 0.227027;
    for (int i = 1; i < 5; ++i) {
        float w = 0.21 / float(i + 1);
        vec2 off = uDir * uTexel * float(i) * 1.35;
        sum += texture(uScene, vUV + off).rgb * w;
        sum += texture(uScene, vUV - off).rgb * w;
    }
    FragColor = vec4(sum, 1.0);
}
)GLSL";

inline const char* POST_FS = R"GLSL(
#version 330 core
in vec2 vUV;
out vec4 FragColor;

uniform sampler2D uScene;
uniform sampler2D uBloom;
uniform sampler2D uDepth;
uniform mat4 uProj;
uniform mat4 uInvProj;
uniform vec2 uRes;
uniform float uTime;
uniform float uExposure;
uniform float uBloomAmount;
uniform float uGrain;
uniform float uDistort;
uniform float uAberr;
uniform float uVignette;
uniform float uUnderwater;
uniform float uFocusDistance;
uniform float uFocusRange;
uniform float uFocusStrength;

vec3 viewPosFromDepth(vec2 uv, float d) {
    vec4 clip = vec4(uv * 2.0 - 1.0, d * 2.0 - 1.0, 1.0);
    vec4 v = uInvProj * clip;
    return v.xyz / v.w;
}

float hash(vec2 p) {
    p = fract(p * vec2(443.897, 441.423));
    p += dot(p, p.yx + 19.19);
    return fract((p.x + p.y) * p.x);
}

float lumaOf(vec3 c) { return dot(c, vec3(0.299, 0.587, 0.114)); }

vec3 fxaa(vec2 uv) {
    vec2 texel = 1.0 / max(uRes, vec2(1.0));
    vec3 m = texture(uScene, uv).rgb;
    vec3 nw = texture(uScene, uv + vec2(-1.0, -1.0) * texel).rgb;
    vec3 ne = texture(uScene, uv + vec2( 1.0, -1.0) * texel).rgb;
    vec3 sw = texture(uScene, uv + vec2(-1.0,  1.0) * texel).rgb;
    vec3 se = texture(uScene, uv + vec2( 1.0,  1.0) * texel).rgb;
    float lm = lumaOf(m), lnw = lumaOf(nw), lne = lumaOf(ne), lsw = lumaOf(sw), lse = lumaOf(se);
    float lmin = min(lm, min(min(lnw, lne), min(lsw, lse)));
    float lmax = max(lm, max(max(lnw, lne), max(lsw, lse)));
    if (lmax - lmin < 0.055) return m;
    vec2 dir = vec2(-((lnw + lne) - (lsw + lse)), ((lnw + lsw) - (lne + lse)));
    float reduce = max((lnw + lne + lsw + lse) * 0.03125, 0.0078125);
    float rcp = 1.0 / (min(abs(dir.x), abs(dir.y)) + reduce);
    dir = clamp(dir * rcp, vec2(-8.0), vec2(8.0)) * texel;
    vec3 a = 0.5 * (texture(uScene, uv + dir * (1.0 / 3.0 - 0.5)).rgb +
                    texture(uScene, uv + dir * (2.0 / 3.0 - 0.5)).rgb);
    vec3 b = a * 0.5 + 0.25 * (texture(uScene, uv - dir * 0.5).rgb +
                               texture(uScene, uv + dir * 0.5).rgb);
    float lb = lumaOf(b);
    return (lb < lmin || lb > lmax) ? a : b;
}

vec3 kernelOffset(float i) {
    float a = i * 2.39996323;
    float r = sqrt(mod(i * 0.61803398 + 0.31, 1.0));
    float z = 0.25 + 0.75 * mod(i * 0.7548776662, 1.0);
    return vec3(cos(a) * r, sin(a) * r, z);
}

float ssao(vec2 uv, vec3 P, vec3 N, float rot) {
    const int TAPS = 8;
    const float radius = 0.72;
    vec3 T = normalize(abs(N.z) < 0.9 ? cross(N, vec3(0.0, 0.0, 1.0)) : cross(N, vec3(0.0, 1.0, 0.0)));
    vec3 B = cross(N, T);
    mat3 tbn = mat3(T, B, N);
    float cs = cos(rot), sn = sin(rot);
    mat3 rotM = mat3(cs, sn, 0.0, -sn, cs, 0.0, 0.0, 0.0, 1.0);
    float dp = -P.z;
    float total = 0.0;
    float used = 0.0;
    for (int i = 0; i < TAPS; ++i) {
        vec3 S = P + tbn * (rotM * kernelOffset(float(i))) * radius;
        vec4 clip = uProj * vec4(S, 1.0);
        vec2 suv = clip.xy / clip.w * 0.5 + 0.5;
        if (suv.x < 0.001 || suv.x > 0.999 || suv.y < 0.001 || suv.y > 0.999) continue;
        float ds = -viewPosFromDepth(suv, texture(uDepth, suv).r).z;
        used += 1.0;
        float diff = dp - ds;
        if (diff > 0.045 && diff < 1.6) total += 1.0;
    }
    if (used < 1.0) return 1.0;
    return 1.0 - clamp(total / used, 0.0, 1.0) * 0.62;
}

vec3 aces(vec3 x) {
    const float a = 2.51, b = 0.03, c = 2.43, d = 0.59, e = 0.14;
    return clamp((x * (a * x + b)) / (x * (c * x + d) + e), 0.0, 1.0);
}

void main() {
    vec2 uv = vUV;

    // Small lens distortion plus edge-only chromatic split.
    vec2 cc = uv - 0.5;
    float r2 = dot(cc, cc);
    vec2 warp = cc * (1.0 + 0.035 * r2 * uDistort) + 0.5;
    vec2 split = cc * r2 * 0.0055 * uAberr;
    vec2 waterWobble = vec2(sin(uv.y * 83.0 + uTime * 2.6), cos(uv.x * 71.0 - uTime * 2.1));
    warp += waterWobble * 0.0016 * uUnderwater;

    vec3 base = fxaa(warp);
    vec3 col;
    col.r = mix(base.r, texture(uScene, warp + split).r, 0.55);
    col.g = base.g;
    col.b = mix(base.b, texture(uScene, warp - split).b, 0.55);

    float focusDepthSample = texture(uDepth, uv).r;
    float focusDepth = focusDepthSample < 0.99999
        ? -viewPosFromDepth(uv, focusDepthSample).z : uFocusDistance;
    float circleOfConfusion = clamp(abs(focusDepth - uFocusDistance) /
                                    max(uFocusRange, 0.1), 0.0, 1.0) * uFocusStrength;
    vec2 focusTexel = 1.0 / max(uRes, vec2(1.0)) * circleOfConfusion * 2.2;
    vec3 focusBlur = texture(uScene, warp + vec2(focusTexel.x, 0.0)).rgb;
    focusBlur += texture(uScene, warp - vec2(focusTexel.x, 0.0)).rgb;
    focusBlur += texture(uScene, warp + vec2(0.0, focusTexel.y)).rgb;
    focusBlur += texture(uScene, warp - vec2(0.0, focusTexel.y)).rgb;
    focusBlur *= 0.25;
    col = mix(col, focusBlur, circleOfConfusion * 0.28);

    // Ambient occlusion from the depth buffer.
    float d = focusDepthSample;
    if (d < 0.99999) {
        vec3 P = viewPosFromDepth(uv, d);
        vec3 N = normalize(cross(dFdx(P), dFdy(P)));
        if (N.z < 0.0) N = -N;
        float ao = ssao(uv, P, N, hash(uv * uRes) * 6.2831853);
        // Fade the noisy part out on distant surfaces.
        float aoFade = clamp(1.0 - (-P.z) / 16.0, 0.0, 1.0);
        ao = mix(1.0, ao, aoFade);
        col *= mix(1.0, ao, 0.55);
    }

    vec3 bloom = texture(uBloom, uv).rgb;
    col += bloom * 0.55 * uBloomAmount;

    col *= uExposure;
    col = aces(col);

    // Film look: slight cool shadows, warm highlights, soft contrast.
    float luma = dot(col, vec3(0.299, 0.587, 0.114));
    col = mix(vec3(luma), col, 1.06);
    col += vec3(-0.006, -0.002, 0.008) * (1.0 - luma);
    col = pow(clamp(col, 0.0, 1.0), vec3(0.985));

    vec2 waterTexel = 1.0 / max(uRes, vec2(1.0));
    vec3 submergedBlur = texture(uScene, warp + vec2(waterTexel.x * 2.0, 0.0)).rgb;
    submergedBlur += texture(uScene, warp - vec2(waterTexel.x * 2.0, 0.0)).rgb;
    submergedBlur += texture(uScene, warp + vec2(0.0, waterTexel.y * 2.0)).rgb;
    submergedBlur += texture(uScene, warp - vec2(0.0, waterTexel.y * 2.0)).rgb;
    submergedBlur *= 0.25;
    col = mix(col, submergedBlur, 0.22 * uUnderwater);
    vec3 underwaterColor = col * vec3(0.56, 0.82, 0.96) + vec3(0.008, 0.028, 0.038);
    float underwaterCaustic = sin(uv.x * 38.0 + uTime * 1.2) * sin(uv.y * 28.0 - uTime * 1.5);
    underwaterColor += vec3(0.004, 0.018, 0.022) * underwaterCaustic;
    col = mix(col, underwaterColor, uUnderwater);

    // Grain, vignette and a very faint sensor pattern.
    float grain = hash(uv * uRes + vec2(uTime * 137.0, uTime * 91.0)) - 0.5;
    float coarseGrain = hash(floor(uv * uRes / 3.0) + vec2(uTime * 29.0, uTime * 17.0)) - 0.5;
    float grainAmt = 0.030 * uGrain * (1.0 - luma * 0.45) + 0.0035 * uUnderwater;
    float tracking = step(0.9985, hash(vec2(floor(uv.y * uRes.y * 0.25), floor(uTime * 9.0))));
    float scanSignal = sin(uv.y * uRes.y * 0.5 + uTime * 24.0);
    col += grain * grainAmt + coarseGrain * 0.006 * uGrain;
    col += tracking * 0.028 * uGrain + scanSignal * 0.0014 * uGrain;

    float vig = smoothstep(1.25, 0.32, length(cc * vec2(1.0, 0.72)) * 1.22);
    col *= 1.0 - (0.20 * uVignette + 0.12 * uUnderwater) * (1.0 - vig);

    col = mix(col, vec3(luma), 0.015);
    col += (hash(uv * uRes + uTime * 60.0) - 0.5) / 255.0;

    FragColor = vec4(clamp(col, 0.0, 1.0), 1.0);
}
)GLSL";

} // namespace shaders
