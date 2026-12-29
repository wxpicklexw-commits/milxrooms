#pragma once

namespace asset_shaders {

inline const char* VERTEX = R"GLSL(
#version 330 core
layout(location=0) in vec3 aPosition;
layout(location=1) in vec3 aNormal;
layout(location=2) in vec2 aUV;
layout(location=3) in vec4 aTangent;
layout(location=4) in mat4 aInstanceModel;

uniform mat4 uModel;
uniform float uInstanced;
uniform mat4 uView;
uniform mat4 uProjection;

out vec3 vWorld;
out vec3 vNormal;
out vec2 vUV;
out vec4 vTangent;

void main() {
    mat4 model = uInstanced > 0.5 ? aInstanceModel : uModel;
    vec4 world = model * vec4(aPosition, 1.0);
    mat3 normalMatrix = mat3(transpose(inverse(model)));
    vWorld = world.xyz;
    vNormal = normalize(normalMatrix * aNormal);
    vTangent = vec4(normalize(normalMatrix * aTangent.xyz), aTangent.w);
    vUV = aUV;
    gl_Position = uProjection * uView * world;
}
)GLSL";

inline const char* FRAGMENT = R"GLSL(
#version 330 core
in vec3 vWorld;
in vec3 vNormal;
in vec2 vUV;
in vec4 vTangent;
out vec4 FragColor;

uniform sampler2D uBaseColorTexture;
uniform sampler2D uNormalTexture;
uniform sampler2D uMetallicRoughnessTexture;
uniform sampler2D uOcclusionTexture;
uniform sampler2D uEmissiveTexture;
uniform sampler2D uShadowMap;

uniform vec4 uBaseColorFactor;
uniform vec3 uEmissiveFactor;
uniform float uMetallicFactor;
uniform float uRoughnessFactor;
uniform float uAlphaCutoff;
uniform float uClipY;
uniform int uAlphaMode;
uniform int uDoubleSided;

uniform mat4 uLightSpace;
uniform vec3 uViewPos;
uniform vec3 uCameraDir;
uniform vec3 uAmbient;
uniform vec3 uFogColor;
uniform float uFogDensity;
uniform float uFlashlightOn;
uniform float uShadowOn;
uniform vec3 uLampPos[12];
uniform vec3 uLampColor[12];
uniform float uLampPower[12];
uniform int uLampCount;

const float PI = 3.14159265359;

float distributionGGX(float nDotH, float roughness) {
    float a = roughness * roughness;
    float a2 = a * a;
    float d = nDotH * nDotH * (a2 - 1.0) + 1.0;
    return a2 / max(PI * d * d, 0.0001);
}

float geometrySchlickGGX(float nDotV, float roughness) {
    float r = roughness + 1.0;
    float k = r * r * 0.125;
    return nDotV / max(nDotV * (1.0 - k) + k, 0.0001);
}

float geometrySmith(float nDotV, float nDotL, float roughness) {
    return geometrySchlickGGX(nDotV, roughness) * geometrySchlickGGX(nDotL, roughness);
}

vec3 fresnelSchlick(float cosTheta, vec3 f0) {
    return f0 + (1.0 - f0) * pow(clamp(1.0 - cosTheta, 0.0, 1.0), 5.0);
}

float flashlightShadow(vec3 N) {
    if (uFlashlightOn < 0.04 || uShadowOn < 0.5) return 1.0;
    vec4 lightPos = uLightSpace * vec4(vWorld, 1.0);
    vec3 p = lightPos.xyz / max(lightPos.w, 0.0001) * 0.5 + 0.5;
    if (p.z > 1.0 || p.x < 0.0 || p.x > 1.0 || p.y < 0.0 || p.y > 1.0) return 1.0;
    vec3 L = normalize(uViewPos - vWorld);
    float bias = 0.0015 + 0.004 * (1.0 - max(dot(N, L), 0.0));
    vec2 texel = 1.0 / vec2(textureSize(uShadowMap, 0));
    float value = 0.0;
    for (int x = -1; x <= 1; ++x) {
        for (int y = -1; y <= 1; ++y) {
            float depth = texture(uShadowMap, p.xy + vec2(float(x), float(y)) * texel).r;
            value += (p.z - bias <= depth) ? 1.0 : 0.0;
        }
    }
    return value / 9.0;
}

void main() {
    if (vWorld.y < uClipY) discard;
    vec4 base = texture(uBaseColorTexture, vUV) * uBaseColorFactor;
    if (uAlphaMode == 1 && base.a < uAlphaCutoff) discard;

    vec3 N = normalize(vNormal);
    if (uDoubleSided == 1 && !gl_FrontFacing) N = -N;
    vec3 T = normalize(vTangent.xyz - N * dot(N, vTangent.xyz));
    vec3 B = normalize(cross(N, T)) * vTangent.w;
    vec3 normalSample = texture(uNormalTexture, vUV).xyz * 2.0 - 1.0;
    N = normalize(mat3(T, B, N) * normalSample);

    vec3 V = normalize(uViewPos - vWorld);
    vec3 albedo = base.rgb;
    vec4 mr = texture(uMetallicRoughnessTexture, vUV);
    float metallic = clamp(uMetallicFactor * mr.b, 0.0, 1.0);
    float roughness = clamp(uRoughnessFactor * mr.g, 0.045, 1.0);
    float ao = texture(uOcclusionTexture, vUV).r;
    vec3 f0 = mix(vec3(0.04), albedo, metallic);
    float nDotV = max(dot(N, V), 0.001);

    vec3 color = albedo * uAmbient * ao;
    for (int i = 0; i < uLampCount; ++i) {
        vec3 toLight = uLampPos[i] - vWorld;
        float distanceToLight = max(length(toLight), 0.001);
        vec3 L = toLight / distanceToLight;
        float attenuation = uLampPower[i] / (1.0 + 0.28 * distanceToLight + 0.70 * distanceToLight * distanceToLight);
        float nDotL = max(dot(N, L), 0.0);
        if (nDotL <= 0.0) continue;
        vec3 H = normalize(V + L);
        float nDotH = max(dot(N, H), 0.0);
        float vDotH = max(dot(V, H), 0.0);
        vec3 F = fresnelSchlick(vDotH, f0);
        float D = distributionGGX(nDotH, roughness);
        float G = geometrySmith(nDotV, nDotL, roughness);
        vec3 specular = D * G * F / max(4.0 * nDotV * nDotL, 0.001);
        vec3 diffuse = (1.0 - F) * (1.0 - metallic) * albedo / PI;
        color += (diffuse + specular) * uLampColor[i] * attenuation * nDotL;
    }

    float shadow = flashlightShadow(N);
    vec3 toCamera = vWorld - uViewPos;
    float cameraDistance = length(toCamera);
    vec3 cameraRay = cameraDistance > 0.001 ? toCamera / cameraDistance : normalize(uCameraDir);
    float cone = dot(cameraRay, normalize(uCameraDir));
    float beam = smoothstep(0.68, 0.91, cone) * exp(-cameraDistance * 0.022);
    vec3 flashlightL = normalize(uViewPos - vWorld);
    float flashDiffuse = max(dot(N, flashlightL), 0.0);
    vec3 flashH = normalize(V + flashlightL);
    float flashSpec = pow(max(dot(N, flashH), 0.0), mix(72.0, 240.0, 1.0 - roughness));
    color += (albedo * flashDiffuse * 0.45 + vec3(flashSpec * 0.42)) *
             vec3(0.78, 0.87, 1.0) * beam * shadow * uFlashlightOn;

    color += texture(uEmissiveTexture, vUV).rgb * uEmissiveFactor;
    float fog = 1.0 - exp(-uFogDensity * cameraDistance);
    color = mix(color, uFogColor, clamp(fog, 0.0, 0.92));

    if (uAlphaMode == 2) {
        FragColor = vec4(color, base.a);
    } else {
        FragColor = vec4(color, 1.0);
    }
}
)GLSL";

}
