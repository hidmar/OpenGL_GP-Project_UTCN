#include "Mesh.hpp"

namespace gps {

    namespace {
        GLuint getDummyTexture(bool isNormal) {
            static GLuint dummyWhite = 0;
            static GLuint dummyFlatNormal = 0;
            if (dummyWhite == 0) {
                const unsigned char whitePx[4] = {255, 255, 255, 255};
                glGenTextures(1, &dummyWhite);
                glBindTexture(GL_TEXTURE_2D, dummyWhite);
                glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, whitePx);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

                const unsigned char normPx[4] = {128, 128, 255, 255};
                glGenTextures(1, &dummyFlatNormal);
                glBindTexture(GL_TEXTURE_2D, dummyFlatNormal);
                glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, normPx);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

                glBindTexture(GL_TEXTURE_2D, 0);
            }
            return isNormal ? dummyFlatNormal : dummyWhite;
        }
    }

    Mesh::Mesh(std::vector<Vertex> vertices, std::vector<GLuint> indices, std::vector<Texture> textures, Material material)
        : vertices(std::move(vertices)),
          indices(std::move(indices)),
          textures(std::move(textures)),
          material(material) {
        this->setupMesh();
    }

    Buffers Mesh::getBuffers() const {
        return this->buffers;
    }

    void Mesh::Draw(const gps::Shader& shader, bool bindMaterials) const {
        shader.useShaderProgram();

        if (bindMaterials) {
            GLuint diffTex = 0;
            GLuint specTex = 0;
            GLuint normTex = 0;

            for (const auto& tex : textures) {
                if (tex.id == 0) continue;
                if (tex.type == "diffuseTexture" && diffTex == 0) {
                    diffTex = tex.id;
                } else if (tex.type == "specularTexture" && specTex == 0) {
                    specTex = tex.id;
                } else if (tex.type == "normalTexture" && normTex == 0) {
                    normTex = tex.id;
                }
            }

            bool hasDiffuse = (diffTex != 0);
            bool hasSpecular = (specTex != 0);
            bool hasNormal = (normTex != 0);

            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, hasDiffuse ? diffTex : getDummyTexture(false));
            shader.setInt("diffuseTexture", 0);

            glActiveTexture(GL_TEXTURE1);
            glBindTexture(GL_TEXTURE_2D, hasSpecular ? specTex : getDummyTexture(false));
            shader.setInt("specularTexture", 1);

            glActiveTexture(GL_TEXTURE2);
            glBindTexture(GL_TEXTURE_2D, hasNormal ? normTex : getDummyTexture(true));
            shader.setInt("normalTexture", 2);

            shader.setBool("hasDiffuseTex", hasDiffuse);
            shader.setBool("hasSpecularTex", hasSpecular);
            shader.setBool("hasNormalTex", hasNormal);

            shader.setVec3("materialDiffuse", material.diffuse);
            shader.setVec3("materialSpecular", material.specular);
            shader.setFloat("materialShininess", material.shininess);
            shader.setFloat("materialAlpha", material.alpha);
        }

        glBindVertexArray(this->buffers.VAO);
        glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(this->indices.size()), GL_UNSIGNED_INT, nullptr);
        glBindVertexArray(0);
    }

    void Mesh::setupMesh() {
        glGenVertexArrays(1, &this->buffers.VAO);
        glGenBuffers(1, &this->buffers.VBO);
        glGenBuffers(1, &this->buffers.EBO);

        glBindVertexArray(this->buffers.VAO);

        glBindBuffer(GL_ARRAY_BUFFER, this->buffers.VBO);
        glBufferData(GL_ARRAY_BUFFER, this->vertices.size() * sizeof(Vertex), this->vertices.data(), GL_STATIC_DRAW);

        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, this->buffers.EBO);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, this->indices.size() * sizeof(GLuint), this->indices.data(), GL_STATIC_DRAW);

        //position
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<GLvoid*>(offsetof(Vertex, Position)));
        //normal
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<GLvoid*>(offsetof(Vertex, Normal)));
        //texcoords
        glEnableVertexAttribArray(2);
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<GLvoid*>(offsetof(Vertex, TexCoords)));
        //tangent and handedness
        glEnableVertexAttribArray(3);
        glVertexAttribPointer(3, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<GLvoid*>(offsetof(Vertex, Tangent)));

        glBindVertexArray(0);
    }
}
