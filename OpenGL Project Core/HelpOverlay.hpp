#ifndef HelpOverlay_hpp
#define HelpOverlay_hpp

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

#include <string>

namespace gps {

    class HelpOverlay {
    public:
        HelpOverlay() = default;
        HelpOverlay(const HelpOverlay&) = delete;
        HelpOverlay& operator=(const HelpOverlay&) = delete;
        ~HelpOverlay();

        void init(const std::string& texturePath);
        void Draw(const gps::Shader& shader, int viewportW, int viewportH, float opacity) const;

    private:
        GLuint VAO = 0;
        GLuint VBO = 0;
        GLuint textureID = 0;
        int texWidth = 680;
        int texHeight = 860;
    };
}

#endif /* HelpOverlay_hpp */
