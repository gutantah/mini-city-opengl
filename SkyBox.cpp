#include "SkyBox.hpp"

namespace gps {

    SkyBox::SkyBox() : skyboxVAO(0), skyboxVBO(0), cubemapTexture(0) {
    }

    SkyBox::~SkyBox() {
        Cleanup();
    }

    void SkyBox::Cleanup() {
        if (cubemapTexture != 0) {
            glDeleteTextures(1, &cubemapTexture);
            cubemapTexture = 0;
        }
        if (skyboxVBO != 0) {
            glDeleteBuffers(1, &skyboxVBO);
            skyboxVBO = 0;
        }
        if (skyboxVAO != 0) {
            glDeleteVertexArrays(1, &skyboxVAO);
            skyboxVAO = 0;
        }
    }

    void SkyBox::Load(std::vector<const GLchar*> cubeMapFaces) {
        cubemapTexture = LoadSkyBoxTextures(cubeMapFaces);
        InitSkyBox();
    }

    void SkyBox::Draw(gps::Shader shaderProgram, glm::mat4 viewMatrix, glm::mat4 projectionMatrix) {
        shaderProgram.useShaderProgram();

        // moves the skybox along the camera
        glm::mat4 transformedView = glm::mat4(glm::mat3(viewMatrix));
        glUniformMatrix4fv(
            glGetUniformLocation(shaderProgram.shaderProgram, "view"),
            1, GL_FALSE, glm::value_ptr(transformedView)
        );
        glUniformMatrix4fv(
            glGetUniformLocation(shaderProgram.shaderProgram, "projection"),
            1, GL_FALSE, glm::value_ptr(projectionMatrix)
        );

        glDepthFunc(GL_LEQUAL);
        glDepthMask(GL_FALSE);

        GLboolean cullEnabled = glIsEnabled(GL_CULL_FACE);
        if (cullEnabled) {
            glDisable(GL_CULL_FACE);
        }

        glBindVertexArray(skyboxVAO);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_CUBE_MAP, cubemapTexture);
        glUniform1i(glGetUniformLocation(shaderProgram.shaderProgram, "skybox"), 0);
        glDrawArrays(GL_TRIANGLES, 0, 36);
        glBindVertexArray(0);

        if (cullEnabled) {
            glEnable(GL_CULL_FACE);
        }
        glDepthMask(GL_TRUE);
        glDepthFunc(GL_LESS);
    }

    GLuint SkyBox::LoadSkyBoxTextures(std::vector<const GLchar*> skyBoxFaces) {
        GLuint textureID;
        glGenTextures(1, &textureID);
        glBindTexture(GL_TEXTURE_CUBE_MAP, textureID);

        int width, height, n;
        unsigned char* image;
        int force_channels = 3;

        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

        for (GLuint i = 0; i < skyBoxFaces.size(); i++) {
            image = stbi_load(skyBoxFaces[i], &width, &height, &n, force_channels);
            if (!image) {
                fprintf(stderr, "ERROR: could not load %s\n", skyBoxFaces[i]);
                continue;
            }
            glTexImage2D(
                GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0,
                GL_SRGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, image
            );
            stbi_image_free(image);
        }

        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
        glBindTexture(GL_TEXTURE_CUBE_MAP, 0);

        return textureID;
    }

    void SkyBox::InitSkyBox() {
        GLfloat skyboxVertices[] = {
            -1.0f,  1.0f, -1.0f,
            -1.0f, -1.0f, -1.0f,
             1.0f, -1.0f, -1.0f,
             1.0f, -1.0f, -1.0f,
             1.0f,  1.0f, -1.0f,
            -1.0f,  1.0f, -1.0f,

            -1.0f, -1.0f,  1.0f,
            -1.0f, -1.0f, -1.0f,
            -1.0f,  1.0f, -1.0f,
            -1.0f,  1.0f, -1.0f,
            -1.0f,  1.0f,  1.0f,
            -1.0f, -1.0f,  1.0f,

             1.0f, -1.0f, -1.0f,
             1.0f, -1.0f,  1.0f,
             1.0f,  1.0f,  1.0f,
             1.0f,  1.0f,  1.0f,
             1.0f,  1.0f, -1.0f,
             1.0f, -1.0f, -1.0f,

            -1.0f, -1.0f,  1.0f,
            -1.0f,  1.0f,  1.0f,
             1.0f,  1.0f,  1.0f,
             1.0f,  1.0f,  1.0f,
             1.0f, -1.0f,  1.0f,
            -1.0f, -1.0f,  1.0f,

            -1.0f,  1.0f, -1.0f,
             1.0f,  1.0f, -1.0f,
             1.0f,  1.0f,  1.0f,
             1.0f,  1.0f,  1.0f,
            -1.0f,  1.0f,  1.0f,
            -1.0f,  1.0f, -1.0f,

            -1.0f, -1.0f, -1.0f,
            -1.0f, -1.0f,  1.0f,
             1.0f, -1.0f, -1.0f,
             1.0f, -1.0f, -1.0f,
            -1.0f, -1.0f,  1.0f,
             1.0f, -1.0f,  1.0f
        };

        glGenVertexArrays(1, &skyboxVAO);
        glGenBuffers(1, &skyboxVBO);

        glBindVertexArray(skyboxVAO);
        glBindBuffer(GL_ARRAY_BUFFER, skyboxVBO);
        glBufferData(GL_ARRAY_BUFFER, sizeof(skyboxVertices), &skyboxVertices, GL_STATIC_DRAW);

        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(GLfloat), (GLvoid*)0);

        glBindVertexArray(0);
    }

    GLuint SkyBox::GetTextureId() {
        return cubemapTexture;
    }

}
