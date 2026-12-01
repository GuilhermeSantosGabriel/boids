#pragma once

#include "Shader.hpp"
#include "BoidSimulation.hpp"

#include <glad/glad.h>
#include <glm/glm.hpp>

#include <string>
#include <vector>

class FishRenderer {
public:
    explicit FishRenderer(const std::vector<FishSchool>& schools);
    ~FishRenderer();

    FishRenderer(const FishRenderer&) = delete;
    FishRenderer& operator=(const FishRenderer&) = delete;

    void draw(
        const std::vector<Boid>& boids,
        const std::vector<FishSchool>& schools,
        const glm::mat4& view,
        const glm::mat4& projection,
        const glm::vec3& cameraRight,
        const glm::vec3& cameraUp
    );

private:
    struct InstanceData {
        glm::vec3 position;
        float angle;
        float scale;
        float flip;
    };

    Shader shader_;

    GLuint vao_ = 0;
    GLuint vertexBuffer_ = 0;
    GLuint instanceBuffer_ = 0;

    // textures_[schoolId][textureId]
    std::vector<std::vector<GLuint>> textures_;
};