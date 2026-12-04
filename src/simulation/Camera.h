#pragma once
#include <glm/glm.hpp>
#include "Input.h"

class Camera {
public:
    // Начальный ракурс оставлен прежним, чтобы не менять уже полученное изображение.
    // Чёрная дыра и плоскость аккреционного диска остаются в центре (0, 0, 0), y = 0.
    glm::vec3 position = glm::vec3(0.0f, 4.5f, 30.0f);

    float yaw = -90.0f;
    float pitch = -8.53f;

    float speed = 2.0f;
    float verticalSpeed = 2.0f;
    float sensitivity = 0.1f;

    float rs = 1.0f;
    bool isFalling = false;
    bool reachedSingularity = false;

    float properTime = 0.0f;   // tau
    float coordinateTime = 0.0f; // t

    glm::vec3 getForward() const;
    glm::mat4 getViewMatrix() const;
    glm::mat4 getProjectionMatrix(float aspect) const;

    void update(Input* input, float deltaTime);
};