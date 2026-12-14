#ifndef ParticleSystem_hpp
#define ParticleSystem_hpp

#if defined (__APPLE__)
    #ifndef GL_SILENCE_DEPRECATION
        #define GL_SILENCE_DEPRECATION
    #endif
    #include <OpenGL/gl3.h>
#else
    #define GLEW_STATIC
    #include <GL/glew.h>
#endif

#include <glm/glm.hpp>
#include "Shader.hpp"

#include <random>
#include <vector>

namespace gps {

    class ParticleSystem {
    public:
        ParticleSystem() = default;
        ParticleSystem(const ParticleSystem&) = delete;
        ParticleSystem& operator=(const ParticleSystem&) = delete;
        ~ParticleSystem();

        void init(size_t snowCount = 1500, size_t emberCount = 100, size_t smokeCount = 40);
        void update(float dt, float time, const glm::vec3& focusPos, const glm::vec3& campfirePos, float windStrength, bool snowEnabled);
        void Draw(const gps::Shader& shader, const glm::mat4& view, const glm::mat4& projection, bool snowEnabled) const;

    private:
        struct Particle {
            glm::vec3 pos{0.0f};
            glm::vec3 vel{0.0f};
            float life = 0.0f;
            float maxLife = 1.0f;
            float size = 0.1f;
            float phase = 0.0f;
            int kind = 0; //snow, ember, smoke
        };

        struct InstanceData {
            glm::vec3 pos;
            float size;
            glm::vec4 color;
            float softness; //sharp to soft
        };

        std::vector<Particle> snowParticles;
        std::vector<Particle> emberParticles;
        std::vector<Particle> smokeParticles;

        std::vector<InstanceData> alphaInstances;
        std::vector<InstanceData> additiveInstances;

        GLuint VAO = 0;
        GLuint quadVBO = 0;
        GLuint instanceVBO = 0;
        size_t maxInstances = 0;

        std::mt19937 rng{42};

        float randRange(float lo, float hi);
        void respawnSnow(Particle& p, const glm::vec3& center, bool randomY);
        void respawnEmber(Particle& p, const glm::vec3& emitter);
        void respawnSmoke(Particle& p, const glm::vec3& emitter);
    };
}

#endif /* ParticleSystem_hpp */
