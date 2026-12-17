#include "Camera.hpp"

namespace gps {

    //Camera constructor
    Camera::Camera(glm::vec3 cameraPosition, glm::vec3 cameraTarget, glm::vec3 cameraUp) {
        this->cameraPosition = cameraPosition;
        this->cameraTarget = cameraTarget;
        this->cameraUpDirection = cameraUp;

        // camera to target
        this->cameraFrontDirection = glm::normalize(cameraTarget - cameraPosition);
        // right vector
        this->cameraRightDirection = glm::normalize(glm::cross(this->cameraFrontDirection, cameraUp));
        // calculates that front and right are perpendicular
        this->cameraUpDirection = glm::normalize(glm::cross(this->cameraRightDirection, this->cameraFrontDirection));

    }

    //return the view matrix, using the glm::lookAt() function
    glm::mat4 Camera::getViewMatrix() {
        return glm::lookAt(this->cameraPosition, this->cameraPosition + this->cameraFrontDirection, this->cameraUpDirection);
    }

    //update the camera internal parameters following a camera move event
    void Camera::move(MOVE_DIRECTION direction, float speed, bool walkMode) {
        glm::vec3 front = this->cameraFrontDirection;
        glm::vec3 right = this->cameraRightDirection;

        if (walkMode) {
            front.y = 0.0f;
            right.y = 0.0f;
            if (glm::length(front) > 0.001f) front = glm::normalize(front);
            if (glm::length(right) > 0.001f) right = glm::normalize(right);
        }

        switch (direction) {
            case MOVE_FORWARD:
                this->cameraPosition += front * speed;
                break;
            case MOVE_BACKWARD:
                this->cameraPosition -= front * speed;
                break;
            case MOVE_RIGHT:
                this->cameraPosition += right * speed;
                break;
            case MOVE_LEFT:
                this->cameraPosition -= right * speed;
                break;
        }
    }

    //update the camera internal parameters following a camera rotate event
    //yaw - camera rotation around the y axis
    //pitch - camera rotation around the x axis
    void Camera::rotate(float pitch, float yaw) {
        glm::vec3 front;
        front.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
        front.y = sin(glm::radians(pitch));
        front.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));

        this->cameraFrontDirection = glm::normalize(front);
        this->cameraRightDirection = glm::normalize(glm::cross(this->cameraFrontDirection,glm::vec3(0.0f, 1.0f, 0.0f)));
        this->cameraUpDirection = glm::normalize(glm::cross(this->cameraRightDirection, this->cameraFrontDirection));
    }

    glm::vec3 Camera::getPosition() const {
        return this->cameraPosition;
    }
    void Camera::setPosition(glm::vec3 position) {
        this->cameraPosition = position;
    }

    glm::vec3 Camera::getFrontDirection() const {
        return this->cameraFrontDirection;
    }

    glm::vec3 Camera::getRightDirection() const {
        return this->cameraRightDirection;
    }

    glm::vec3 Camera::getUpDirection() const {
        return this->cameraUpDirection;
    }
}
