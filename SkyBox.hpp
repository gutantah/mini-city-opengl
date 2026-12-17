//
//  SkyBox.hpp
//  Mini_City (Lab 10)
//

#ifndef SkyBox_hpp
#define SkyBox_hpp

#if defined (__APPLE__)
    #define GL_SILENCE_DEPRECATION
    #include <OpenGL/gl3.h>
#else
    #define GLEW_STATIC
    #include <GL/glew.h>
#endif

#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <vector>
#include <stdio.h>

#include "Shader.hpp"
#include "stb_image.h"

namespace gps {
    class SkyBox {
    public:
        SkyBox();
        ~SkyBox();
        void Load(std::vector<const GLchar*> cubeMapFaces);
        void Draw(gps::Shader shaderProgram, glm::mat4 viewMatrix, glm::mat4 projectionMatrix);
        GLuint GetTextureId();
        void Cleanup();

    private:
        GLuint skyboxVAO;
        GLuint skyboxVBO;
        GLuint cubemapTexture;
        GLuint LoadSkyBoxTextures(std::vector<const GLchar*> cubeMapFaces);
        void InitSkyBox();
    };
}

#endif /* SkyBox_hpp */
