#ifndef Shader_hpp
#define Shader_hpp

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
#include <glm/gtc/type_ptr.hpp>

#include <fstream>
#include <sstream>
#include <iostream>
#include <string>
#include <unordered_map>

namespace gps {

    class Shader {

    public:
        GLuint shaderProgram = 0;

        void loadShader(std::string vertexShaderFileName, std::string fragmentShaderFileName);
        void useShaderProgram() const;

        GLint getUniformLocation(const std::string& name) const;
        void setBool(const std::string& name, bool value) const;
        void setInt(const std::string& name, int value) const;
        void setFloat(const std::string& name, float value) const;
        void setVec2(const std::string& name, const glm::vec2& value) const;
        void setVec3(const std::string& name, const glm::vec3& value) const;
        void setVec4(const std::string& name, const glm::vec4& value) const;
        void setMat3(const std::string& name, const glm::mat3& mat) const;
        void setMat4(const std::string& name, const glm::mat4& mat) const;

    private:
        mutable std::unordered_map<std::string, GLint> uniformCache;
        std::string readShaderFile(const std::string& fileName);
        bool shaderCompileLog(GLuint shaderId, const std::string& path);
        bool shaderLinkLog(GLuint shaderProgramId, const std::string& vertPath, const std::string& fragPath);
    };

}

#endif /* Shader_hpp */
