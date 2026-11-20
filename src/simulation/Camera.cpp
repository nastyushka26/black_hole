#include "Camera.h"
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cmath>
#include <iostream>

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

void Camera::update(Input* input, float deltaTime) {
    // 1. Вращение мышью (доступно всегда)
    yaw += input->getMouseDeltaX() * sensitivity;
    pitch -= input->getMouseDeltaY() * sensitivity;
    pitch = std::clamp(pitch, -89.0f, 89.0f);

    float distToCenter = glm::length(position);

    // 2. Проверяем, не началось ли засасывание
    // Если мы подлетели близко к ЧД (например, ближе 3 радиусов)
    if (distToCenter < rs * 3.0f) {
        isFalling = true;
    }

    // 3. Логика движения
    if (!isFalling) {
        // --- РУЧНОЕ УПРАВЛЕНИЕ (WASD) ---
        glm::vec3 right = glm::normalize(glm::cross(getForward(), glm::vec3(0, 1, 0)));
        glm::vec3 forward = getForward();

        // Двигаемся строго горизонтально (чтобы не улетать вверх/вниз)
        forward.y = 0.0f;
        if (glm::length(forward) > 0.001f) forward = glm::normalize(forward);

        if (input->isKeyDown('W') || input->isKeyDown(VK_UP))    position += forward * speed * deltaTime;
        if (input->isKeyDown('S') || input->isKeyDown(VK_DOWN))  position -= forward * speed * deltaTime;
        if (input->isKeyDown('A') || input->isKeyDown(VK_LEFT))  position -= right * speed * deltaTime;
        if (input->isKeyDown('D') || input->isKeyDown(VK_RIGHT)) position += right * speed * deltaTime;
    }
    else {
        // --- АВТОМАТИЧЕСКОЕ ЗАСАСЫВАНИЕ ---
        // Двигаем камеру к центру (0,0,0)
        glm::vec3 toCenter = -glm::normalize(position);

        // Скорость падения. Чем меньше, тем медленнее засасывает.
        // Можно сделать зависимость от расстояния: чем ближе, тем быстрее.
        float fallSpeed = 0.1f;

        // Если мы уже пролетели горизонт, можно ускорить или замедлить
        // if (distToCenter < rs) fallSpeed *= 2.0f;

        position += toCenter * fallSpeed * deltaTime;

        // Останавливаем камеру, если она достигла самого центра (чтобы не было -0)
        if (glm::length(position) < 0.01f) {
            position = glm::vec3(0.0f);
        }
    }
}