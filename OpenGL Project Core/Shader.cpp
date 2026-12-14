#include "Shader.hpp"

namespace gps {

    std::string Shader::readShaderFile(const std::string& fileName) {
        std::ifstream shaderFile(fileName);
        if (!shaderFile.is_open()) {
            std::cerr << "ERROR: Failed to open shader file: " << fileName << std::endl;
            return "";
        }
        std::stringstream shaderStringStream;
        shaderStringStream << shaderFile.rdbuf();
        shaderFile.close();
        return shaderStringStream.str();
    }

    bool Shader::shaderCompileLog(GLuint shaderId, const std::string& path) {
        GLint success = 0;
        GLchar infoLog[1024];
        glGetShaderiv(shaderId, GL_COMPILE_STATUS, &success);
        if (!success) {
            glGetShaderInfoLog(shaderId, sizeof(infoLog), nullptr, infoLog);
            std::cerr << "Shader compilation error (" << path << "):\n" << infoLog << std::endl;
            return false;
        }
        return true;
    }

    bool Shader::shaderLinkLog(GLuint shaderProgramId, const std::string& vertPath, const std::string& fragPath) {
        GLint success = 0;
        GLchar infoLog[1024];
        glGetProgramiv(shaderProgramId, GL_LINK_STATUS, &success);
        if (!success) {
            glGetProgramInfoLog(shaderProgramId, sizeof(infoLog), nullptr, infoLog);
            std::cerr << "Shader linking error (" << vertPath << ", " << fragPath << "):\n" << infoLog << std::endl;
            return false;
        }
        return true;
    }

    void Shader::loadShader(std::string vertexShaderFileName, std::string fragmentShaderFileName) {
        uniformCache.clear();

        std::string v = readShaderFile(vertexShaderFileName);
        const GLchar* vertexShaderString = v.c_str();
        GLuint vertexShader = glCreateShader(GL_VERTEX_SHADER);
        glShaderSource(vertexShader, 1, &vertexShaderString, nullptr);
        glCompileShader(vertexShader);
        if (!shaderCompileLog(vertexShader, vertexShaderFileName)) {
            throw std::runtime_error("Vertex shader compilation failed: " + vertexShaderFileName);
        }

        std::string f = readShaderFile(fragmentShaderFileName);
        const GLchar* fragmentShaderString = f.c_str();
        GLuint fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
        glShaderSource(fragmentShader, 1, &fragmentShaderString, nullptr);
        glCompileShader(fragmentShader);
        if (!shaderCompileLog(fragmentShader, fragmentShaderFileName)) {
            glDeleteShader(vertexShader);
            throw std::runtime_error("Fragment shader compilation failed: " + fragmentShaderFileName);
        }

        this->shaderProgram = glCreateProgram();
        glAttachShader(this->shaderProgram, vertexShader);
        glAttachShader(this->shaderProgram, fragmentShader);
        glLinkProgram(this->shaderProgram);
        glDeleteShader(vertexShader);
        glDeleteShader(fragmentShader);

        if (!shaderLinkLog(this->shaderProgram, vertexShaderFileName, fragmentShaderFileName)) {
            throw std::runtime_error("Shader program linking failed: " + vertexShaderFileName + " + " + fragmentShaderFileName);
        }
    }

    void Shader::useShaderProgram() const {
        glUseProgram(this->shaderProgram);
    }

    GLint Shader::getUniformLocation(const std::string& name) const {
        auto it = uniformCache.find(name);
        if (it != uniformCache.end()) {
            return it->second;
        }
        GLint loc = glGetUniformLocation(this->shaderProgram, name.c_str());
        uniformCache[name] = loc;
        return loc;
    }

    void Shader::setBool(const std::string& name, bool value) const {
        GLint loc = getUniformLocation(name);
        if (loc != -1) glUniform1i(loc, static_cast<int>(value));
    }

    void Shader::setInt(const std::string& name, int value) const {
        GLint loc = getUniformLocation(name);
        if (loc != -1) glUniform1i(loc, value);
    }

    void Shader::setFloat(const std::string& name, float value) const {
        GLint loc = getUniformLocation(name);
        if (loc != -1) glUniform1f(loc, value);
    }

    void Shader::setVec2(const std::string& name, const glm::vec2& value) const {
        GLint loc = getUniformLocation(name);
        if (loc != -1) glUniform2fv(loc, 1, glm::value_ptr(value));
    }

    void Shader::setVec3(const std::string& name, const glm::vec3& value) const {
        GLint loc = getUniformLocation(name);
        if (loc != -1) glUniform3fv(loc, 1, glm::value_ptr(value));
    }

    void Shader::setVec4(const std::string& name, const glm::vec4& value) const {
        GLint loc = getUniformLocation(name);
        if (loc != -1) glUniform4fv(loc, 1, glm::value_ptr(value));
    }

    void Shader::setMat3(const std::string& name, const glm::mat3& mat) const {
        GLint loc = getUniformLocation(name);
        if (loc != -1) glUniformMatrix3fv(loc, 1, GL_FALSE, glm::value_ptr(mat));
    }

    void Shader::setMat4(const std::string& name, const glm::mat4& mat) const {
        GLint loc = getUniformLocation(name);
        if (loc != -1) glUniformMatrix4fv(loc, 1, GL_FALSE, glm::value_ptr(mat));
    }
}
