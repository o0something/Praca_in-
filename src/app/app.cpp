#include "app.hpp"
#include "comp/stylizer.hpp"
#include "core/types.hpp"
#include "render/camera.hpp"
#include <igl/remove_duplicate_vertices.h>

App app;
extern Camera* camera;

void set_callbacks(GLFWwindow *window) {
  glfwSetCursorPosCallback(window, mouse_callback);
  glfwSetScrollCallback(window, scroll_callback);
  glfwSetMouseButtonCallback(window, mouse_button_callback);
  resize_viewport(WIDTH,HEIGHT);
}

void mouse_callback(GLFWwindow * /*window*/, double xpos, double ypos) {
  if (!camera)
    return;
  if (!app.isMousePressedLeft && !app.isMousePressedRight)
    return;
 
  if (app.firstMouse) {
    app.lastX = static_cast<float>(xpos);
    app.lastY = static_cast<float>(ypos);
    app.firstMouse = false;
  }
 
  float xoffset = static_cast<float>(xpos) - app.lastX;
  float yoffset = app.lastY - static_cast<float>(ypos);
  app.lastX = static_cast<float>(xpos);
  app.lastY = static_cast<float>(ypos);
 
  if (app.isMousePressedLeft) {
    camera->processMouseMovement(xoffset, yoffset, true, false);
  } else if (app.isMousePressedRight) {
    camera->processMouseMovement(xoffset, yoffset, true, true);
  }
}
 
void scroll_callback(GLFWwindow * /*window*/, double /*xoffset*/, double yoffset) {
  if (!camera)
    return;
  camera->processMouseScroll(static_cast<float>(yoffset));
}
 
void mouse_button_callback(GLFWwindow * /*window*/, int button, int action,
                           int /*mods*/) {
  if (button == GLFW_MOUSE_BUTTON_LEFT) {
    if (action == GLFW_PRESS) {
      app.isMousePressedLeft = true;
      app.firstMouse = true;
    } else if (action == GLFW_RELEASE) {
      app.isMousePressedLeft = false;
    }
  }
 
  if (button == GLFW_MOUSE_BUTTON_RIGHT) {
    if (action == GLFW_PRESS) {
      app.isMousePressedRight = true;
      app.firstMouse = true;
    } else if (action == GLFW_RELEASE) {
      app.isMousePressedRight = false;
    }
  }
}
 
void framebuffer_size_callback(GLFWwindow * /*window*/, int width, int height) {
  if (height == 0) // okno zminimalizowane – unikamy dzielenia przez zero
    return;
  glViewport(0, 0, width, height);
  if (!camera)
    return;
  camera->aspectRatio = float(width) / float(height);
  camera->updateProjection();
}
 
void processInput(GLFWwindow *window) {
  if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
    glfwSetWindowShouldClose(window, true);
 
  if (!camera)
    return;
  float dt = app.deltaTime;
 
  // Orbita (strzałki)
  if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS)
    camera->processKeyboard(ORBIT_LEFT, dt);
  if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS)
    camera->processKeyboard(ORBIT_RIGHT, dt);
  if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS)
    camera->processKeyboard(ORBIT_UP, dt);
  if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS)
    camera->processKeyboard(ORBIT_DOWN, dt);
 
  // Zoom (+/-)
  if (glfwGetKey(window, GLFW_KEY_EQUAL) == GLFW_PRESS)
    camera->processKeyboard(ZOOM_IN, dt);
  if (glfwGetKey(window, GLFW_KEY_MINUS) == GLFW_PRESS)
    camera->processKeyboard(ZOOM_OUT, dt);
 
  // WSAD
  if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
    camera->processKeyboard(FRONT, dt);
  if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
    camera->processKeyboard(LEFT, dt);
  if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
    camera->processKeyboard(BACK, dt);
  if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
    camera->processKeyboard(RIGHT, dt);
}

void resize_viewport(int width, int height) {
  glViewport(0, 0, width, height);
  float w_aspect = float(width) / float(height);
  // Camera *camera = app.camera;
  camera->aspectRatio = w_aspect;
  camera->updateProjection();
}

std::unique_ptr<Model> load_model_to_app(std::string path, Eigen::MatrixXd* V,
                                         Eigen::MatrixXi* F, Eigen::VectorXi* SVJ){
  Eigen::VectorXi SVI;

  // Epsilon 1e-4 żeby dobrze zespawać szwy tekstur
  auto model =std::make_unique<Model>(Model(path));
  glEnable(GL_DEPTH_TEST);
  glm::vec3 center = model->GetCenterPoint();
  float diagonal = model->GetDiagonalLength();
  camera->fitToModel(center, diagonal);
  glDisable(GL_CULL_FACE);

  Eigen::MatrixXd V_in = model->to_eigenV();
  Eigen::MatrixXi F_in = model->to_eigenF();
  igl::remove_duplicate_vertices(V_in, F_in, 0.0, *V, SVI, *SVJ, *F);
  return model;
}