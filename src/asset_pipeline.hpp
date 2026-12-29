#pragma once
#include <GL/glew.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_inverse.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <webp/decode.h>
#include <algorithm>
#include <array>
#include <cstdint>
#include <cctype>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <limits>
#include <string>
#include <unordered_map>
#include <vector>

#include "../vendor/meshoptimizer/meshoptimizer.h"
#include "../vendor/meshoptimizer/vertexcodec.cpp"
#include "../vendor/meshoptimizer/indexcodec.cpp"
#include "../vendor/meshoptimizer/vertexfilter.cpp"

#define CGLTF_IMPLEMENTATION
#include "../vendor/cgltf.h"
#define STB_IMAGE_IMPLEMENTATION
#include "../vendor/stb_image.h"

namespace asset {

struct Vertex {
    glm::vec3 position{0.0f};
    glm::vec3 normal{0.0f, 1.0f, 0.0f};
    glm::vec2 uv{0.0f};
    glm::vec4 tangent{1.0f, 0.0f, 0.0f, 1.0f};
};

struct Material {
    glm::vec4 baseColor{1.0f};
    glm::vec3 emissive{0.0f};
    float metallic = 1.0f;
    float roughness = 1.0f;
    float alphaCutoff = 0.5f;
    int alphaMode = 0;
    bool doubleSided = false;
    GLuint baseColorTexture = 0;
    GLuint normalTexture = 0;
    GLuint metallicRoughnessTexture = 0;
    GLuint occlusionTexture = 0;
    GLuint emissiveTexture = 0;
};

struct Primitive {
    GLuint vao = 0;
    GLuint vbo = 0;
    GLuint ebo = 0;
    GLsizei indexCount = 0;
    size_t material = 0;
    glm::mat4 placement{1.0f};
    bool ownsGpu = true;
    bool collidable = false;
    glm::vec3 boundsMin{0.0f};
    glm::vec3 boundsMax{0.0f};
    glm::vec3 center{0.0f};
};

struct InstanceBatch {
    size_t primitiveIndex = 0;
    std::vector<glm::mat4> placements;
};

struct Scene {
    std::vector<Primitive> primitives;
    std::vector<Material> materials;
    std::vector<GLuint> textures;
    std::vector<InstanceBatch> batches;
    glm::mat4 rootTransform{1.0f};
    glm::vec3 boundsMin{0.0f};
    glm::vec3 boundsMax{0.0f};
    bool loaded = false;

    void destroy() {
        for (auto& p : primitives) {
            if (!p.ownsGpu) continue;
            if (p.ebo) glDeleteBuffers(1, &p.ebo);
            if (p.vbo) glDeleteBuffers(1, &p.vbo);
            if (p.vao) glDeleteVertexArrays(1, &p.vao);
        }
        if (!textures.empty()) glDeleteTextures((GLsizei)textures.size(), textures.data());
        primitives.clear();
        materials.clear();
        textures.clear();
        batches.clear();
        loaded = false;
        rootTransform = glm::mat4(1.0f);
        boundsMin = glm::vec3(0.0f);
        boundsMax = glm::vec3(0.0f);
    }

    void buildBatches() {
        batches.clear();
        std::unordered_map<uint64_t, size_t> lookup;
        lookup.reserve(primitives.size());
        for (size_t i = 0; i < primitives.size(); ++i) {
            const Primitive& p = primitives[i];
            uint64_t key = (uint64_t(p.vao) << 32) | uint64_t((uint32_t)p.material);
            auto found = lookup.find(key);
            if (found == lookup.end()) {
                InstanceBatch batch;
                batch.primitiveIndex = i;
                batch.placements.push_back(p.placement);
                lookup.emplace(key, batches.size());
                batches.push_back(std::move(batch));
            } else {
                batches[found->second].placements.push_back(p.placement);
            }
        }
    }

    void prepareInstancing(GLuint instanceBuffer) const {
        for (const auto& batch : batches) {
            if (batch.primitiveIndex >= primitives.size()) continue;
            glBindVertexArray(primitives[batch.primitiveIndex].vao);
            glBindBuffer(GL_ARRAY_BUFFER, instanceBuffer);
            for (GLuint column = 0; column < 4; ++column) {
                GLuint location = 4 + column;
                glEnableVertexAttribArray(location);
                glVertexAttribPointer(location, 4, GL_FLOAT, GL_FALSE, sizeof(glm::mat4),
                                      (void*)(uintptr_t)(column * sizeof(glm::vec4)));
                glVertexAttribDivisor(location, 1);
            }
        }
        glBindVertexArray(0);
    }

    bool load(const std::filesystem::path& path, std::string& error);
    bool loadLayout(const std::filesystem::path& path, std::string& error);
};

static bool readBytes(const cgltf_image* image, const std::filesystem::path& base,
                      std::vector<uint8_t>& storage, const uint8_t*& data, size_t& size) {
    data = nullptr;
    size = 0;
    if (!image) return false;
    if (image->buffer_view) {
        data = cgltf_buffer_view_data(image->buffer_view);
        size = image->buffer_view->size;
        return data && size > 0;
    }
    if (!image->uri) return false;
    std::string uri = image->uri;
    if (uri.rfind("data:", 0) == 0) {
        size_t comma = uri.find(',');
        if (comma == std::string::npos || uri.substr(0, comma).find(";base64") == std::string::npos) return false;
        static const std::string chars = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
        uint32_t value = 0;
        int bits = -8;
        for (size_t i = comma + 1; i < uri.size(); ++i) {
            unsigned char c = (unsigned char)uri[i];
            if (c == '=') break;
            size_t v = chars.find((char)c);
            if (v == std::string::npos) continue;
            value = (value << 6) | (uint32_t)v;
            bits += 6;
            if (bits >= 0) {
                storage.push_back((uint8_t)((value >> bits) & 255u));
                bits -= 8;
            }
        }
        data = storage.data();
        size = storage.size();
        return size > 0;
    }
    std::filesystem::path file = base / std::filesystem::path(uri);
    std::ifstream input(file, std::ios::binary);
    if (!input) return false;
    input.seekg(0, std::ios::end);
    std::streamoff length = input.tellg();
    if (length <= 0) return false;
    input.seekg(0, std::ios::beg);
    storage.resize((size_t)length);
    if (!input.read((char*)storage.data(), length)) return false;
    data = storage.data();
    size = storage.size();
    return true;
}

static void flipRows(uint8_t* pixels, int width, int height) {
    size_t stride = (size_t)width * 4;
    std::vector<uint8_t> row(stride);
    for (int y = 0; y < height / 2; ++y) {
        uint8_t* top = pixels + (size_t)y * stride;
        uint8_t* bottom = pixels + (size_t)(height - 1 - y) * stride;
        std::memcpy(row.data(), top, stride);
        std::memcpy(top, bottom, stride);
        std::memcpy(bottom, row.data(), stride);
    }
}

static GLuint solidTexture(const glm::u8vec4& color, bool srgb) {
    GLuint id = 0;
    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_2D, id);
    glTexImage2D(GL_TEXTURE_2D, 0, srgb ? GL_SRGB8_ALPHA8 : GL_RGBA8, 1, 1, 0,
                 GL_RGBA, GL_UNSIGNED_BYTE, &color[0]);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    return id;
}

static GLuint uploadImage(const cgltf_image* image, const std::filesystem::path& base,
                          bool srgb, std::vector<GLuint>& owned) {
    std::vector<uint8_t> storage;
    const uint8_t* bytes = nullptr;
    size_t byteCount = 0;
    if (!readBytes(image, base, storage, bytes, byteCount)) return 0;

    int width = 0, height = 0;
    uint8_t* rgba = nullptr;
    bool webp = image->mime_type && std::strstr(image->mime_type, "webp");
    if (!webp && image->uri) {
        std::string uri = image->uri;
        webp = uri.size() >= 5 && uri.substr(uri.size() - 5) == ".webp";
    }
    if (webp) {
        rgba = WebPDecodeRGBA(bytes, byteCount, &width, &height);
    } else if (byteCount <= (size_t)std::numeric_limits<int>::max()) {
        int channels = 0;
        rgba = stbi_load_from_memory(bytes, (int)byteCount, &width, &height, &channels, 4);
    }
    if (!rgba || width < 1 || height < 1) {
        if (rgba) {
            if (webp) WebPFree(rgba);
            else stbi_image_free(rgba);
        }
        return 0;
    }

    flipRows(rgba, width, height);
    GLuint id = 0;
    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_2D, id);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, srgb ? GL_SRGB8_ALPHA8 : GL_RGBA8, width, height, 0,
                 GL_RGBA, GL_UNSIGNED_BYTE, rgba);
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    if (webp) WebPFree(rgba);
    else stbi_image_free(rgba);
    owned.push_back(id);
    return id;
}

static const cgltf_image* textureImage(const cgltf_texture* texture) {
    if (!texture) return nullptr;
    if (texture->has_webp && texture->webp_image) return texture->webp_image;
    if (texture->has_basisu && texture->basisu_image) return texture->basisu_image;
    return texture->image;
}

static GLuint textureFromView(const cgltf_texture_view& view, const std::filesystem::path& base,
                              bool srgb, std::vector<GLuint>& owned,
                              std::unordered_map<uint64_t, GLuint>& cache) {
    const cgltf_image* image = textureImage(view.texture);
    if (!image) return 0;
    uint64_t key = (uint64_t)(uintptr_t)image ^ (srgb ? 0x8000000000000000ull : 0ull);
    auto found = cache.find(key);
    if (found != cache.end()) return found->second;
    GLuint id = uploadImage(image, base, srgb, owned);
    if (id) cache.emplace(key, id);
    return id;
}


static void detachDecodedMeshoptViews(cgltf_data* data) {
    if (!data) return;
    for (cgltf_size i = 0; i < data->buffer_views_count; ++i) {
        if (data->buffer_views[i].has_meshopt_compression)
            data->buffer_views[i].data = nullptr;
    }
}

static bool decodeMeshoptViews(cgltf_data* data, std::vector<std::vector<uint8_t>>& decodedViews,
                               std::string& error) {
    if (!data) return false;
    decodedViews.reserve(data->buffer_views_count);
    for (cgltf_size i = 0; i < data->buffer_views_count; ++i) {
        cgltf_buffer_view& view = data->buffer_views[i];
        if (!view.has_meshopt_compression) continue;
        const cgltf_meshopt_compression& compressed = view.meshopt_compression;
        if (!compressed.buffer || !compressed.buffer->data || compressed.stride == 0 ||
            compressed.count == 0 || compressed.offset > compressed.buffer->size ||
            compressed.size > compressed.buffer->size - compressed.offset ||
            compressed.count > std::numeric_limits<size_t>::max() / compressed.stride) {
            error = "invalid EXT_meshopt_compression buffer view " + std::to_string(i);
            return false;
        }

        size_t outputSize = (size_t)(compressed.count * compressed.stride);
        const auto* source = static_cast<const unsigned char*>(compressed.buffer->data) + compressed.offset;
        decodedViews.emplace_back(outputSize);
        auto& output = decodedViews.back();
        int result = -1;
        switch (compressed.mode) {
            case cgltf_meshopt_compression_mode_attributes:
                result = meshopt_decodeVertexBuffer(output.data(), (size_t)compressed.count,
                                                    (size_t)compressed.stride, source,
                                                    (size_t)compressed.size);
                break;
            case cgltf_meshopt_compression_mode_triangles:
                if (compressed.stride == 2 || compressed.stride == 4)
                    result = meshopt_decodeIndexBuffer(output.data(), (size_t)compressed.count,
                                                       (size_t)compressed.stride, source,
                                                       (size_t)compressed.size);
                break;
            case cgltf_meshopt_compression_mode_indices:
                if (compressed.stride == 2 || compressed.stride == 4)
                    result = meshopt_decodeIndexSequence(output.data(), (size_t)compressed.count,
                                                         (size_t)compressed.stride, source,
                                                         (size_t)compressed.size);
                break;
            default:
                break;
        }
        if (result != 0) {
            error = "meshoptimizer decode failed for buffer view " + std::to_string(i) +
                    " (mode " + std::to_string((int)compressed.mode) +
                    ", filter " + std::to_string((int)compressed.filter) +
                    ", stride " + std::to_string(compressed.stride) + ")";
            return false;
        }

        switch (compressed.filter) {
            case cgltf_meshopt_compression_filter_none:
                break;
            case cgltf_meshopt_compression_filter_octahedral:
                if (compressed.mode != cgltf_meshopt_compression_mode_attributes) {
                    error = "meshopt octahedral filter on a non-attribute view";
                    return false;
                }
                meshopt_decodeFilterOct(output.data(), (size_t)compressed.count, (size_t)compressed.stride);
                break;
            case cgltf_meshopt_compression_filter_quaternion:
                if (compressed.mode != cgltf_meshopt_compression_mode_attributes) {
                    error = "meshopt quaternion filter on a non-attribute view";
                    return false;
                }
                meshopt_decodeFilterQuat(output.data(), (size_t)compressed.count, (size_t)compressed.stride);
                break;
            case cgltf_meshopt_compression_filter_exponential:
                if (compressed.mode != cgltf_meshopt_compression_mode_attributes) {
                    error = "meshopt exponential filter on a non-attribute view";
                    return false;
                }
                meshopt_decodeFilterExp(output.data(), (size_t)compressed.count, (size_t)compressed.stride);
                break;
            case cgltf_meshopt_compression_filter_color:
                if (compressed.mode != cgltf_meshopt_compression_mode_attributes) {
                    error = "meshopt color filter on a non-attribute view";
                    return false;
                }
                meshopt_decodeFilterColor(output.data(), (size_t)compressed.count, (size_t)compressed.stride);
                break;
            default:
                error = "unsupported EXT_meshopt_compression filter";
                return false;
        }

        view.data = output.data();
    }
    return true;
}

static bool unpackFloatAccessor(const cgltf_accessor* accessor, int components,
                                std::vector<float>& output) {
    if (!accessor || cgltf_num_components(accessor->type) != (cgltf_size)components) return false;
    output.resize(accessor->count * (cgltf_size)components);
    return cgltf_accessor_unpack_floats(accessor, output.data(), output.size()) == output.size();
}

static void generateNormals(std::vector<Vertex>& vertices, const std::vector<uint32_t>& indices) {
    for (auto& v : vertices) v.normal = glm::vec3(0.0f);
    for (size_t i = 0; i + 2 < indices.size(); i += 3) {
        uint32_t ia = indices[i], ib = indices[i + 1], ic = indices[i + 2];
        if (ia >= vertices.size() || ib >= vertices.size() || ic >= vertices.size()) continue;
        glm::vec3 n = glm::cross(vertices[ib].position - vertices[ia].position,
                                 vertices[ic].position - vertices[ia].position);
        vertices[ia].normal += n;
        vertices[ib].normal += n;
        vertices[ic].normal += n;
    }
    for (auto& v : vertices) {
        float l2 = glm::dot(v.normal, v.normal);
        v.normal = l2 > 1e-12f ? v.normal * glm::inversesqrt(l2) : glm::vec3(0.0f, 1.0f, 0.0f);
    }
}

static void generateTangents(std::vector<Vertex>& vertices, const std::vector<uint32_t>& indices) {
    std::vector<glm::vec3> tangent(vertices.size(), glm::vec3(0.0f));
    std::vector<glm::vec3> bitangent(vertices.size(), glm::vec3(0.0f));
    for (size_t i = 0; i + 2 < indices.size(); i += 3) {
        uint32_t ia = indices[i], ib = indices[i + 1], ic = indices[i + 2];
        if (ia >= vertices.size() || ib >= vertices.size() || ic >= vertices.size()) continue;
        const Vertex& a = vertices[ia];
        const Vertex& b = vertices[ib];
        const Vertex& c = vertices[ic];
        glm::vec3 e1 = b.position - a.position;
        glm::vec3 e2 = c.position - a.position;
        glm::vec2 d1 = b.uv - a.uv;
        glm::vec2 d2 = c.uv - a.uv;
        float denom = d1.x * d2.y - d2.x * d1.y;
        if (std::fabs(denom) < 1e-8f) continue;
        float r = 1.0f / denom;
        glm::vec3 t = (e1 * d2.y - e2 * d1.y) * r;
        glm::vec3 bt = (e2 * d1.x - e1 * d2.x) * r;
        tangent[ia] += t; tangent[ib] += t; tangent[ic] += t;
        bitangent[ia] += bt; bitangent[ib] += bt; bitangent[ic] += bt;
    }
    for (size_t i = 0; i < vertices.size(); ++i) {
        glm::vec3 n = glm::normalize(vertices[i].normal);
        glm::vec3 t = tangent[i] - n * glm::dot(n, tangent[i]);
        if (glm::dot(t, t) < 1e-10f) {
            glm::vec3 helper = std::fabs(n.y) < 0.9f ? glm::vec3(0.0f, 1.0f, 0.0f) : glm::vec3(1.0f, 0.0f, 0.0f);
            t = glm::cross(helper, n);
        }
        t = glm::normalize(t);
        float handedness = glm::dot(glm::cross(n, t), bitangent[i]) < 0.0f ? -1.0f : 1.0f;
        vertices[i].tangent = glm::vec4(t, handedness);
    }
}

static bool buildPrimitive(cgltf_data* data, const cgltf_primitive* source,
                           const glm::mat4& transform, size_t materialCount,
                           Primitive& result) {
    if (source->type != cgltf_primitive_type_triangles &&
        source->type != cgltf_primitive_type_triangle_strip &&
        source->type != cgltf_primitive_type_triangle_fan) return false;
    const cgltf_accessor* pos = cgltf_find_accessor(source, cgltf_attribute_type_position, 0);
    if (!pos || pos->count < 3) return false;
    const cgltf_accessor* norm = cgltf_find_accessor(source, cgltf_attribute_type_normal, 0);
    const cgltf_accessor* uv = cgltf_find_accessor(source, cgltf_attribute_type_texcoord, 0);
    const cgltf_accessor* tangent = cgltf_find_accessor(source, cgltf_attribute_type_tangent, 0);

    std::vector<float> positions, normals, uvs, tangents;
    if (!unpackFloatAccessor(pos, 3, positions)) return false;
    bool hasNormals = unpackFloatAccessor(norm, 3, normals);
    bool hasUV = unpackFloatAccessor(uv, 2, uvs);
    bool hasTangents = unpackFloatAccessor(tangent, 4, tangents);

    std::vector<uint32_t> sourceIndices;
    if (source->indices) {
        sourceIndices.resize(source->indices->count);
        if (cgltf_accessor_unpack_indices(source->indices, sourceIndices.data(), sizeof(uint32_t), sourceIndices.size()) != sourceIndices.size())
            return false;
    } else {
        sourceIndices.resize(pos->count);
        for (uint32_t i = 0; i < (uint32_t)sourceIndices.size(); ++i) sourceIndices[i] = i;
    }
    std::vector<uint32_t> indices;
    if (source->type == cgltf_primitive_type_triangles) {
        indices = std::move(sourceIndices);
    } else if (source->type == cgltf_primitive_type_triangle_strip) {
        for (size_t i = 2; i < sourceIndices.size(); ++i) {
            uint32_t a = sourceIndices[i - 2];
            uint32_t b = sourceIndices[i - 1];
            uint32_t c = sourceIndices[i];
            if ((i & 1u) != 0u) std::swap(a, b);
            if (a == b || b == c || a == c) continue;
            indices.push_back(a);
            indices.push_back(b);
            indices.push_back(c);
        }
    } else if (source->type == cgltf_primitive_type_triangle_fan) {
        for (size_t i = 2; i < sourceIndices.size(); ++i) {
            uint32_t a = sourceIndices[0];
            uint32_t b = sourceIndices[i - 1];
            uint32_t c = sourceIndices[i];
            if (a == b || b == c || a == c) continue;
            indices.push_back(a);
            indices.push_back(b);
            indices.push_back(c);
        }
    }
    if (indices.size() < 3) return false;

    glm::mat3 normalMatrix = glm::transpose(glm::inverse(glm::mat3(transform)));
    std::vector<Vertex> vertices(pos->count);
    result.boundsMin = glm::vec3(std::numeric_limits<float>::max());
    result.boundsMax = glm::vec3(std::numeric_limits<float>::lowest());
    for (size_t i = 0; i < vertices.size(); ++i) {
        glm::vec4 p(positions[i * 3], positions[i * 3 + 1], positions[i * 3 + 2], 1.0f);
        vertices[i].position = glm::vec3(transform * p);
        if (hasNormals) {
            glm::vec3 n(normals[i * 3], normals[i * 3 + 1], normals[i * 3 + 2]);
            vertices[i].normal = glm::normalize(normalMatrix * n);
        }
        if (hasUV) vertices[i].uv = glm::vec2(uvs[i * 2], 1.0f - uvs[i * 2 + 1]);
        if (hasTangents) {
            glm::vec3 t(tangents[i * 4], tangents[i * 4 + 1], tangents[i * 4 + 2]);
            vertices[i].tangent = glm::vec4(glm::normalize(normalMatrix * t), tangents[i * 4 + 3]);
        }
        result.boundsMin = glm::min(result.boundsMin, vertices[i].position);
        result.boundsMax = glm::max(result.boundsMax, vertices[i].position);
    }
    if (!hasNormals) generateNormals(vertices, indices);
    if (!hasTangents) generateTangents(vertices, indices);
    if (std::any_of(indices.begin(), indices.end(), [&](uint32_t i) { return i >= vertices.size(); })) return false;

    result.center = (result.boundsMin + result.boundsMax) * 0.5f;
    result.material = source->material ? cgltf_material_index(data, source->material) + 1 : 0;
    if (result.material >= materialCount) result.material = 0;

    while (glGetError() != GL_NO_ERROR) {}
    glGenVertexArrays(1, &result.vao);
    glGenBuffers(1, &result.vbo);
    glGenBuffers(1, &result.ebo);
    glBindVertexArray(result.vao);
    glBindBuffer(GL_ARRAY_BUFFER, result.vbo);
    glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(vertices.size() * sizeof(Vertex)), vertices.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, result.ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, (GLsizeiptr)(indices.size() * sizeof(uint32_t)), indices.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, position));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, normal));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, uv));
    glEnableVertexAttribArray(3);
    glVertexAttribPointer(3, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, tangent));
    glBindVertexArray(0);
    result.indexCount = (GLsizei)indices.size();
    GLenum uploadError = glGetError();
    if (uploadError != GL_NO_ERROR) {
        if (result.ebo) glDeleteBuffers(1, &result.ebo);
        if (result.vbo) glDeleteBuffers(1, &result.vbo);
        if (result.vao) glDeleteVertexArrays(1, &result.vao);
        result = Primitive{};
        return false;
    }
    return true;
}

inline bool Scene::load(const std::filesystem::path& path, std::string& error) {
    destroy();
    cgltf_options options{};
    cgltf_data* data = nullptr;
    cgltf_result parsed = cgltf_parse_file(&options, path.string().c_str(), &data);
    if (parsed != cgltf_result_success || !data) {
        error = "glTF parse failed: " + std::to_string((int)parsed);
        return false;
    }
    cgltf_result buffers = cgltf_load_buffers(&options, data, path.string().c_str());
    if (buffers != cgltf_result_success || cgltf_validate(data) != cgltf_result_success) {
        error = "glTF buffers or validation failed";
        cgltf_free(data);
        return false;
    }
    std::vector<std::vector<uint8_t>> decodedViews;
    if (!decodeMeshoptViews(data, decodedViews, error)) {
        detachDecodedMeshoptViews(data);
        cgltf_free(data);
        return false;
    }

    glm::u8vec4 white(255, 255, 255, 255);
    glm::u8vec4 flatNormal(128, 128, 255, 255);
    glm::u8vec4 black(0, 0, 0, 255);
    GLuint whiteTex = solidTexture(white, true);
    GLuint normalTex = solidTexture(flatNormal, false);
    GLuint whiteLinear = solidTexture(white, false);
    GLuint blackTex = solidTexture(black, true);
    textures = {whiteTex, normalTex, whiteLinear, blackTex};

    std::unordered_map<uint64_t, GLuint> imageCache;
    materials.reserve(data->materials_count + 1);
    Material fallback;
    fallback.baseColorTexture = whiteTex;
    fallback.normalTexture = normalTex;
    fallback.metallicRoughnessTexture = whiteLinear;
    fallback.occlusionTexture = whiteLinear;
    fallback.emissiveTexture = blackTex;
    materials.push_back(fallback);
    for (cgltf_size i = 0; i < data->materials_count; ++i) {
        const cgltf_material& source = data->materials[i];
        Material m;
        if (source.has_pbr_metallic_roughness) {
            const auto& pbr = source.pbr_metallic_roughness;
            m.baseColor = glm::vec4(pbr.base_color_factor[0], pbr.base_color_factor[1],
                                    pbr.base_color_factor[2], pbr.base_color_factor[3]);
            m.metallic = pbr.metallic_factor;
            m.roughness = pbr.roughness_factor;
            m.baseColorTexture = textureFromView(pbr.base_color_texture, path.parent_path(), true, textures, imageCache);
            m.metallicRoughnessTexture = textureFromView(pbr.metallic_roughness_texture, path.parent_path(), false, textures, imageCache);
        }
        m.normalTexture = textureFromView(source.normal_texture, path.parent_path(), false, textures, imageCache);
        m.occlusionTexture = textureFromView(source.occlusion_texture, path.parent_path(), false, textures, imageCache);
        m.emissiveTexture = textureFromView(source.emissive_texture, path.parent_path(), true, textures, imageCache);
        m.emissive = glm::vec3(source.emissive_factor[0], source.emissive_factor[1], source.emissive_factor[2]);
        m.alphaMode = source.alpha_mode == cgltf_alpha_mode_blend ? 2 :
                      source.alpha_mode == cgltf_alpha_mode_mask ? 1 : 0;
        m.alphaCutoff = source.alpha_cutoff;
        m.doubleSided = source.double_sided != 0;
        if (!m.baseColorTexture) m.baseColorTexture = whiteTex;
        if (!m.normalTexture) m.normalTexture = normalTex;
        if (!m.metallicRoughnessTexture) m.metallicRoughnessTexture = whiteLinear;
        if (!m.occlusionTexture) m.occlusionTexture = whiteLinear;
        if (!m.emissiveTexture) m.emissiveTexture = blackTex;
        materials.push_back(m);
    }

    boundsMin = glm::vec3(std::numeric_limits<float>::max());
    boundsMax = glm::vec3(std::numeric_limits<float>::lowest());
    auto appendNode = [&](auto&& self, const cgltf_node* node) -> void {
        if (!node) return;
        if (node->mesh) {
            float raw[16];
            cgltf_node_transform_world(node, raw);
            glm::mat4 world = glm::make_mat4(raw);
            for (cgltf_size i = 0; i < node->mesh->primitives_count; ++i) {
                Primitive p;
                if (!buildPrimitive(data, &node->mesh->primitives[i], world, materials.size(), p)) continue;
                boundsMin = glm::min(boundsMin, p.boundsMin);
                boundsMax = glm::max(boundsMax, p.boundsMax);
                primitives.push_back(p);
            }
        }
        for (cgltf_size i = 0; i < node->children_count; ++i) self(self, node->children[i]);
    };

    if (data->scene && data->scene->nodes_count) {
        for (cgltf_size i = 0; i < data->scene->nodes_count; ++i) appendNode(appendNode, data->scene->nodes[i]);
    } else if (data->scenes_count && data->scenes[0].nodes_count) {
        for (cgltf_size i = 0; i < data->scenes[0].nodes_count; ++i) appendNode(appendNode, data->scenes[0].nodes[i]);
    } else {
        for (cgltf_size i = 0; i < data->nodes_count; ++i)
            if (!data->nodes[i].parent) appendNode(appendNode, &data->nodes[i]);
    }
    detachDecodedMeshoptViews(data);
    cgltf_free(data);
    if (primitives.empty()) {
        error = "glTF has no supported triangle meshes";
        destroy();
        return false;
    }
    loaded = true;
    buildBatches();
    error.clear();
    return true;
}


inline bool Scene::loadLayout(const std::filesystem::path& path, std::string& error) {
    destroy();
    std::ifstream input(path);
    if (!input) {
        error = "layout file not found: " + path.string();
        return false;
    }

    struct ModelSource {
        std::string key;
        size_t materialOffset = 0;
        std::vector<Primitive> prototypes;
        bool ownsTransferredGpu = false;
        bool collidable = false;
    };
    std::vector<ModelSource> sources;
    std::unordered_map<std::string, size_t> sourceLookup;
    boundsMin = glm::vec3(std::numeric_limits<float>::max());
    boundsMax = glm::vec3(std::numeric_limits<float>::lowest());

    std::string line;
    size_t lineNumber = 0;
    while (std::getline(input, line)) {
        ++lineNumber;
        std::istringstream row(line);
        std::string modelPath;
        if (!(row >> modelPath) || modelPath[0] == '#') continue;

        float x = 0.0f, y = 0.0f, z = 0.0f, yawDegrees = 0.0f, scale = 1.0f;
        if (!(row >> x >> y >> z >> yawDegrees)) {
            error = "invalid layout row " + std::to_string(lineNumber) + ": expected path x y z yaw [scale]";
            destroy();
            return false;
        }
        if (!(row >> scale)) {
            row.clear();
            scale = 1.0f;
        }
        std::string extra;
        if (row >> extra || !std::isfinite(x) || !std::isfinite(y) || !std::isfinite(z) ||
            !std::isfinite(yawDegrees) || !std::isfinite(scale) || scale <= 0.0f) {
            error = "invalid transform on layout row " + std::to_string(lineNumber);
            destroy();
            return false;
        }

        std::filesystem::path resolved = (path.parent_path() / modelPath).lexically_normal();
        std::string key = resolved.generic_string();
        auto found = sourceLookup.find(key);
        size_t sourceIndex = 0;
        if (found == sourceLookup.end()) {
            Scene loadedModel;
            std::string loadError;
            if (!loadedModel.load(resolved, loadError)) {
                error = "layout row " + std::to_string(lineNumber) + ": " + loadError;
                destroy();
                return false;
            }

            ModelSource source;
            source.key = key;
            source.materialOffset = materials.size();
            std::string loweredPath = modelPath;
            std::transform(loweredPath.begin(), loweredPath.end(), loweredPath.begin(),
                           [](unsigned char c) { return (char)std::tolower(c); });
            source.collidable = loweredPath.find("wall") != std::string::npos &&
                                loweredPath.find("doorway") == std::string::npos &&
                                loweredPath.find("arched-wall") == std::string::npos;
            source.collidable = source.collidable ||
                                loweredPath.find("pillar") != std::string::npos ||
                                loweredPath.find("pool-edge") != std::string::npos;
            materials.insert(materials.end(), loadedModel.materials.begin(), loadedModel.materials.end());
            textures.insert(textures.end(), loadedModel.textures.begin(), loadedModel.textures.end());
            source.prototypes = std::move(loadedModel.primitives);
            for (auto& primitive : source.prototypes) {
                primitive.material += source.materialOffset;
                primitive.ownsGpu = true;
            }
            loadedModel.materials.clear();
            loadedModel.textures.clear();
            loadedModel.loaded = false;
            sourceIndex = sources.size();
            sourceLookup.emplace(key, sourceIndex);
            sources.push_back(std::move(source));
        } else {
            sourceIndex = found->second;
        }

        ModelSource& source = sources[sourceIndex];
        glm::mat4 placement = glm::translate(glm::mat4(1.0f), glm::vec3(x, y, z));
        placement = glm::rotate(placement, glm::radians(yawDegrees), glm::vec3(0.0f, 1.0f, 0.0f));
        placement = glm::scale(placement, glm::vec3(scale));

        for (const auto& prototype : source.prototypes) {
            Primitive instance = prototype;
            instance.placement = placement;
            instance.ownsGpu = !source.ownsTransferredGpu;
            instance.collidable = source.collidable;
            instance.center = glm::vec3(placement * glm::vec4(prototype.center, 1.0f));
            instance.boundsMin = glm::vec3(std::numeric_limits<float>::max());
            instance.boundsMax = glm::vec3(std::numeric_limits<float>::lowest());
            for (int mask = 0; mask < 8; ++mask) {
                glm::vec3 corner(
                    (mask & 1) ? prototype.boundsMax.x : prototype.boundsMin.x,
                    (mask & 2) ? prototype.boundsMax.y : prototype.boundsMin.y,
                    (mask & 4) ? prototype.boundsMax.z : prototype.boundsMin.z);
                glm::vec3 world = glm::vec3(placement * glm::vec4(corner, 1.0f));
                instance.boundsMin = glm::min(instance.boundsMin, world);
                instance.boundsMax = glm::max(instance.boundsMax, world);
            }
            boundsMin = glm::min(boundsMin, instance.boundsMin);
            boundsMax = glm::max(boundsMax, instance.boundsMax);
            primitives.push_back(instance);
        }
        source.ownsTransferredGpu = true;
    }

    if (primitives.empty()) {
        error = "layout contains no valid model placements";
        destroy();
        return false;
    }
    loaded = true;
    buildBatches();
    error.clear();
    return true;
}


}
