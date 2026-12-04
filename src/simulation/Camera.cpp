#include "Camera.h"
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cmath>

glm::vec3 Camera::getForward() const {
    const float y = glm::radians(yaw);
    const float p = glm::radians(pitch);

    return glm::normalize(glm::vec3(
        std::cos(y) * std::cos(p),
        std::sin(p),
        std::sin(y) * std::cos(p)
    ));
}

glm::mat4 Camera::getViewMatrix() const {
    return glm::lookAt(
        position,
        position + getForward(),
        glm::vec3(0.0f, 1.0f, 0.0f)
    );
}

glm::mat4 Camera::getProjectionMatrix(float aspect) const {
    return glm::perspective(glm::radians(45.0f), aspect, 0.1f, 1000.0f);
}

void Camera::update(Input* input, float deltaTime) {
    if (isFalling) {
        properTime += deltaTime;
        // Упрощенная формула замедления: t = tau / sqrt(1 - rs/r)
        float r = glm::length(position);
        if (r > rs) {
            coordinateTime += deltaTime / std::sqrt(1.0f - rs / r);
        }
    }
    
    // Поворот камеры мышью.
    yaw += input->getMouseDeltaX() * sensitivity;
    pitch -= input->getMouseDeltaY() * sensitivity;
    pitch = std::clamp(pitch, -89.0f, 89.0f);

    const float distToCenter = glm::length(position);

    if (distToCenter < rs * 3.0f) {
        isFalling = true;
    }

    // Вертикальное управление доступно и до, и во время автоматического падения.
    // Space — вверх (+Y), Ctrl — вниз (-Y).
    float verticalInput = 0.0f;
    if (input->isKeyDown(VK_SPACE))   verticalInput += 1.0f;
    if (input->isKeyDown(VK_CONTROL)) verticalInput -= 1.0f;

    if (!isFalling) {
        glm::vec3 forward = getForward();
        forward.y = 0.0f;

        if (glm::length(forward) > 0.001f) {
            forward = glm::normalize(forward);
        }

        glm::vec3 right = glm::normalize(
            glm::cross(getForward(), glm::vec3(0.0f, 1.0f, 0.0f))
        );

        if (input->isKeyDown('W') || input->isKeyDown(VK_UP))
            position += forward * speed * deltaTime;
        if (input->isKeyDown('S') || input->isKeyDown(VK_DOWN))
            position -= forward * speed * deltaTime;
        if (input->isKeyDown('A') || input->isKeyDown(VK_LEFT))
            position -= right * speed * deltaTime;
        if (input->isKeyDown('D') || input->isKeyDown(VK_RIGHT))
            position += right * speed * deltaTime;

        // Вертикальное перемещение независимо от направления взгляда.
        position.y += verticalInput * verticalSpeed * deltaTime;
    }
    else {
        // Автоматическое движение к центру чёрной дыры.
        const glm::vec3 toCenter = -glm::normalize(position);
        const float fallSpeed = 0.1f;
        position += toCenter * fallSpeed * deltaTime;

        // Позволяем корректировать высоту даже во время падения.
        // Скорость ниже, чтобы вертикальное управление не перебивало падение.
        position.y += verticalInput * (verticalSpeed * 0.5f) * deltaTime;

        // Во время падения камера направлена на центр ЧД.
        /*const glm::vec3 lookDir = glm::normalize(-position);
        yaw = std::atan2(lookDir.z, lookDir.x) * 57.2957795131f;
        pitch = std::asin(std::clamp(lookDir.y, -1.0f, 1.0f))
            * 57.2957795131f;*/

        const float minimumRadius = rs * 0.05f;
        const float currentRadius = glm::length(position);

        if (currentRadius < minimumRadius) {
            position = glm::normalize(position) * minimumRadius;
            reachedSingularity = true;
        }
    }
}