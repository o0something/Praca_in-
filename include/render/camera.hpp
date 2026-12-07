#pragma once
#include <glad/glad.h> 
#include <glm/gtc/quaternion.hpp>
#include "core/types.hpp"

class Camera {
public:
  glm::vec3 position;
  glm::vec3 front;
  glm::vec3 up;
  glm::vec3 right;
  glm::vec3 target;
  glm::quat orientation;

  float aspectRatio;
  float fov;
  float nearPlane;
  float farPlane;

  glm::vec3 focusPoint; 
  float distance;       
  float yaw;            
  float pitch;
  
  
  float movementSpeed;
  float mouseSensitivity;
  float zoomSensitivity;
  float minDistance;
  float maxDistance;
  
  Camera(glm::vec3 pos, int WIDTH, int HEIGHT);
  
  glm::mat4 getViewMatrix();
  glm::mat4 getProjection();
  
  void fitToModel(glm::vec3 center, float diagonalLength);
  
  void processKeyboard( CameraMovement direction,float deltaTime);
  void processMouseMovement(float xoffset, float yoffset, bool constrainPitch = true, bool freeLook = false);
  void processMouseScroll(float yoffset);
  void updateAspectRatio(int width, int height);
  
  void updateProjection();
  glm::mat4 view = glm::lookAt(position, position + front, up);
  private:
  void updateCameraDirections(float x_offset, float y_offset);
  void updateCameraVectors();
  glm::mat4 projection;
};

