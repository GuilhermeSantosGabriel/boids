#pragma once

#include "Shader.hpp"
#include <glad/glad.h>
#include <glm/glm.hpp>

class AquariumRenderer {
public:
    AquariumRenderer();
    ~AquariumRenderer();

    AquariumRenderer(const AquariumRenderer&) = delete;
    AquariumRenderer& operator=(const AquariumRenderer&) = delete;

    void draw(const glm::mat4& view, const glm::mat4& projection);

private:
    Shader shader_;
    Shader floorShader_;

    GLuint vao_ = 0;
    GLuint vbo_ = 0;

    GLuint floorVao_ = 0;
    GLuint floorVbo_ = 0;
};