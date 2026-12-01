#pragma once
#include <glm/glm.hpp>

class Camera {
public:
    explicit Camera(glm::vec3 position = {0.0f, 0.0f, 12.0f});
    glm::mat4 viewMatrix() const;
    glm::mat4 projectionMatrix(float aspect) const;
    glm::vec3 position() const { return position_; }
    glm::vec3 right() const;
    glm::vec3 up() const;
    void processKeyboard(int direction, float deltaTime);
    void processMouse(float xOffset, float yOffset);
    void processScroll(float yOffset);

private:
    void updateVectors();
    glm::vec3 position_;
    glm::vec3 front_{0.0f, 0.0f, -1.0f};
    glm::vec3 up_{0.0f, 1.0f, 0.0f};
    glm::vec3 right_{1.0f, 0.0f, 0.0f};
    glm::vec3 worldUp_{0.0f, 1.0f, 0.0f};
    float yaw_ = -90.0f;
    float pitch_ = 0.0f;
    float fov_ = 50.0f;
    float speed_ = 5.0f;
    float sensitivity_ = 0.10f;
};
