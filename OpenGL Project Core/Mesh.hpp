#ifndef Mesh_hpp
#define Mesh_hpp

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
#include <vector>

namespace gps {

    struct Vertex {
        glm::vec3 Position{0.0f};
        glm::vec3 Normal{0.0f, 1.0f, 0.0f};
        glm::vec2 TexCoords{0.0f};
        glm::vec4 Tangent{1.0f, 0.0f, 0.0f, 1.0f};
    };

    struct Texture {
        GLuint id = 0;
        //diffuse, specular, normal
        std::string type;
        std::string path;
    };

    struct Material {
        glm::vec3 ambient{0.15f};
        glm::vec3 diffuse{0.8f};
        glm::vec3 specular{0.25f};
        float shininess = 32.0f;
        float alpha = 1.0f;
    };

    struct Buffers {
        GLuint VAO = 0;
        GLuint VBO = 0;
        GLuint EBO = 0;
    };

    class Mesh {

    public:
        std::vector<Vertex> vertices;
        std::vector<GLuint> indices;
        std::vector<Texture> textures;
        Material material;

        Mesh(std::vector<Vertex> vertices, std::vector<GLuint> indices, std::vector<Texture> textures, Material material = Material{});

        Buffers getBuffers() const;

        void Draw(const gps::Shader& shader, bool bindMaterials = true) const;

    private:
        Buffers buffers;
        void setupMesh();
    };

}

#endif /* Mesh_hpp */
