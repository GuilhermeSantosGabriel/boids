#include "FishRenderer.hpp"
#include "stb_image.h"

#include <glm/gtc/type_ptr.hpp>

#include <iostream>
#include <stdexcept>
#include <cstddef>
#include <cmath>

namespace {

GLuint loadTexture(const std::string& texturePath)
{
    int width = 0;
    int height = 0;
    int channels = 0;

    stbi_set_flip_vertically_on_load(true);

    unsigned char* pixels = stbi_load(
        texturePath.c_str(),
        &width,
        &height,
        &channels,
        STBI_rgb_alpha
    );

    if (!pixels) {
        throw std::runtime_error(
            "Could not load fish texture: " + texturePath +
            " (" + stbi_failure_reason() + ")"
        );
    }

    GLuint texture = 0;
    glGenTextures(1, &texture);

    glBindTexture(GL_TEXTURE_2D, texture);

    glTexImage2D(
        GL_TEXTURE_2D,
        0,
        GL_RGBA8,
        width,
        height,
        0,
        GL_RGBA,
        GL_UNSIGNED_BYTE,
        pixels
    );

    glGenerateMipmap(GL_TEXTURE_2D);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

    stbi_image_free(pixels);

    std::cout << "Loaded fish texture: "
              << texturePath << " (" << width << "x" << height << ")\n";

    return texture;
}

}

FishRenderer::FishRenderer(const std::vector<FishSchool>& schools)
    : shader_(
        std::string(BOIDS_ASSET_DIR) + "/shaders/fish.vert",
        std::string(BOIDS_ASSET_DIR) + "/shaders/fish.frag"
    )
{
    // Load every texture belonging to every school.
    textures_.resize(schools.size());

    try {
        for (std::size_t schoolId = 0; schoolId < schools.size(); ++schoolId) {
            const FishSchool& school = schools[schoolId];

            if (school.textures.empty()) {
                throw std::runtime_error(
                    "Fish school '" + school.name + "' has no textures."
                );
            }

            textures_[schoolId].reserve(school.textures.size());

            for (const std::string& texturePath : school.textures) {
                textures_[schoolId].push_back(loadTexture(texturePath));
            }
        }
    }
    catch (...) {
        for (const auto& schoolTextures : textures_) {
            for (GLuint texture : schoolTextures) {
                if (texture)
                    glDeleteTextures(1, &texture);
            }
        }

        throw;
    }

    // Two triangles forming a camera-facing rectangle.
    // Fish artwork points right (+X).
    constexpr float vertices[] = {
    // local x, local y, u, v
    -0.5f, -0.5f, 1.0f, 0.0f,
    0.5f, -0.5f, 0.0f, 0.0f,
    0.5f,  0.5f, 0.0f, 1.0f,

    -0.5f, -0.5f, 1.0f, 0.0f,
    0.5f,  0.5f, 0.0f, 1.0f,
    -0.5f,  0.5f, 1.0f, 1.0f
};

    glGenVertexArrays(1, &vao_);
    glGenBuffers(1, &vertexBuffer_);
    glGenBuffers(1, &instanceBuffer_);

    glBindVertexArray(vao_);

    // Static fish rectangle geometry.
    glBindBuffer(GL_ARRAY_BUFFER, vertexBuffer_);
    glBufferData(
        GL_ARRAY_BUFFER,
        sizeof(vertices),
        vertices,
        GL_STATIC_DRAW
    );

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(
        0, 2, GL_FLOAT, GL_FALSE,
        4 * sizeof(float), nullptr
    );

    glEnableVertexAttribArray(1);
    glVertexAttribPointer(
        1, 2, GL_FLOAT, GL_FALSE,
        4 * sizeof(float),
        reinterpret_cast<void*>(2 * sizeof(float))
    );

    // fish sutff
    glBindBuffer(GL_ARRAY_BUFFER, instanceBuffer_);
    glBufferData(GL_ARRAY_BUFFER, 1, nullptr, GL_DYNAMIC_DRAW);

    glEnableVertexAttribArray(2);
    glVertexAttribPointer(
        2, 3, GL_FLOAT, GL_FALSE,
        sizeof(InstanceData),
        reinterpret_cast<void*>(offsetof(InstanceData, position))
    );
    glVertexAttribDivisor(2, 1);

    glEnableVertexAttribArray(3);
    glVertexAttribPointer(
        3, 1, GL_FLOAT, GL_FALSE,
        sizeof(InstanceData),
        reinterpret_cast<void*>(offsetof(InstanceData, angle))
    );
    glVertexAttribDivisor(3, 1);

    glEnableVertexAttribArray(4);
    glVertexAttribPointer(
        4, 1, GL_FLOAT, GL_FALSE,
        sizeof(InstanceData),
        reinterpret_cast<void*>(offsetof(InstanceData, scale))
    );
    glVertexAttribDivisor(4, 1);

    // Horizontal flip flag.
    glEnableVertexAttribArray(5);
    glVertexAttribPointer(
        5, 1, GL_FLOAT, GL_FALSE,
        sizeof(InstanceData),
        reinterpret_cast<void*>(offsetof(InstanceData, flip))
    );
    glVertexAttribDivisor(5, 1);

    glBindVertexArray(0);

    
}

FishRenderer::~FishRenderer()
{
    for (const auto& schoolTextures : textures_) {
        for (GLuint texture : schoolTextures) {
            if (texture)
                glDeleteTextures(1, &texture);
        }
    }

    if (instanceBuffer_)
        glDeleteBuffers(1, &instanceBuffer_);

    if (vertexBuffer_)
        glDeleteBuffers(1, &vertexBuffer_);

    if (vao_)
        glDeleteVertexArrays(1, &vao_);
}

void FishRenderer::draw(
    const std::vector<Boid>& boids,
    const std::vector<FishSchool>& schools,
    const glm::mat4& view,
    const glm::mat4& projection,
    const glm::vec3& cameraRight,
    const glm::vec3& cameraUp
)
{
    std::vector<std::vector<std::vector<InstanceData>>> grouped(schools.size());

    for (std::size_t i = 0; i < schools.size(); ++i) {
        grouped[i].resize(schools[i].textures.size());
    }

    for (const Boid& boid : boids) {
        if (boid.schoolId >= schools.size())
            continue;

        if (boid.textureId >= schools[boid.schoolId].textures.size())
            continue;

        const float horizontal = glm::dot(boid.velocity, cameraRight);
        const float vertical = glm::dot(boid.velocity, cameraUp);

        const float flip = horizontal < 0.0f ? 1.0f : 0.0f;

        float angle = 0.0f;

        if (horizontal * horizontal + vertical * vertical > 1.0e-5f) {
            if (flip > 0.5f) {
                angle = std::atan2(-vertical, -horizontal);
            }
            else {
                angle = std::atan2(vertical, horizontal);
            }
        }

        // schools have sizes
        const float scale =
            0.62f *
            schools[boid.schoolId].scale *
            boid.scaleVariation;

        grouped[boid.schoolId][boid.textureId].push_back({
            boid.position,
            angle,
            scale,
            flip
        });
    }

    shader_.use();

    glUniformMatrix4fv(
        shader_.uniform("view"),
        1,
        GL_FALSE,
        glm::value_ptr(view)
    );

    glUniformMatrix4fv(
        shader_.uniform("projection"),
        1,
        GL_FALSE,
        glm::value_ptr(projection)
    );

    glUniform3fv(
        shader_.uniform("cameraRight"),
        1,
        glm::value_ptr(cameraRight)
    );

    glUniform3fv(
        shader_.uniform("cameraUp"),
        1,
        glm::value_ptr(cameraUp)
    );

    glUniform1i(shader_.uniform("fishTexture"), 0);

    glActiveTexture(GL_TEXTURE0);
    glBindVertexArray(vao_);

    // Draw each school/texture group with its corresponding texture.
    for (std::size_t schoolId = 0; schoolId < grouped.size(); ++schoolId) {
        for (std::size_t textureId = 0;
             textureId < grouped[schoolId].size();
             ++textureId) {

            const std::vector<InstanceData>& instances =
                grouped[schoolId][textureId];

            if (instances.empty())
                continue;

            glBindTexture(
                GL_TEXTURE_2D,
                textures_[schoolId][textureId]
            );

            glBindBuffer(GL_ARRAY_BUFFER, instanceBuffer_);

            glBufferData(
                GL_ARRAY_BUFFER,
                static_cast<GLsizeiptr>(
                    instances.size() * sizeof(InstanceData)
                ),
                instances.data(),
                GL_DYNAMIC_DRAW
            );

            glDrawArraysInstanced(
                GL_TRIANGLES,
                0,
                6,
                static_cast<GLsizei>(instances.size())
            );
        }
    }

    glBindVertexArray(0);
}