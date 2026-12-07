#include <glad/glad.h>
#include "include/render/camera.hpp"
#include <GLFW/glfw3.h>
#include <glm/ext/matrix_transform.hpp>
#include <glm/ext/quaternion_transform.hpp>
#include <glm/fwd.hpp>
#include <glm/glm.hpp>
#include <glm/ext/matrix_clip_space.hpp>
#include <glm/fwd.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <glm/trigonometric.hpp>

Camera::Camera(glm::vec3 startFocus, int width, int height) :
  front(glm::vec3(0.0f, 0.0f, -1.0f)), 
  up(glm::vec3(0.0f, 1.0f, 0.0f)),
  focusPoint(startFocus), 
  distance(5.0f), 
  yaw(0.0f), 
  pitch(0.0f), 
  movementSpeed(10.0f), 
  mouseSensitivity(0.3f),
  zoomSensitivity(6.0f)
{
    aspectRatio = (float)width / (float)height;
    fov = 45.0f;
    nearPlane = 0.1f;
    farPlane = 200000.0f; 
    minDistance = 0.1f;
    maxDistance = 2000000.0f;
    view= glm::lookAt(position, position + front, up);
    updateCameraVectors();
    updateProjection();
}

glm::mat4 Camera::getViewMatrix() {
  return glm::lookAt(position, focusPoint, up);
}

void Camera::updateProjection() {
  projection = glm::perspective(glm::radians(fov), aspectRatio,nearPlane,farPlane);
}

void Camera::processKeyboard( CameraMovement move,float deltatime) {
  float velocity = movementSpeed* deltatime;
  switch (move) {
  case ORBIT_UP:
    pitch += velocity;
    break;
  case ORBIT_DOWN:
    pitch -= velocity;
    break;
  case ORBIT_RIGHT:
    yaw +=  velocity;
    break;
  case ORBIT_LEFT:
    yaw -= velocity;
    break;
  case ZOOM_IN:
    processMouseScroll(1.0f * velocity);
    break;
  case ZOOM_OUT:
    processMouseScroll(-1.0f * velocity);
    break;
  case FRONT:
    focusPoint += front * velocity;
    break;
  case BACK:
    focusPoint -= front * velocity;
    break;
  case RIGHT:
    focusPoint += right * velocity;
    break;
  case LEFT:
    focusPoint -= right * velocity;
    break;
    
  }

  if (pitch > 89.0f) pitch = 89.0f;
  if (pitch < -89.0f) pitch = -89.0f;

  updateCameraVectors();
};



void Camera::processMouseMovement(float x_offset, float y_offset, bool constrainPitch, bool freeLook) {
  x_offset *= mouseSensitivity;
  y_offset *= mouseSensitivity;

  yaw   -= x_offset;
  pitch += y_offset;

  if (constrainPitch) {
      if (pitch > 89.0f) pitch = 89.0f;
      if (pitch < -89.0f) pitch = -89.0f;
  }

  if (freeLook) {
    float radYaw = glm::radians(yaw);
    float radPitch = glm::radians(pitch);

    glm::vec3 offset;
    offset.x = distance * sin(radYaw) * cos(radPitch);
    offset.y = distance * sin(radPitch);
    offset.z = distance * cos(radYaw) * cos(radPitch);

    focusPoint = position - offset;
  }

  updateCameraVectors();
}


void Camera::updateCameraVectors() {
    float radYaw = glm::radians(yaw);
    float radPitch = glm::radians(pitch);

    glm::vec3 offset;
    offset.x = distance * sin(radYaw) * cos(radPitch);
    offset.y = distance * sin(radPitch);
    offset.z = distance * cos(radYaw) * cos(radPitch);

    position = focusPoint + offset;

    front = glm::normalize(focusPoint - position); 
    right = glm::normalize(glm::cross(front, up));
    up    = glm::normalize(glm::cross(right, front));
}

glm::mat4 Camera::getProjection() { return projection; }

void Camera::processMouseScroll(float yoffset) {
    distance -= yoffset * zoomSensitivity * distance*0.01;
    if (distance < minDistance) distance = minDistance;
    if (distance > maxDistance) distance = maxDistance;
    
    updateCameraVectors();
}

void Camera::fitToModel(glm::vec3 center, float diagonalLength) {
  this->focusPoint = center;
  
  if(diagonalLength > 0) {
      this->distance = (diagonalLength) / sin(glm::radians(fov / 2.0f)); 
  } else {
      this->distance = 5.0f;
  }

  float radius = diagonalLength * 0.5f;

  distance = radius / sin(glm::radians(fov * 0.5f));
  minDistance = radius * 0.05f; 
  maxDistance = radius * 50.0f;

  updateCameraVectors();
}