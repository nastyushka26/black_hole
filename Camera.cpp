#include "Camera.h"
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cmath>

glm::vec3 Camera::getForward() const {
    float y = glm::radians(yaw);
    float p = glm::radians(pitch);
    return glm::normalize(glm::vec3(cos(y) * cos(p), sin(p), sin(y) * cos(p)));
}

glm::mat4 Camera::getViewMatrix() const {
    return glm::lookAt(position, position + getForward(), glm::vec3(0, 1, 0));
}

glm::mat4 Camera::getProjectionMatrix(float aspect) const {
    return glm::perspective(glm::radians(60.0f), aspect, 0.1f, 1000.0f);
}

void Camera::update(Input * input, float deltaTime) {
    // 1. Вращение мышью
    yaw += input->getMouseDeltaX() * sensitivity;
    pitch -= input->getMouseDeltaY() * sensitivity;
    pitch = std::clamp(pitch, -89.0f, 89.0f); // не даем камере перевернуться

    // 2. Движение WASD
    glm::vec3 right = glm::normalize(glm::cross(getForward(), glm::vec3(0, 1, 0)));
    if (input->isKeyDown('W')) position += getForward() * speed * deltaTime;
    if (input->isKeyDown('S')) position -= getForward() * speed * deltaTime;
    if (input->isKeyDown('A')) position -= right * speed * deltaTime;
    if (input->isKeyDown('D')) position += right * speed * deltaTime;
}