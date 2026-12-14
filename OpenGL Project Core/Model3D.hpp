#ifndef Model3D_hpp
#define Model3D_hpp

#include "Mesh.hpp"

#include "tiny_obj_loader.h"
#include "stb_image.h"

#include <iostream>
#include <string>
#include <vector>

namespace gps {

    struct AABB {
        glm::vec3 min{0.0f};
        glm::vec3 max{0.0f};
    };

    class Model3D {

    public:
        Model3D() = default;
        Model3D(const Model3D&) = delete;
        Model3D& operator=(const Model3D&) = delete;
        ~Model3D();

        void LoadModel(const std::string& fileName, const std::string& excludeShape = "");
        void LoadModelWithBase(const std::string& fileName, const std::string& basePath, const std::string& excludeShape = "");

        void Draw(const gps::Shader& shaderProgram, bool bindMaterials = true) const;

        AABB getLocalAABB() const;

    private:
        std::vector<gps::Mesh> meshes;
        std::vector<gps::Texture> loadedTextures;
        AABB localAABB;

        void ReadOBJ(const std::string& fileName, const std::string& basePath, const std::string& excludeShape);
        gps::Texture LoadTexture(const std::string& path, const std::string& type);
        GLuint ReadTextureFromFile(const char* file_name, bool isSRGB, bool convertBumpIfGrayscale);
    };
}

#endif /* Model3D_hpp */
