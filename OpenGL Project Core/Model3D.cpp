#include "Model3D.hpp"

#include <GLFW/glfw3.h>
#include <algorithm>
#include <cmath>
#include <limits>
#include <map>

#ifndef GL_TEXTURE_MAX_ANISOTROPY_EXT
#define GL_TEXTURE_MAX_ANISOTROPY_EXT 0x84FE
#endif
#ifndef GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT
#define GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT 0x84FF
#endif

namespace gps {

    namespace {
        std::string normalizePath(std::string p) {
            std::replace(p.begin(), p.end(), '\\', '/');
            //strip mtl map options
            size_t optPos = p.find(" -");
            if (optPos != std::string::npos) {
                p = p.substr(0, optPos);
            }
            while (!p.empty() && (p.back() == ' ' || p.back() == '\t' || p.back() == '\r')) {
                p.pop_back();
            }
            return p;
        }

        glm::vec3 fallbackTangent(const glm::vec3& n) {
            glm::vec3 up = (std::abs(n.y) < 0.99f) ? glm::vec3(0.0f, 1.0f, 0.0f) : glm::vec3(1.0f, 0.0f, 0.0f);
            return glm::normalize(glm::cross(up, n));
        }
    }

    void Model3D::LoadModel(const std::string& fileName, const std::string& excludeShape) {
        std::string normalized = normalizePath(fileName);
        size_t slash = normalized.find_last_of('/');
        std::string basePath = (slash == std::string::npos) ? "./" : normalized.substr(0, slash + 1);
        ReadOBJ(normalized, basePath, excludeShape);
    }

    void Model3D::LoadModelWithBase(const std::string& fileName, const std::string& basePath, const std::string& excludeShape) {
        std::string normBase = normalizePath(basePath);
        if (!normBase.empty() && normBase.back() != '/') {
            normBase += '/';
        }
        ReadOBJ(normalizePath(fileName), normBase, excludeShape);
    }

    void Model3D::Draw(const gps::Shader& shaderProgram, bool bindMaterials) const {
        for (const auto& mesh : meshes) {
            mesh.Draw(shaderProgram, bindMaterials);
        }
    }

    AABB Model3D::getLocalAABB() const {
        return localAABB;
    }

    void Model3D::ReadOBJ(const std::string& fileName, const std::string& basePath, const std::string& excludeShape) {
        std::cout << "Loading model: " << fileName << std::endl;

        tinyobj::attrib_t attrib;
        std::vector<tinyobj::shape_t> shapes;
        std::vector<tinyobj::material_t> materials;
        std::string err;

        bool ret = tinyobj::LoadObj(&attrib, &shapes, &materials, &err, fileName.c_str(), basePath.c_str(), GL_TRUE);
        if (!err.empty()) {
            std::cerr << "OBJ warning (" << fileName << "): " << err << std::endl;
        }
        if (!ret) {
            throw std::runtime_error("Failed to load OBJ file: " + fileName);
        }

        glm::vec3 minB(std::numeric_limits<float>::max());
        glm::vec3 maxB(std::numeric_limits<float>::lowest());
        bool hasAnyVertex = false;

        for (size_t s = 0; s < shapes.size(); s++) {
            if (!excludeShape.empty() && shapes[s].name == excludeShape) {
                continue;
            }

            //group faces by material
            std::map<int, std::vector<size_t>> facesByMaterial;
            const auto& numFaceVerts = shapes[s].mesh.num_face_vertices;
            const auto& matIds = shapes[s].mesh.material_ids;

            for (size_t f = 0; f < numFaceVerts.size(); f++) {
                int matId = (f < matIds.size()) ? matIds[f] : -1;
                facesByMaterial[matId].push_back(f);
            }

            //face index offsets
            std::vector<size_t> faceOffsets(numFaceVerts.size(), 0);
            size_t runningOffset = 0;
            for (size_t f = 0; f < numFaceVerts.size(); f++) {
                faceOffsets[f] = runningOffset;
                runningOffset += static_cast<size_t>(numFaceVerts[f]);
            }

            for (const auto& [matId, faceIndices] : facesByMaterial) {
                std::vector<gps::Vertex> vertices;
                std::vector<GLuint> indices;
                std::vector<gps::Texture> textures;

                for (size_t f : faceIndices) {
                    int fv = numFaceVerts[f];
                    if (fv < 3) continue;

                    size_t baseIdx = faceOffsets[f];
                    //triangulate fan
                    for (int k = 1; k + 1 < fv; k++) {
                        tinyobj::index_t triIdx[3] = {
                            shapes[s].mesh.indices[baseIdx],
                            shapes[s].mesh.indices[baseIdx + k],
                            shapes[s].mesh.indices[baseIdx + k + 1]
                        };

                        glm::vec3 pos[3];
                        glm::vec3 norm[3];
                        glm::vec2 uv[3];
                        bool missingNormal = false;

                        for (int c = 0; c < 3; c++) {
                            int vi = 3 * triIdx[c].vertex_index;
                            pos[c] = glm::vec3(
                                attrib.vertices[vi + 0],
                                attrib.vertices[vi + 1],
                                attrib.vertices[vi + 2]
                            );
                            minB = glm::min(minB, pos[c]);
                            maxB = glm::max(maxB, pos[c]);
                            hasAnyVertex = true;

                            if (triIdx[c].normal_index >= 0 &&
                                static_cast<size_t>(3 * triIdx[c].normal_index + 2) < attrib.normals.size()) {
                                int ni = 3 * triIdx[c].normal_index;
                                norm[c] = glm::vec3(
                                    attrib.normals[ni + 0],
                                    attrib.normals[ni + 1],
                                    attrib.normals[ni + 2]
                                );
                                float len = glm::length(norm[c]);
                                norm[c] = (len > 1e-6f) ? (norm[c] / len) : glm::vec3(0.0f, 1.0f, 0.0f);
                            } else {
                                missingNormal = true;
                            }

                            if (triIdx[c].texcoord_index >= 0 &&
                                static_cast<size_t>(2 * triIdx[c].texcoord_index + 1) < attrib.texcoords.size()) {
                                int ti = 2 * triIdx[c].texcoord_index;
                                uv[c] = glm::vec2(attrib.texcoords[ti + 0], attrib.texcoords[ti + 1]);
                            } else {
                                uv[c] = glm::vec2(0.0f);
                            }
                        }

                        if (missingNormal) {
                            glm::vec3 edge1 = pos[1] - pos[0];
                            glm::vec3 edge2 = pos[2] - pos[0];
                            glm::vec3 fn = glm::cross(edge1, edge2);
                            float len = glm::length(fn);
                            glm::vec3 faceNormal = (len > 1e-7f) ? (fn / len) : glm::vec3(0.0f, 1.0f, 0.0f);
                            norm[0] = norm[1] = norm[2] = faceNormal;
                        }

                        //triangle tangent
                        glm::vec3 edge1 = pos[1] - pos[0];
                        glm::vec3 edge2 = pos[2] - pos[0];
                        glm::vec2 dUV1 = uv[1] - uv[0];
                        glm::vec2 dUV2 = uv[2] - uv[0];
                        float det = dUV1.x * dUV2.y - dUV2.x * dUV1.y;
                        glm::vec3 triTangent(1.0f, 0.0f, 0.0f);
                        bool validUVTangent = std::abs(det) > 1e-7f;
                        if (validUVTangent) {
                            float invDet = 1.0f / det;
                            triTangent = invDet * (dUV2.y * edge1 - dUV1.y * edge2);
                            float tLen = glm::length(triTangent);
                            if (tLen > 1e-6f) {
                                triTangent /= tLen;
                            } else {
                                validUVTangent = false;
                            }
                        }

                        float handedness = (det < 0.0f) ? -1.0f : 1.0f;
                        GLuint startVert = static_cast<GLuint>(vertices.size());
                        for (int c = 0; c < 3; c++) {
                            gps::Vertex vert;
                            vert.Position = pos[c];
                            vert.Normal = norm[c];
                            vert.TexCoords = uv[c];
                            if (validUVTangent) {
                                glm::vec3 t = triTangent - norm[c] * glm::dot(norm[c], triTangent);
                                glm::vec3 tNorm = (glm::length(t) > 1e-6f) ? glm::normalize(t) : fallbackTangent(norm[c]);
                                vert.Tangent = glm::vec4(tNorm, handedness);
                            } else {
                                vert.Tangent = glm::vec4(fallbackTangent(norm[c]), 1.0f);
                            }
                            vertices.push_back(vert);
                            indices.push_back(startVert + static_cast<GLuint>(c));
                        }
                    }
                }

                if (vertices.empty()) continue;

                gps::Material currentMaterial;
                if (matId >= 0 && static_cast<size_t>(matId) < materials.size()) {
                    const auto& m = materials[matId];
                    currentMaterial.ambient = glm::vec3(m.ambient[0], m.ambient[1], m.ambient[2]);
                    currentMaterial.diffuse = glm::vec3(m.diffuse[0], m.diffuse[1], m.diffuse[2]);
                    currentMaterial.specular = glm::vec3(m.specular[0], m.specular[1], m.specular[2]);
                    currentMaterial.shininess = (m.shininess > 1.0f) ? m.shininess : 32.0f;
                    currentMaterial.alpha = (m.dissolve > 0.0f) ? m.dissolve : 1.0f;

                    if (!m.diffuse_texname.empty()) {
                        gps::Texture tex = LoadTexture(basePath + normalizePath(m.diffuse_texname), "diffuseTexture");
                        if (tex.id != 0) textures.push_back(tex);
                    }
                    if (!m.specular_texname.empty()) {
                        gps::Texture tex = LoadTexture(basePath + normalizePath(m.specular_texname), "specularTexture");
                        if (tex.id != 0) textures.push_back(tex);
                    }
                    if (!m.bump_texname.empty()) {
                        gps::Texture tex = LoadTexture(basePath + normalizePath(m.bump_texname), "normalTexture");
                        if (tex.id != 0) textures.push_back(tex);
                    }
                }

                meshes.emplace_back(std::move(vertices), std::move(indices), std::move(textures), currentMaterial);
            }
        }

        if (hasAnyVertex) {
            localAABB.min = minB;
            localAABB.max = maxB;
        }
    }

    gps::Texture Model3D::LoadTexture(const std::string& path, const std::string& type) {
        std::string normPath = normalizePath(path);
        for (const auto& existing : loadedTextures) {
            if (existing.path == normPath && existing.type == type) {
                return existing;
            }
        }

        bool isSRGB = (type == "diffuseTexture" || type == "ambientTexture");
        bool isNormal = (type == "normalTexture");

        gps::Texture currentTexture;
        currentTexture.id = ReadTextureFromFile(normPath.c_str(), isSRGB, isNormal);
        currentTexture.type = type;
        currentTexture.path = normPath;

        if (currentTexture.id != 0) {
            loadedTextures.push_back(currentTexture);
        }
        return currentTexture;
    }

    GLuint Model3D::ReadTextureFromFile(const char* file_name, bool isSRGB, bool convertBumpIfGrayscale) {
        int x = 0, y = 0, n = 0;
        const int force_channels = 4;
        unsigned char* image_data = stbi_load(file_name, &x, &y, &n, force_channels);

        if (!image_data) {
            std::cerr << "ERROR: could not load texture: " << file_name << std::endl;
            return 0;
        }

        //flip image vertically
        int width_in_bytes = x * 4;
        for (int row = 0; row < y / 2; row++) {
            unsigned char* top = image_data + row * width_in_bytes;
            unsigned char* bottom = image_data + (y - row - 1) * width_in_bytes;
            for (int col = 0; col < width_in_bytes; col++) {
                std::swap(top[col], bottom[col]);
            }
        }

        //convert grayscale bump map to normal map
        std::vector<unsigned char> convertedNormals;
        const unsigned char* uploadData = image_data;
        if (convertBumpIfGrayscale && x > 2 && y > 2) {
            long sumDiffRB = 0;
            long sumDiffRG = 0;
            long sumB = 0;
            int sampleCount = 0;
            int stepY = std::max(1, y / 16);
            int stepX = std::max(1, x / 16);
            for (int py = 0; py < y; py += stepY) {
                for (int px = 0; px < x; px += stepX) {
                    int idx = (py * x + px) * 4;
                    int r = static_cast<int>(image_data[idx]);
                    int g = static_cast<int>(image_data[idx + 1]);
                    int b = static_cast<int>(image_data[idx + 2]);
                    sumDiffRB += std::abs(r - b);
                    sumDiffRG += std::abs(r - g);
                    sumB += b;
                    sampleCount++;
                }
            }
            double avgDiffRB = (sampleCount > 0) ? (static_cast<double>(sumDiffRB) / sampleCount) : 255.0;
            double avgDiffRG = (sampleCount > 0) ? (static_cast<double>(sumDiffRG) / sampleCount) : 255.0;
            double avgB = (sampleCount > 0) ? (static_cast<double>(sumB) / sampleCount) : 255.0;
            if (avgDiffRB < 10.0 && avgDiffRG < 10.0 && avgB < 200.0) {
                convertedNormals.resize(static_cast<size_t>(x) * static_cast<size_t>(y) * 4);
                auto heightAt = [&](int px, int py) -> float {
                    px = (px + x) % x;
                    py = (py + y) % y;
                    int idx = (py * x + px) * 4;
                    return (0.299f * image_data[idx] + 0.587f * image_data[idx + 1] + 0.114f * image_data[idx + 2]) / 255.0f;
                };
                const float strength = 0.42f;
                for (int py = 0; py < y; py++) {
                    for (int px = 0; px < x; px++) {
                        float tl = heightAt(px - 1, py + 1);
                        float t  = heightAt(px,     py + 1);
                        float tr = heightAt(px + 1, py + 1);
                        float l  = heightAt(px - 1, py);
                        float r  = heightAt(px + 1, py);
                        float bl = heightAt(px - 1, py - 1);
                        float b  = heightAt(px,     py - 1);
                        float br = heightAt(px + 1, py - 1);

                        float dX = glm::clamp((tr + 2.0f * r + br) - (tl + 2.0f * l + bl), -1.4f, 1.4f);
                        float dY = glm::clamp((tl + 2.0f * t + tr) - (bl + 2.0f * b + br), -1.4f, 1.4f);

                        glm::vec3 normal = glm::normalize(glm::vec3(-dX * strength, -dY * strength, 1.0f));
                        int outIdx = (py * x + px) * 4;
                        convertedNormals[outIdx + 0] = static_cast<unsigned char>(glm::clamp(normal.x * 0.5f + 0.5f, 0.0f, 1.0f) * 255.0f);
                        convertedNormals[outIdx + 1] = static_cast<unsigned char>(glm::clamp(normal.y * 0.5f + 0.5f, 0.0f, 1.0f) * 255.0f);
                        convertedNormals[outIdx + 2] = static_cast<unsigned char>(glm::clamp(normal.z * 0.5f + 0.5f, 0.0f, 1.0f) * 255.0f);
                        convertedNormals[outIdx + 3] = 255;
                    }
                }
                uploadData = convertedNormals.data();
            }
        }

        GLuint textureID = 0;
        glGenTextures(1, &textureID);
        glBindTexture(GL_TEXTURE_2D, textureID);
        glTexImage2D(
            GL_TEXTURE_2D,
            0,
            isSRGB ? GL_SRGB_ALPHA : GL_RGBA,
            x,
            y,
            0,
            GL_RGBA,
            GL_UNSIGNED_BYTE,
            uploadData
        );
        glGenerateMipmap(GL_TEXTURE_2D);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        if (glfwExtensionSupported("GL_EXT_texture_filter_anisotropic")) {
            GLfloat maxAniso = 1.0f;
            glGetFloatv(GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT, &maxAniso);
            glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY_EXT, std::min(8.0f, maxAniso));
        }

        glBindTexture(GL_TEXTURE_2D, 0);
        stbi_image_free(image_data);
        return textureID;
    }

    Model3D::~Model3D() {
        for (const auto& tex : loadedTextures) {
            if (tex.id != 0) {
                glDeleteTextures(1, &tex.id);
            }
        }
        for (const auto& mesh : meshes) {
            Buffers b = mesh.getBuffers();
            if (b.VBO) glDeleteBuffers(1, &b.VBO);
            if (b.EBO) glDeleteBuffers(1, &b.EBO);
            if (b.VAO) glDeleteVertexArrays(1, &b.VAO);
        }
    }
}
