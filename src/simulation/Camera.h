#pragma once
#include <glm/glm.hpp>
#include "Input.h"

class Camera {
public:
    glm::vec3 position = glm::vec3(0.0f, 0.0f, 15.0f);
    // yaw = -90.0f (уже стоит), это значит, что мы смотрим в центр (0,0,0)
    //glm::vec3 position = glm::vec3(0.0f, 0.0f, 10.0f); // стоим в 10 условных единицах от центра
    float yaw = -90.0f; // смотрим в центр (ось Z)
    float pitch = 0.0f;
    // ”ћ≈Ќ№Ўјё — ќ–ќ—“№ дл€ удобства (было 5.0f)
    float speed = 2.0f;
    float sensitivity = 0.1f;

    // ѕараметры „ерной ƒыры
    float rs = 1.0f;
    bool isFalling = false; // ‘лаг: началось ли засасывание

    glm::vec3 getForward() const;
    glm::mat4 getViewMatrix() const;
    glm::mat4 getProjectionMatrix(float aspect) const;

    void update(Input *input, float deltaTime);
};