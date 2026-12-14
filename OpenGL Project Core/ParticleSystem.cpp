#include "ParticleSystem.hpp"

#include <algorithm>
#include <cmath>

namespace gps {

    ParticleSystem::~ParticleSystem() {
        if (quadVBO) glDeleteBuffers(1, &quadVBO);
        if (instanceVBO) glDeleteBuffers(1, &instanceVBO);
        if (VAO) glDeleteVertexArrays(1, &VAO);
    }

    float ParticleSystem::randRange(float lo, float hi) {
        std::uniform_real_distribution<float> dist(lo, hi);
        return dist(rng);
    }

    void ParticleSystem::respawnSnow(Particle& p, const glm::vec3& center, bool randomY) {
        const float radius = 42.0f;
        p.pos = glm::vec3(
            center.x + randRange(-radius, radius),
            randomY ? randRange(0.5f, 28.0f) : randRange(20.0f, 28.0f),
            center.z + randRange(-radius, radius)
        );
        p.vel = glm::vec3(randRange(-0.2f, 0.2f), randRange(-2.6f, -1.4f), randRange(-0.2f, 0.2f));
        p.size = randRange(0.06f, 0.14f);
        p.phase = randRange(0.0f, 6.28318f);
        p.life = 0.0f;
        p.maxLife = 10.0f;
        p.kind = 0;
    }

    void ParticleSystem::respawnEmber(Particle& p, const glm::vec3& emitter) {
        float angle = randRange(0.0f, 6.28318f);
        float rad = randRange(0.0f, 0.42f);
        p.pos = emitter + glm::vec3(std::cos(angle) * rad, randRange(0.0f, 0.25f), std::sin(angle) * rad);
        p.vel = glm::vec3(randRange(-0.35f, 0.35f), randRange(1.3f, 2.8f), randRange(-0.35f, 0.35f));
        p.size = randRange(0.05f, 0.11f);
        p.phase = randRange(0.0f, 6.28318f);
        p.life = 0.0f;
        p.maxLife = randRange(0.8f, 1.85f);
        p.kind = 1;
    }

    void ParticleSystem::respawnSmoke(Particle& p, const glm::vec3& emitter) {
        float angle = randRange(0.0f, 6.28318f);
        float rad = randRange(0.0f, 0.25f);
        p.pos = emitter + glm::vec3(std::cos(angle) * rad, 0.45f, std::sin(angle) * rad);
        p.vel = glm::vec3(randRange(-0.12f, 0.12f), randRange(0.95f, 1.55f), randRange(-0.12f, 0.12f));
        p.size = randRange(0.35f, 0.65f);
        p.phase = randRange(0.0f, 6.28318f);
        p.life = 0.0f;
        p.maxLife = randRange(2.4f, 4.2f);
        p.kind = 2;
    }

    void ParticleSystem::init(size_t snowCount, size_t emberCount, size_t smokeCount) {
        snowParticles.resize(snowCount);
        emberParticles.resize(emberCount);
        smokeParticles.resize(smokeCount);

        for (auto& p : snowParticles) {
            respawnSnow(p, glm::vec3(0.0f), true);
        }
        for (auto& p : emberParticles) {
            respawnEmber(p, glm::vec3(0.0f, 0.2f, 0.0f));
            p.life = randRange(0.0f, p.maxLife);
        }
        for (auto& p : smokeParticles) {
            respawnSmoke(p, glm::vec3(0.0f, 0.2f, 0.0f));
            p.life = randRange(0.0f, p.maxLife);
        }

        maxInstances = snowCount + emberCount + smokeCount;

        static const float quadVerts[] = {
            -0.5f, -0.5f, 0.0f, 0.0f,
             0.5f, -0.5f, 1.0f, 0.0f,
             0.5f,  0.5f, 1.0f, 1.0f,
            -0.5f, -0.5f, 0.0f, 0.0f,
             0.5f,  0.5f, 1.0f, 1.0f,
            -0.5f,  0.5f, 0.0f, 1.0f
        };

        glGenVertexArrays(1, &VAO);
        glGenBuffers(1, &quadVBO);
        glGenBuffers(1, &instanceVBO);

        glBindVertexArray(VAO);

        glBindBuffer(GL_ARRAY_BUFFER, quadVBO);
        glBufferData(GL_ARRAY_BUFFER, sizeof(quadVerts), quadVerts, GL_STATIC_DRAW);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), nullptr);
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), reinterpret_cast<GLvoid*>(2 * sizeof(float)));

        glBindBuffer(GL_ARRAY_BUFFER, instanceVBO);
        glBufferData(GL_ARRAY_BUFFER, maxInstances * sizeof(InstanceData), nullptr, GL_STREAM_DRAW);

        //world pos
        glEnableVertexAttribArray(2);
        glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(InstanceData), reinterpret_cast<GLvoid*>(offsetof(InstanceData, pos)));
        glVertexAttribDivisor(2, 1);

        //size
        glEnableVertexAttribArray(3);
        glVertexAttribPointer(3, 1, GL_FLOAT, GL_FALSE, sizeof(InstanceData), reinterpret_cast<GLvoid*>(offsetof(InstanceData, size)));
        glVertexAttribDivisor(3, 1);

        //color
        glEnableVertexAttribArray(4);
        glVertexAttribPointer(4, 4, GL_FLOAT, GL_FALSE, sizeof(InstanceData), reinterpret_cast<GLvoid*>(offsetof(InstanceData, color)));
        glVertexAttribDivisor(4, 1);

        //softness
        glEnableVertexAttribArray(5);
        glVertexAttribPointer(5, 1, GL_FLOAT, GL_FALSE, sizeof(InstanceData), reinterpret_cast<GLvoid*>(offsetof(InstanceData, softness)));
        glVertexAttribDivisor(5, 1);

        glBindVertexArray(0);
    }

    void ParticleSystem::update(float dt, float time, const glm::vec3& focusPos, const glm::vec3& campfirePos, float windStrength, bool snowEnabled) {
        dt = glm::clamp(dt, 0.0f, 0.05f);

        alphaInstances.clear();
        additiveInstances.clear();

        if (snowEnabled) {
            const float boxHalf = 42.0f;
            for (auto& p : snowParticles) {
                float gustX = std::sin(time * 0.9f + p.phase) * 0.8f + windStrength * 1.4f;
                float gustZ = std::cos(time * 0.7f + p.phase * 1.3f) * 0.6f;

                p.pos.x += (p.vel.x + gustX) * dt;
                p.pos.y += p.vel.y * dt;
                p.pos.z += (p.vel.z + gustZ) * dt;

                //wrap snow around camera
                if (p.pos.x - focusPos.x > boxHalf)  p.pos.x -= boxHalf * 2.0f;
                if (p.pos.x - focusPos.x < -boxHalf) p.pos.x += boxHalf * 2.0f;
                if (p.pos.z - focusPos.z > boxHalf)  p.pos.z -= boxHalf * 2.0f;
                if (p.pos.z - focusPos.z < -boxHalf) p.pos.z += boxHalf * 2.0f;

                if (p.pos.y < -0.5f) {
                    p.pos.y = randRange(21.0f, 28.0f);
                    p.pos.x = focusPos.x + randRange(-boxHalf, boxHalf);
                    p.pos.z = focusPos.z + randRange(-boxHalf, boxHalf);
                }

                float distToCam = glm::length(p.pos - focusPos);
                if (distToCam < 1.35f) {
                    continue;
                }
                float nearFade = glm::clamp((distToCam - 1.35f) / 1.65f, 0.0f, 1.0f);

                InstanceData inst;
                inst.pos = p.pos;
                inst.size = p.size;
                inst.color = glm::vec4(0.92f, 0.96f, 1.0f, 0.78f * nearFade);
                inst.softness = 1.0f;
                alphaInstances.push_back(inst);
            }
        }

        //campfire smoke
        for (auto& p : smokeParticles) {
            p.life += dt;
            if (p.life >= p.maxLife) {
                respawnSmoke(p, campfirePos);
            }
            float t = p.life / p.maxLife;
            float sway = std::sin(time * 1.5f + p.phase) * 0.25f + windStrength * 0.65f;
            p.pos.x += (p.vel.x + sway) * dt;
            p.pos.y += p.vel.y * dt;
            p.pos.z += p.vel.z * dt;

            float alpha = std::sin(t * 3.14159f) * 0.22f;
            InstanceData inst;
            inst.pos = p.pos;
            inst.size = p.size * (0.8f + t * 1.9f);
            inst.color = glm::vec4(0.32f, 0.30f, 0.34f, alpha);
            inst.softness = 1.0f;
            alphaInstances.push_back(inst);
        }

        //campfire sparks
        for (auto& p : emberParticles) {
            p.life += dt;
            if (p.life >= p.maxLife) {
                respawnEmber(p, campfirePos);
            }
            float t = p.life / p.maxLife;
            float swirl = std::sin(time * 4.0f + p.phase) * 0.55f;
            p.pos.x += (p.vel.x + swirl + windStrength * 0.45f) * dt;
            p.pos.y += p.vel.y * dt;
            p.pos.z += (p.vel.z + std::cos(time * 3.6f + p.phase) * 0.45f) * dt;

            //flame to ember gradient
            glm::vec3 col = glm::mix(glm::vec3(1.0f, 0.78f, 0.22f), glm::vec3(0.95f, 0.18f, 0.03f), t);
            float alpha = (1.0f - t) * (1.0f - t) * 0.95f;

            InstanceData inst;
            inst.pos = p.pos;
            inst.size = p.size * (1.15f - 0.5f * t);
            inst.color = glm::vec4(col, alpha);
            inst.softness = 0.25f;
            additiveInstances.push_back(inst);
        }
    }

    void ParticleSystem::Draw(const gps::Shader& shader, const glm::mat4& view, const glm::mat4& projection, bool snowEnabled) const {
        (void)snowEnabled;
        if (alphaInstances.empty() && additiveInstances.empty()) return;

        GLboolean blendEnabled = glIsEnabled(GL_BLEND);
        GLboolean cullEnabled = glIsEnabled(GL_CULL_FACE);
        GLint depthMask = GL_TRUE;
        glGetIntegerv(GL_DEPTH_WRITEMASK, &depthMask);

        glEnable(GL_BLEND);
        glDisable(GL_CULL_FACE);
        glDepthMask(GL_FALSE);

        shader.useShaderProgram();
        shader.setMat4("view", view);
        shader.setMat4("projection", projection);

        glBindVertexArray(VAO);

        //snow and smoke pass
        if (!alphaInstances.empty()) {
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            glBindBuffer(GL_ARRAY_BUFFER, instanceVBO);
            glBufferSubData(GL_ARRAY_BUFFER, 0, alphaInstances.size() * sizeof(InstanceData), alphaInstances.data());
            glDrawArraysInstanced(GL_TRIANGLES, 0, 6, static_cast<GLsizei>(alphaInstances.size()));
        }

        //additive sparks pass
        if (!additiveInstances.empty()) {
            glBlendFunc(GL_SRC_ALPHA, GL_ONE);
            glBindBuffer(GL_ARRAY_BUFFER, instanceVBO);
            glBufferSubData(GL_ARRAY_BUFFER, 0, additiveInstances.size() * sizeof(InstanceData), additiveInstances.data());
            glDrawArraysInstanced(GL_TRIANGLES, 0, 6, static_cast<GLsizei>(additiveInstances.size()));
        }

        glBindVertexArray(0);
        glDepthMask(static_cast<GLboolean>(depthMask));
        if (cullEnabled) glEnable(GL_CULL_FACE);
        if (!blendEnabled) glDisable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    }
}
