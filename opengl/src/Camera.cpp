#include "Camera.hpp"
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cmath>

Camera::Camera(glm::vec3 position) : position_(position) { updateVectors(); }
glm::mat4 Camera::viewMatrix() const { return glm::lookAt(position_, position_ + front_, up_); }
glm::mat4 Camera::projectionMatrix(float aspect) const
{
    return glm::perspective(glm::radians(fov_), aspect, 0.1f, 100.0f);
}
glm::vec3 Camera::right() const { return right_; }
glm::vec3 Camera::up() const { return up_; }
void Camera::processKeyboard(int direction, float dt)
{
    const float velocity = speed_ * dt;
    if (direction == 0) position_ += front_ * velocity;
    if (direction == 1) position_ -= front_ * velocity;
    if (direction == 2) position_ -= right_ * velocity;
    if (direction == 3) position_ += right_ * velocity;
    if (direction == 4) position_ += worldUp_ * velocity;
    if (direction == 5) position_ -= worldUp_ * velocity;
}
void Camera::processMouse(float xOffset, float yOffset)
{
    yaw_ += xOffset * sensitivity_;
    pitch_ = std::clamp(pitch_ + yOffset * sensitivity_, -85.0f, 85.0f);
    updateVectors();
}
void Camera::processScroll(float yOffset) { fov_ = std::clamp(fov_ - yOffset, 20.0f, 75.0f); }
void Camera::updateVectors()
{
    glm::vec3 front;
    front.x = std::cos(glm::radians(yaw_)) * std::cos(glm::radians(pitch_));
    front.y = std::sin(glm::radians(pitch_));
    front.z = std::sin(glm::radians(yaw_)) * std::cos(glm::radians(pitch_));
    front_ = glm::normalize(front);
    right_ = glm::normalize(glm::cross(front_, worldUp_));
    up_ = glm::normalize(glm::cross(right_, front_));
}
