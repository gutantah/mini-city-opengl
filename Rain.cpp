//
// Created by Radu Vaduva on 28/11/2026.
//

#include "Rain.hpp"
#include <cstdlib>

namespace gps {
    Rain::Rain(int numDrops)
        : numDrops(numDrops), active(false), windOffsetX(-0.06f), rainVAO(0), rainVBO(0) {
            drops.resize(numDrops);
            vertices.resize(numDrops*2);
    }
    Rain::~Rain() {
        if (rainVBO != 0) { glDeleteBuffers(1, &rainVBO); }
        if (rainVAO != 0) { glDeleteVertexArrays(1, &rainVAO); }
    }
    float Rain::randomFloat(float minVal, float maxVal) {
        return minVal + (float)rand() / (float)RAND_MAX * (maxVal - minVal);
    }
    void Rain::init(glm::vec3 initialCameraPos) {
        rainShader.loadShader("shaders/rain.vert", "shaders/rain.frag");
        for (int i = 0; i < numDrops; i++) {
            drops[i].pos = glm::vec3 (
                initialCameraPos.x + randomFloat(-20.0f, 20.0f),
                initialCameraPos.y + randomFloat(-20.0f, 20.0f),
                initialCameraPos.z + randomFloat(-20.0f, 20.0f)
                );
            drops[i].speed = randomFloat(14.0f, 22.0f);
            drops[i].length = randomFloat(0.25f, 0.45f);
        }
        glGenVertexArrays(1, &rainVAO);
        glGenBuffers(1, &rainVBO);
        glBindVertexArray(rainVAO);
        glBindBuffer(GL_ARRAY_BUFFER, rainVBO);
        glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(glm::vec3), nullptr, GL_DYNAMIC_DRAW);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
        glBindVertexArray(0);
    }

    void Rain::update(float deltaTime, glm::vec3 cameraPos) {
        if (!active) { return; }
        for (int i = 0; i < numDrops; i++) {
            drops[i].pos.y -= drops[i].speed * deltaTime;
            drops[i].pos.x += windOffsetX * drops[i].speed * deltaTime;
            if (drops[i].pos.y < -1.2f || drops[i].pos.y < cameraPos.y - 10.0f) {
                drops[i].pos.y = cameraPos.y + randomFloat(12.0f, 22.0f);
                drops[i].pos.x = cameraPos.x + randomFloat(-20.0f, 20.0f);
                drops[i].pos.z = cameraPos.z + randomFloat(-20.0f, 20.0f);
            }

            if (drops[i].pos.x - cameraPos.x > 20.0f)  drops[i].pos.x -= 40.0f;
            if (drops[i].pos.x - cameraPos.x < -20.0f) drops[i].pos.x += 40.0f;
            if (drops[i].pos.z - cameraPos.z > 20.0f)  drops[i].pos.z -= 40.0f;
            if (drops[i].pos.z - cameraPos.z < -20.0f) drops[i].pos.z += 40.0f;

            vertices[i * 2]     = drops[i].pos;
            vertices[i * 2 + 1] = drops[i].pos + glm::vec3(windOffsetX * drops[i].length, -drops[i].length, 0.0f);
        }
        glBindBuffer(GL_ARRAY_BUFFER, rainVBO);
        glBufferSubData(GL_ARRAY_BUFFER, 0, vertices.size() * sizeof(glm::vec3), vertices.data());
        glBindBuffer(GL_ARRAY_BUFFER, 0);
    }

    void Rain::draw(const glm::mat4& view, const glm::mat4& projection) {
        if (!active) { return; }
        rainShader.useShaderProgram();

        glUniformMatrix4fv(glGetUniformLocation(rainShader.shaderProgram, "view"), 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(glGetUniformLocation(rainShader.shaderProgram, "projection"), 1, GL_FALSE, glm::value_ptr(projection));
        glUniform4f(glGetUniformLocation(rainShader.shaderProgram, "rainColor"), 0.75f, 0.82f, 0.92f, 0.45f);

        glDepthMask(GL_FALSE);
        glBindVertexArray(rainVAO);
        glDrawArrays(GL_LINES, 0, numDrops*2);
        glBindVertexArray(0);
        glDepthMask(GL_TRUE);
    }
}
