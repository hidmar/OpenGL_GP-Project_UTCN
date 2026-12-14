#ifndef Terrain_hpp
#define Terrain_hpp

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

    struct TerrainVertex {
        glm::vec3 Position;
        glm::vec3 Normal;
        glm::vec2 TexCoords;
        glm::vec3 Tangent;
        glm::vec3 SplatWeights; //moss, snow, path
    };

    class Terrain {
    public:
        Terrain() = default;
        Terrain(const Terrain&) = delete;
        Terrain& operator=(const Terrain&) = delete;
        ~Terrain();

        void generate(float size = 180.0f, int resolution = 145, unsigned int seed = 1337);
        void loadTextures(
            const std::string& mossColorPath, const std::string& mossNormalPath,
            const std::string& snowColorPath, const std::string& snowNormalPath,
            const std::string& pathColorPath, const std::string& pathNormalPath
        );

        void Draw(const gps::Shader& shader, bool bindTextures = true) const;

        float getHeightAt(float x, float z) const;
        glm::vec3 getNormalAt(float x, float z) const;
        float getHalfSize() const { return terrainSize * 0.5f; }

    private:
        float terrainSize = 180.0f;
        int gridRes = 145;
        unsigned int noiseSeed = 1337;

        std::vector<float> heights;
        std::vector<glm::vec3> normals;
        std::vector<GLuint> indices;

        GLuint VAO = 0, VBO = 0, EBO = 0;
        GLuint mossColorTex = 0, mossNormalTex = 0;
        GLuint snowColorTex = 0, snowNormalTex = 0;
        GLuint pathColorTex = 0, pathNormalTex = 0;

        float hash2D(int ix, int iz) const;
        float valueNoise(float x, float z) const;
        float fbm(float x, float z, int octaves) const;
        float computeProceduralHeight(float x, float z) const;
        float computePathWeight(float x, float z) const;
        GLuint loadTexture2D(const std::string& path, bool isSRGB) const;
    };
}

#endif /* Terrain_hpp */
