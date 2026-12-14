#ifndef Skybox_hpp
#define Skybox_hpp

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

#include <array>
#include <string>

namespace gps {

    class Skybox {
    public:
        Skybox() = default;
        Skybox(const Skybox&) = delete;
        Skybox& operator=(const Skybox&) = delete;
        ~Skybox();

        void loadCubemaps(const std::string& duskDir, const std::string& nightDir);
        void Draw(const gps::Shader& shader, const glm::mat4& view, const glm::mat4& projection,
                  float nightFactor, const glm::vec3& fogColor, bool enableFog) const;

    private:
        GLuint cubemapDusk = 0;
        GLuint cubemapNight = 0;
        GLuint VAO = 0;
        GLuint VBO = 0;

        GLuint loadCubemapDir(const std::string& dir) const;
        void setupCube();
    };
}

#endif /* Skybox_hpp */
