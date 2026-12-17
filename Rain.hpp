//
// Created by Radu Vaduva on 28/11/2026.
//

#ifndef RAIN_HPP
#define RAIN_HPP

#if defined (__APPLE__)
    #define GLFW_INCLUDE_GLCOREARB
    #define GL_SILENCE_DEPRECATION
#else
    #define GLEW_STATIC
    #include <GL/glew.h>
#endif

#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <vector>
#include "Shader.hpp"

namespace gps {
    struct RainDrop {
        glm::vec3 pos;
        float speed;
        float length;
    };

    class Rain {
    public:
        Rain(int numDrops = 3000);
        ~Rain();
        void init(glm::vec3 initialCameraPos);
        void update(float deltaTime, glm::vec3 cameraPos);
        void draw(const glm::mat4& view, const glm::mat4& projection);

        void toggle(){active = !active;}
        void setActive(bool state){active = state;}
        bool isActive(){return active;}

        private:
        int numDrops;
        bool active;
        float windOffsetX;

        gps::Shader rainShader;
        GLuint rainVAO;
        GLuint rainVBO;

        std::vector<RainDrop> drops;
        std::vector<glm::vec3> vertices;

        float randomFloat(float minVal, float maxVal);
    };
}

#endif //RAIN_HPP
