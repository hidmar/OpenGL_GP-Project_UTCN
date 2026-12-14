#include "Terrain.hpp"
#include "stb_image.h"

#include <GLFW/glfw3.h>
#include <algorithm>
#include <cmath>
#include <iostream>

#ifndef GL_TEXTURE_MAX_ANISOTROPY_EXT
#define GL_TEXTURE_MAX_ANISOTROPY_EXT 0x84FE
#endif
#ifndef GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT
#define GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT 0x84FF
#endif

namespace gps {

    namespace {
        float smoothstepf(float edge0, float edge1, float x) {
            float t = glm::clamp((x - edge0) / (edge1 - edge0), 0.0f, 1.0f);
            return t * t * (3.0f - 2.0f * t);
        }

        float distToSegment(glm::vec2 p, glm::vec2 a, glm::vec2 b) {
            glm::vec2 pa = p - a;
            glm::vec2 ba = b - a;
            float denom = glm::dot(ba, ba);
            float h = (denom > 1e-6f) ? glm::clamp(glm::dot(pa, ba) / denom, 0.0f, 1.0f) : 0.0f;
            return glm::length(pa - ba * h);
        }
    }

    Terrain::~Terrain() {
        if (VBO) glDeleteBuffers(1, &VBO);
        if (EBO) glDeleteBuffers(1, &EBO);
        if (VAO) glDeleteVertexArrays(1, &VAO);
        GLuint texs[] = {mossColorTex, mossNormalTex, snowColorTex, snowNormalTex, pathColorTex, pathNormalTex};
        for (GLuint t : texs) {
            if (t) glDeleteTextures(1, &t);
        }
    }

    float Terrain::hash2D(int ix, int iz) const {
        unsigned int h = static_cast<unsigned int>(ix) * 374761393u +
                         static_cast<unsigned int>(iz) * 668265263u +
                         noiseSeed * 1442695041u;
        h = (h ^ (h >> 13)) * 1274126177u;
        h = h ^ (h >> 16);
        return static_cast<float>(h & 0x00FFFFFFu) / static_cast<float>(0x01000000u);
    }

    float Terrain::valueNoise(float x, float z) const {
        int ix = static_cast<int>(std::floor(x));
        int iz = static_cast<int>(std::floor(z));
        float fx = x - static_cast<float>(ix);
        float fz = z - static_cast<float>(iz);

        //quintic fade
        float u = fx * fx * fx * (fx * (fx * 6.0f - 15.0f) + 10.0f);
        float v = fz * fz * fz * (fz * (fz * 6.0f - 15.0f) + 10.0f);

        float a = hash2D(ix, iz);
        float b = hash2D(ix + 1, iz);
        float c = hash2D(ix, iz + 1);
        float d = hash2D(ix + 1, iz + 1);

        return glm::mix(glm::mix(a, b, u), glm::mix(c, d, u), v);
    }

    float Terrain::fbm(float x, float z, int octaves) const {
        float value = 0.0f;
        float amplitude = 0.5f;
        float frequency = 1.0f;
        float norm = 0.0f;
        for (int i = 0; i < octaves; i++) {
            value += amplitude * valueNoise(x * frequency, z * frequency);
            norm += amplitude;
            frequency *= 2.03f;
            amplitude *= 0.5f;
        }
        return (norm > 0.0f) ? (value / norm) : 0.0f;
    }

    float Terrain::computePathWeight(float x, float z) const {
        glm::vec2 p(x, z);
        //path wobble
        float wobble = (fbm(x * 0.14f + 4.2f, z * 0.14f - 1.7f, 2) - 0.5f) * 1.1f;

        float dHearth = glm::length(p - glm::vec2(0.0f, 0.0f)) - 1.7f;
        float dFarmhouse = distToSegment(p, glm::vec2(-9.2f, 0.5f), glm::vec2(0.0f, 0.0f));
        float dWindmill = distToSegment(p, glm::vec2(0.0f, 0.0f), glm::vec2(12.2f, -8.5f));
        float dSouthGate = distToSegment(p, glm::vec2(0.0f, 0.0f), glm::vec2(3.5f, 18.5f));

        float minDist = std::min({dHearth, dFarmhouse, dWindmill, dSouthGate}) + wobble * 0.45f;
        return 1.0f - smoothstepf(1.25f, 2.55f, minDist);
    }

    float Terrain::computeProceduralHeight(float x, float z) const {
        float r = std::sqrt(x * x + z * z);

        //flat valley floor
        float ridgeMask = smoothstepf(21.0f, 52.0f, r);
        float outerPeakMask = smoothstepf(42.0f, 84.0f, r);

        float baseRoll = (fbm(x * 0.032f + 11.3f, z * 0.032f - 7.1f, 3) - 0.5f) * 1.2f;
        float ridgeNoise = fbm(x * 0.045f - 3.1f, z * 0.045f + 5.7f, 4);
        //ridged mountain crests
        float ridged = 1.0f - std::abs(ridgeNoise * 2.0f - 1.0f);
        ridged = ridged * ridged;

        float mountainHeight = ridgeMask * (ridgeNoise * 7.2f + ridged * 11.2f) + outerPeakMask * 4.5f;

        //windmill hill
        float dxW = x - 15.5f;
        float dzW = z + 11.0f;
        float windmillKnoll = 1.45f * std::exp(-(dxW * dxW + dzW * dzW) / 48.0f);

        //flatten under farmhouse
        float dxF = x + 14.5f;
        float dzF = z + 3.0f;
        float farmhouseFlatten = 1.0f - std::exp(-(dxF * dxF + dzF * dzF) / 72.0f);

        float microDetail = (fbm(x * 0.09f, z * 0.09f, 2) - 0.5f) * 0.35f * farmhouseFlatten;

        float h = (baseRoll * 0.35f + microDetail) * smoothstepf(7.0f, 22.0f, r)
                  + mountainHeight
                  + windmillKnoll;

        return h;
    }

    void Terrain::generate(float size, int resolution, unsigned int seed) {
        terrainSize = size;
        gridRes = std::max(17, resolution);
        noiseSeed = seed;

        const float half = terrainSize * 0.5f;
        const float step = terrainSize / static_cast<float>(gridRes - 1);

        heights.resize(static_cast<size_t>(gridRes) * gridRes);
        normals.resize(static_cast<size_t>(gridRes) * gridRes);

        for (int gz = 0; gz < gridRes; gz++) {
            float z = -half + static_cast<float>(gz) * step;
            for (int gx = 0; gx < gridRes; gx++) {
                float x = -half + static_cast<float>(gx) * step;
                heights[static_cast<size_t>(gz) * gridRes + gx] = computeProceduralHeight(x, z);
            }
        }

        //finite difference normals
        for (int gz = 0; gz < gridRes; gz++) {
            int zPrev = std::max(0, gz - 1);
            int zNext = std::min(gridRes - 1, gz + 1);
            for (int gx = 0; gx < gridRes; gx++) {
                int xPrev = std::max(0, gx - 1);
                int xNext = std::min(gridRes - 1, gx + 1);

                float hL = heights[static_cast<size_t>(gz) * gridRes + xPrev];
                float hR = heights[static_cast<size_t>(gz) * gridRes + xNext];
                float hD = heights[static_cast<size_t>(zPrev) * gridRes + gx];
                float hU = heights[static_cast<size_t>(zNext) * gridRes + gx];

                float dx = static_cast<float>(xNext - xPrev) * step;
                float dz = static_cast<float>(zNext - zPrev) * step;

                glm::vec3 n(-(hR - hL) / dx, 1.0f, -(hU - hD) / dz);
                normals[static_cast<size_t>(gz) * gridRes + gx] = glm::normalize(n);
            }
        }

        std::vector<TerrainVertex> vertices;
        vertices.reserve(static_cast<size_t>(gridRes) * gridRes);

        for (int gz = 0; gz < gridRes; gz++) {
            float z = -half + static_cast<float>(gz) * step;
            for (int gx = 0; gx < gridRes; gx++) {
                float x = -half + static_cast<float>(gx) * step;
                size_t idx = static_cast<size_t>(gz) * gridRes + gx;

                float y = heights[idx];
                glm::vec3 n = normals[idx];
                glm::vec3 tangent = glm::normalize(glm::vec3(1.0f, 0.0f, 0.0f) - n * n.x);

                float pathW = computePathWeight(x, z);
                float snowNoise = fbm(x * 0.08f + 21.0f, z * 0.08f - 13.0f, 3);
                float altSnow = smoothstepf(1.8f, 6.2f, y + (snowNoise - 0.5f) * 2.4f);
                float patchSnow = smoothstepf(0.58f, 0.78f, snowNoise) * smoothstepf(12.0f, 26.0f, std::sqrt(x * x + z * z));
                float slopeMask = smoothstepf(0.52f, 0.80f, n.y);
                float snowW = glm::clamp(std::max(altSnow, patchSnow * 0.65f) * slopeMask, 0.0f, 1.0f) * (1.0f - pathW);
                float mossW = std::max(0.0f, 1.0f - pathW - snowW);

                float sum = mossW + snowW + pathW;
                glm::vec3 splat = (sum > 1e-5f) ? glm::vec3(mossW, snowW, pathW) / sum : glm::vec3(1.0f, 0.0f, 0.0f);

                TerrainVertex v;
                v.Position = glm::vec3(x, y, z);
                v.Normal = n;
                v.TexCoords = glm::vec2(x * 0.22f, z * 0.22f);
                v.Tangent = tangent;
                v.SplatWeights = splat;
                vertices.push_back(v);
            }
        }

        indices.clear();
        indices.reserve(static_cast<size_t>(gridRes - 1) * (gridRes - 1) * 6);
        for (int gz = 0; gz < gridRes - 1; gz++) {
            for (int gx = 0; gx < gridRes - 1; gx++) {
                GLuint topLeft = static_cast<GLuint>(gz * gridRes + gx);
                GLuint topRight = topLeft + 1;
                GLuint bottomLeft = static_cast<GLuint>((gz + 1) * gridRes + gx);
                GLuint bottomRight = bottomLeft + 1;

                //ccw winding
                indices.push_back(topLeft);
                indices.push_back(bottomLeft);
                indices.push_back(topRight);

                indices.push_back(topRight);
                indices.push_back(bottomLeft);
                indices.push_back(bottomRight);
            }
        }

        if (VAO == 0) {
            glGenVertexArrays(1, &VAO);
            glGenBuffers(1, &VBO);
            glGenBuffers(1, &EBO);
        }

        glBindVertexArray(VAO);

        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(TerrainVertex), vertices.data(), GL_STATIC_DRAW);

        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(GLuint), indices.data(), GL_STATIC_DRAW);

        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(TerrainVertex), reinterpret_cast<GLvoid*>(offsetof(TerrainVertex, Position)));
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(TerrainVertex), reinterpret_cast<GLvoid*>(offsetof(TerrainVertex, Normal)));
        glEnableVertexAttribArray(2);
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(TerrainVertex), reinterpret_cast<GLvoid*>(offsetof(TerrainVertex, TexCoords)));
        glEnableVertexAttribArray(3);
        glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, sizeof(TerrainVertex), reinterpret_cast<GLvoid*>(offsetof(TerrainVertex, Tangent)));
        glEnableVertexAttribArray(4);
        glVertexAttribPointer(4, 3, GL_FLOAT, GL_FALSE, sizeof(TerrainVertex), reinterpret_cast<GLvoid*>(offsetof(TerrainVertex, SplatWeights)));

        glBindVertexArray(0);
    }

    GLuint Terrain::loadTexture2D(const std::string& path, bool isSRGB) const {
        int x = 0, y = 0, n = 0;
        unsigned char* data = stbi_load(path.c_str(), &x, &y, &n, 4);
        if (!data) {
            std::cerr << "ERROR: Failed to load terrain texture: " << path << std::endl;
            return 0;
        }

        GLuint tex = 0;
        glGenTextures(1, &tex);
        glBindTexture(GL_TEXTURE_2D, tex);
        glTexImage2D(GL_TEXTURE_2D, 0, isSRGB ? GL_SRGB_ALPHA : GL_RGBA, x, y, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);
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
        stbi_image_free(data);
        return tex;
    }

    void Terrain::loadTextures(
        const std::string& mossColorPath, const std::string& mossNormalPath,
        const std::string& snowColorPath, const std::string& snowNormalPath,
        const std::string& pathColorPath, const std::string& pathNormalPath
    ) {
        mossColorTex  = loadTexture2D(mossColorPath, true);
        mossNormalTex = loadTexture2D(mossNormalPath, false);
        snowColorTex  = loadTexture2D(snowColorPath, true);
        snowNormalTex = loadTexture2D(snowNormalPath, false);
        pathColorTex  = loadTexture2D(pathColorPath, true);
        pathNormalTex = loadTexture2D(pathNormalPath, false);
    }

    void Terrain::Draw(const gps::Shader& shader, bool bindTextures) const {
        shader.useShaderProgram();

        if (bindTextures) {
            glActiveTexture(GL_TEXTURE4);
            glBindTexture(GL_TEXTURE_2D, mossColorTex);
            shader.setInt("mossColorMap", 4);

            glActiveTexture(GL_TEXTURE5);
            glBindTexture(GL_TEXTURE_2D, mossNormalTex);
            shader.setInt("mossNormalMap", 5);

            glActiveTexture(GL_TEXTURE6);
            glBindTexture(GL_TEXTURE_2D, snowColorTex);
            shader.setInt("snowColorMap", 6);

            glActiveTexture(GL_TEXTURE7);
            glBindTexture(GL_TEXTURE_2D, snowNormalTex);
            shader.setInt("snowNormalMap", 7);

            glActiveTexture(GL_TEXTURE8);
            glBindTexture(GL_TEXTURE_2D, pathColorTex);
            shader.setInt("pathColorMap", 8);

            glActiveTexture(GL_TEXTURE9);
            glBindTexture(GL_TEXTURE_2D, pathNormalTex);
            shader.setInt("pathNormalMap", 9);
        }

        glBindVertexArray(VAO);
        glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(indices.size()), GL_UNSIGNED_INT, nullptr);
        glBindVertexArray(0);

        if (bindTextures) {
            for (int unit = 4; unit <= 9; unit++) {
                glActiveTexture(GL_TEXTURE0 + unit);
                glBindTexture(GL_TEXTURE_2D, 0);
            }
            glActiveTexture(GL_TEXTURE0);
        }
    }

    float Terrain::getHeightAt(float x, float z) const {
        if (heights.empty()) return 0.0f;

        const float half = terrainSize * 0.5f;
        const float step = terrainSize / static_cast<float>(gridRes - 1);

        float fx = glm::clamp((x + half) / step, 0.0f, static_cast<float>(gridRes - 1) - 1e-4f);
        float fz = glm::clamp((z + half) / step, 0.0f, static_cast<float>(gridRes - 1) - 1e-4f);

        int gx = static_cast<int>(std::floor(fx));
        int gz = static_cast<int>(std::floor(fz));
        float tx = fx - static_cast<float>(gx);
        float tz = fz - static_cast<float>(gz);

        float h00 = heights[static_cast<size_t>(gz) * gridRes + gx];
        float h10 = heights[static_cast<size_t>(gz) * gridRes + (gx + 1)];
        float h01 = heights[static_cast<size_t>(gz + 1) * gridRes + gx];
        float h11 = heights[static_cast<size_t>(gz + 1) * gridRes + (gx + 1)];

        //barycentric triangle lookup
        if (tx + tz <= 1.0f) {
            return h00 + tx * (h10 - h00) + tz * (h01 - h00);
        } else {
            return h11 + (1.0f - tx) * (h01 - h11) + (1.0f - tz) * (h10 - h11);
        }
    }

    glm::vec3 Terrain::getNormalAt(float x, float z) const {
        if (normals.empty()) return glm::vec3(0.0f, 1.0f, 0.0f);

        const float half = terrainSize * 0.5f;
        const float step = terrainSize / static_cast<float>(gridRes - 1);

        float fx = glm::clamp((x + half) / step, 0.0f, static_cast<float>(gridRes - 1) - 1e-4f);
        float fz = glm::clamp((z + half) / step, 0.0f, static_cast<float>(gridRes - 1) - 1e-4f);

        int gx = static_cast<int>(std::floor(fx));
        int gz = static_cast<int>(std::floor(fz));
        float tx = fx - static_cast<float>(gx);
        float tz = fz - static_cast<float>(gz);

        glm::vec3 n00 = normals[static_cast<size_t>(gz) * gridRes + gx];
        glm::vec3 n10 = normals[static_cast<size_t>(gz) * gridRes + (gx + 1)];
        glm::vec3 n01 = normals[static_cast<size_t>(gz + 1) * gridRes + gx];
        glm::vec3 n11 = normals[static_cast<size_t>(gz + 1) * gridRes + (gx + 1)];

        glm::vec3 n = glm::mix(glm::mix(n00, n10, tx), glm::mix(n01, n11, tx), tz);
        return glm::normalize(n);
    }
}
