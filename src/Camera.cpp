#include "Camera.h"
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cmath>

// =============================================================================
// Camera.cpp — First-Person Flying Camera (Free-Look)
// Sistem koordinat: X=kanan, Y=atas, Z=ke arah pemain
// =============================================================================

Camera::Camera(glm::vec3 startPosition, glm::vec3 up,
               float startYaw, float startPitch)
    : position(startPosition)
    , worldUp(up)
    , yaw(startYaw)
    , pitch(startPitch)
    , movementSpeed(SPEED_DEFAULT)
    , mouseSensitivity(SENSITIVITY_DEFAULT)
    , fov(FOV_DEFAULT)
{
    updateCameraVectors();
}

// Menghasilkan matriks View: memindahkan dan merotasi dunia agar kamera
// seolah berada di origin dan menghadap sumbu -Z.
glm::mat4 Camera::getViewMatrix() const {
    return glm::lookAt(position, position + front, up);
}

// Menghasilkan matriks Projection Perspektif.
// aspectRatio = lebar/tinggi viewport; dikirim ke shader sebagai "uProj".
glm::mat4 Camera::getProjectionMatrix(float aspectRatio) const {
    return glm::perspective(glm::radians(fov), aspectRatio, NEAR_PLANE, FAR_PLANE);
}

// Translasi kamera berbasis input keyboard.
// Semua kecepatan dikalikan deltaTime agar framerate-independent.
void Camera::processKeyboard(CameraMovement direction, float deltaTime) {
    const float velocity = movementSpeed * deltaTime;
    switch (direction) {
        case CameraMovement::FORWARD:  position += front    * velocity; break;
        case CameraMovement::BACKWARD: position -= front    * velocity; break;
        case CameraMovement::LEFT:     position -= right    * velocity; break;
        case CameraMovement::RIGHT:    position += right    * velocity; break;
        case CameraMovement::UP:       position += worldUp  * velocity; break;
        case CameraMovement::DOWN:     position -= worldUp  * velocity; break;
    }
}

// Rotasi kamera berdasarkan selisih posisi mouse antar frame.
// constrainPitch=true mencegah gimbal lock saat melihat lurus ke atas/bawah.
void Camera::processMouseMovement(float xOffset, float yOffset, bool constrainPitch) {
    xOffset *= mouseSensitivity;
    yOffset *= mouseSensitivity;
    yaw   += xOffset;
    pitch += yOffset;
    if (constrainPitch) {
        pitch = std::clamp(pitch, -89.0f, 89.0f);
    }
    updateCameraVectors();
}

// Zoom in/out dengan mengubah Field of View via scroll mouse.
void Camera::processMouseScroll(float yOffset) {
    fov -= yOffset;
    fov  = std::clamp(fov, 10.0f, 90.0f);
}

// =============================================================================
// updateCameraVectors (privat)
// Mengonversi sudut Euler (yaw, pitch) ke vektor Cartesian 3D:
//   front.x = cos(yaw) * cos(pitch)
//   front.y = sin(pitch)
//   front.z = sin(yaw) * cos(pitch)
// Kemudian right = cross(front, worldUp), up = cross(right, front).
// =============================================================================
void Camera::updateCameraVectors() {
    glm::vec3 newFront;
    newFront.x = std::cos(glm::radians(yaw)) * std::cos(glm::radians(pitch));
    newFront.y = std::sin(glm::radians(pitch));
    newFront.z = std::sin(glm::radians(yaw)) * std::cos(glm::radians(pitch));
    front = glm::normalize(newFront);
    right = glm::normalize(glm::cross(front, worldUp));
    up    = glm::normalize(glm::cross(right, front));
}
