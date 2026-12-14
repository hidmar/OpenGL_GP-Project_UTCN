#include "Camera.hpp"
#include <algorithm>
#include <cmath>

namespace gps {

    Camera::Camera(glm::vec3 cameraPosition, glm::vec3 cameraTarget, glm::vec3 cameraUp)
        : cameraPosition(cameraPosition),
          cameraTarget(cameraTarget),
          worldUp(glm::normalize(cameraUp)) {
        setView(cameraPosition, cameraTarget);
    }

    void Camera::setView(const glm::vec3& position, const glm::vec3& target) {
        this->cameraPosition = position;
        this->cameraTarget = target;

        glm::vec3 dir = target - position;
        if (glm::length(dir) < 1e-6f) {
            dir = glm::vec3(0.0f, 0.0f, -1.0f);
        }
        this->cameraFrontDirection = glm::normalize(dir);
        this->pitch = glm::clamp(glm::degrees(std::asin(glm::clamp(cameraFrontDirection.y, -1.0f, 1.0f))), -89.0f, 89.0f);
        this->yaw = glm::degrees(std::atan2(cameraFrontDirection.z, cameraFrontDirection.x));
        updateCameraVectors();
    }

    void Camera::updateCameraVectors() {
        glm::vec3 front;
        front.x = std::cos(glm::radians(yaw)) * std::cos(glm::radians(pitch));
        front.y = std::sin(glm::radians(pitch));
        front.z = std::sin(glm::radians(yaw)) * std::cos(glm::radians(pitch));
        cameraFrontDirection = glm::normalize(front);
        cameraRightDirection = glm::normalize(glm::cross(cameraFrontDirection, worldUp));
        cameraUpDirection = glm::normalize(glm::cross(cameraRightDirection, cameraFrontDirection));
        cameraTarget = cameraPosition + cameraFrontDirection;
    }

    glm::mat4 Camera::getViewMatrix() const {
        return glm::lookAt(cameraPosition, cameraPosition + cameraFrontDirection, cameraUpDirection);
    }

    void Camera::move(MOVE_DIRECTION direction, float speed, bool lockHorizontal) {
        glm::vec3 forward = cameraFrontDirection;
        glm::vec3 right = cameraRightDirection;

        //walk mode
        if (lockHorizontal) {
            forward.y = 0.0f;
            if (glm::length(forward) > 1e-5f) forward = glm::normalize(forward);
            right.y = 0.0f;
            if (glm::length(right) > 1e-5f) right = glm::normalize(right);
        }

        switch (direction) {
            case MOVE_FORWARD:
                cameraPosition += forward * speed;
                break;
            case MOVE_BACKWARD:
                cameraPosition -= forward * speed;
                break;
            case MOVE_RIGHT:
                cameraPosition += right * speed;
                break;
            case MOVE_LEFT:
                cameraPosition -= right * speed;
                break;
        }
        cameraTarget = cameraPosition + cameraFrontDirection;
    }

    void Camera::rotate(float pitchOffset, float yawOffset) {
        yaw += yawOffset;
        pitch = std::clamp(pitch + pitchOffset, -89.0f, 89.0f);
        updateCameraVectors();
    }

    glm::vec3 Camera::getPosition() const { return cameraPosition; }

    void Camera::setPosition(const glm::vec3& position) {
        cameraPosition = position;
        cameraTarget = cameraPosition + cameraFrontDirection;
    }

    glm::vec3 Camera::getFrontDirection() const { return cameraFrontDirection; }
    glm::vec3 Camera::getRightDirection() const { return cameraRightDirection; }
    glm::vec3 Camera::getUpDirection() const { return cameraUpDirection; }
}
