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
    return glm::lookAt(position, position + getForward(), glm::vec3(0.0f, 1.0f, 0.0f));
}

// ИЗМЕНЕНО: убран spaghettification из проекции (эффект оставлен в шейдере)
glm::mat4 Camera::getProjectionMatrix(float aspect) const {
    return glm::perspective(glm::radians(45.0f), aspect, 0.1f, 1000.0f);
}

void Camera::reset() {
    position = glm::vec3(0.0f, 4.5f, 30.0f);
    yaw = -90.0f;
    pitch = -8.53f;
    isFalling = false;
    reachedSingularity = false;
    approachModeEnabled = false;
    crossedHorizon = false;
    horizonCrossedMsgTimer = 0.0f;
    spaghettification = 1.0f;
    properTime = 0.0f;
    coordinateTime = 0.0f;
}

void Camera::update(Input* input, float deltaTime) {
    // Поворот камеры мышью
    yaw += input->getMouseDeltaX() * sensitivity;
    float dy = input->getMouseDeltaY();
    if (invertY) dy = -dy;
    pitch -= dy * sensitivity;
    pitch = std::clamp(pitch, -89.0f, 89.0f);

    if (horizonCrossedMsgTimer > 0.0f) {
        horizonCrossedMsgTimer -= deltaTime;
    }

    const float distToCenter = glm::length(position);

    // Пересечение горизонта (необратимо)
    if (distToCenter < rs * 1.02f && !crossedHorizon) {
        crossedHorizon = true;
        isFalling = true;
        horizonCrossedMsgTimer = 6.0f;
    }

    // Логика включения/выключения засасывания
    if (!crossedHorizon) {
        if (distToCenter < rs * 3.0f || approachModeEnabled) {
            isFalling = true;
        }
        else {
            isFalling = false;
        }
    }

    // ИЗМЕНЕНО: единственный расчёт спагеттификации
    if (distToCenter < rs * 3.0f) {
        float factor = (rs * 3.0f) / std::fmax(distToCenter, rs * 0.05f);
        spaghettification = std::clamp(factor, 1.0f, 6.0f);
    }
    else {
        spaghettification = 1.0f;
    }

    // Вертикальное управление
    float verticalInput = 0.0f;
    if (input->isKeyDown(VK_SPACE))   
        verticalInput += 1.0f;
    if (input->isKeyDown(VK_CONTROL)) 
        verticalInput -= 1.0f;
    if (crossedHorizon) {
        verticalInput = 0.0f;
    }

    // Движение
    if (!isFalling) {
        glm::vec3 forward = getForward();
        forward.y = 0.0f;
        if (glm::length(forward) > 0.001f) forward = glm::normalize(forward);

        glm::vec3 right = glm::normalize(glm::cross(getForward(), glm::vec3(0.0f, 1.0f, 0.0f)));

        if (input->isKeyDown('W') || input->isKeyDown(VK_UP))
            position += forward * speed * deltaTime;
        if (input->isKeyDown('S') || input->isKeyDown(VK_DOWN))
            position -= forward * speed * deltaTime;
        if (input->isKeyDown('A') || input->isKeyDown(VK_LEFT))
            position -= right * speed * deltaTime;
        if (input->isKeyDown('D') || input->isKeyDown(VK_RIGHT))
            position += right * speed * deltaTime;

        position.y += verticalInput * verticalSpeed * deltaTime;
    }
    else {
        // Автоматическое засасывание
        verticalInput = 0.0f; // отключаем кнопки ctrl+space
        const glm::vec3 toCenter = -glm::normalize(position);
        const float fallSpeed = 0.1f;
        position += toCenter * fallSpeed * deltaTime;

        position.y += verticalInput * (verticalSpeed * 0.5f) * deltaTime;

        properTime += deltaTime;
        float r = glm::length(position);
        if (r > rs) {
            coordinateTime += deltaTime / std::sqrt(1.0f - rs / r);
        }

        const float minimumRadius = rs * 0.05f;
        const float currentRadius = glm::length(position);
        if (currentRadius < minimumRadius) {
            position = glm::normalize(position) * minimumRadius;
            reachedSingularity = true;
        }
    }
}