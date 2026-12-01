#include "BackgroundRenderer.hpp"

#include <glad/glad.h>

BackgroundRenderer::BackgroundRenderer()
    : shader_(
        std::string(BOIDS_ASSET_DIR) + "/shaders/background.vert",
        std::string(BOIDS_ASSET_DIR) + "/shaders/background.frag"
    )
{
    const float vertices[] = {
        -1.0f, -1.0f,
         1.0f, -1.0f,
         1.0f,  1.0f,

        -1.0f, -1.0f,
         1.0f,  1.0f,
        -1.0f,  1.0f
    };

    glGenVertexArrays(1, &VAO_);
    glGenBuffers(1, &VBO_);

    glBindVertexArray(VAO_);

    glBindBuffer(GL_ARRAY_BUFFER, VBO_);
    glBufferData(
        GL_ARRAY_BUFFER,
        sizeof(vertices),
        vertices,
        GL_STATIC_DRAW
    );

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(
        0, 2, GL_FLOAT, GL_FALSE,
        2 * sizeof(float),
        nullptr
    );

    glBindVertexArray(0);
}

BackgroundRenderer::~BackgroundRenderer()
{
    glDeleteVertexArrays(1, &VAO_);
    glDeleteBuffers(1, &VBO_);
}

void BackgroundRenderer::draw(float time)
{
    glDisable(GL_DEPTH_TEST);

    shader_.use();

    glUniform1f(shader_.uniform("time"), time);

    glBindVertexArray(VAO_);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);

    glEnable(GL_DEPTH_TEST);
}