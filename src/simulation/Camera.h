#pragma once
#include <glm/glm.hpp>
#include "Input.h"

class Camera {
public:
    glm::vec3 position = glm::vec3(0.0f, 4.5f, 30.0f);

    float yaw = -90.0f;
    float pitch = -8.53f;

    float speed = 2.0f;
    float verticalSpeed = 2.0f;
    float sensitivity = 0.1f;

    float rs = 1.0f;
    bool isFalling = false;
    bool reachedSingularity = false;
    bool invertY = false;
    bool approachModeEnabled = false;
    bool crossedHorizon = false;

    float horizonCrossedMsgTimer = 0.0f;
    float spaghettification = 1.0f;

    float properTime = 0.0f;
    float coordinateTime = 0.0f;

    glm::vec3 getForward() const;
    glm::mat4 getViewMatrix() const;
    glm::mat4 getProjectionMatrix(float aspect) const;

    void update(Input* input, float deltaTime);
    void reset();
};
