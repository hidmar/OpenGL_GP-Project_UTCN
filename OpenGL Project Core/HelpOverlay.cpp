#include "HelpOverlay.hpp"
#include "stb_image.h"

#include <algorithm>
#include <iostream>

namespace gps {

    HelpOverlay::~HelpOverlay() {
        if (VBO) glDeleteBuffers(1, &VBO);
        if (VAO) glDeleteVertexArrays(1, &VAO);
        if (textureID) glDeleteTextures(1, &textureID);
    }

    void HelpOverlay::init(const std::string& texturePath) {
        //unit uv quad
        static const float quadUVs[] = {
            0.0f, 0.0f,
            0.0f, 1.0f,
            1.0f, 1.0f,
            0.0f, 0.0f,
            1.0f, 1.0f,
            1.0f, 0.0f
        };

        glGenVertexArrays(1, &VAO);
        glGenBuffers(1, &VBO);
        glBindVertexArray(VAO);
        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferData(GL_ARRAY_BUFFER, sizeof(quadUVs), quadUVs, GL_STATIC_DRAW);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), nullptr);
        glBindVertexArray(0);

        int w = 0, h = 0, ch = 0;
        unsigned char* data = stbi_load(texturePath.c_str(), &w, &h, &ch, 4);
        if (!data) {
            std::cerr << "ERROR: Failed to load HelpOverlay texture: " << texturePath << std::endl;
            return;
        }
        texWidth = w;
        texHeight = h;

        glGenTextures(1, &textureID);
        glBindTexture(GL_TEXTURE_2D, textureID);
        //upload raw rgba
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glBindTexture(GL_TEXTURE_2D, 0);

        stbi_image_free(data);
    }

    void HelpOverlay::Draw(const gps::Shader& shader, int viewportW, int viewportH, float opacity) const {
        if (opacity <= 0.005f || textureID == 0 || viewportW <= 0 || viewportH <= 0) {
            return;
        }

        //top-left floating panel
        float aspect = static_cast<float>(texWidth) / static_cast<float>(std::max(1, texHeight));
        float panelH = static_cast<float>(viewportH) * 0.54f;
        float panelW = panelH * aspect;
        if (panelW > static_cast<float>(viewportW) * 0.44f) {
            panelW = static_cast<float>(viewportW) * 0.44f;
            panelH = panelW / aspect;
        }

        float marginPx = static_cast<float>(viewportH) * 0.028f;
        //slide-in offset
        float slideOffsetPx = (1.0f - opacity) * (-marginPx * 0.7f);

        float leftPx   = marginPx + slideOffsetPx;
        float rightPx  = leftPx + panelW;
        float topPx    = marginPx;
        float bottomPx = topPx + panelH;

        float ndcLeft   = (leftPx   / static_cast<float>(viewportW)) * 2.0f - 1.0f;
        float ndcRight  = (rightPx  / static_cast<float>(viewportW)) * 2.0f - 1.0f;
        float ndcTop    = 1.0f - (topPx    / static_cast<float>(viewportH)) * 2.0f;
        float ndcBottom = 1.0f - (bottomPx / static_cast<float>(viewportH)) * 2.0f;

        GLboolean depthWasEnabled = glIsEnabled(GL_DEPTH_TEST);
        GLboolean cullWasEnabled  = glIsEnabled(GL_CULL_FACE);
        GLboolean blendWasEnabled = glIsEnabled(GL_BLEND);

        glDisable(GL_DEPTH_TEST);
        glDisable(GL_CULL_FACE);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

        shader.useShaderProgram();
        shader.setVec4("uRectNDC", glm::vec4(ndcLeft, ndcTop, ndcRight, ndcBottom));
        shader.setFloat("uAlpha", glm::clamp(opacity, 0.0f, 1.0f));

        glActiveTexture(GL_TEXTURE12);
        glBindTexture(GL_TEXTURE_2D, textureID);
        shader.setInt("uHudTex", 12);

        glBindVertexArray(VAO);
        glDrawArrays(GL_TRIANGLES, 0, 6);
        glBindVertexArray(0);

        glBindTexture(GL_TEXTURE_2D, 0);
        glActiveTexture(GL_TEXTURE0);

        if (!blendWasEnabled) glDisable(GL_BLEND);
        if (cullWasEnabled)   glEnable(GL_CULL_FACE);
        if (depthWasEnabled)  glEnable(GL_DEPTH_TEST);
    }
}
