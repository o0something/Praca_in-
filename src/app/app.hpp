#pragma once
#include "comp/stylizer.hpp"
#include "render/camera.hpp"
#include <GLFW/glfw3.h>
#include <glm/gtc/type_ptr.hpp>
#include <glm/fwd.hpp>

static const int WIDTH = 800;
static const int HEIGHT = 600;

struct App{

  glm::vec3 modelCenter = glm::vec3(0.0f);
  float modelScale = 0.2f;
  
  float camRadius = 2000.0f;
  float camYaw = 0.0f;
  float camPitch = 0.0f;
  
  float deltaTime = 0.0f;
  float lastFrame = 0.0f;
  float lastX = WIDTH / 2.0f;
  float lastY = HEIGHT / 2.0f;
  bool firstMouse = true;
  bool isMousePressedLeft = false;
  bool isMousePressedRight = false;
  Camera * camera = nullptr;

};
extern App app;

void set_callbacks(GLFWwindow *window);
void mouse_callback(GLFWwindow *window, double xpos, double ypos);
void scroll_callback(GLFWwindow *window, double xoffset, double yoffset);
void processInput(GLFWwindow *window);
void mouse_button_callback(GLFWwindow *window, int button, int action,int mods);
void resize_viewport(int width, int height);

std::unique_ptr<Model> load_model_to_app(std::string path, Eigen::MatrixXd* V, Eigen::MatrixXi* F, Eigen::VectorXi* SVJ);