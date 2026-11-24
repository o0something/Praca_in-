#include "app.hpp"
#include "comp/stylizer.hpp"
#include "render/camera.hpp"
#include "render/shader.hpp"
#include <iostream>
#include <cstdio>
#include <boost/program_options.hpp>
#include <glm/fwd.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <igl/adjacency_list.h>
#include <igl/per_vertex_normals.h>
#include <igl/remove_duplicate_vertices.h>
#include <igl/remove_unreferenced.h>
#include <igl/writeOBJ.h>


namespace po = boost::program_options;
Camera *camera = nullptr;
int main(int argc, char **argv) {
    po::options_description desc("Dostępne opcje");
  desc.add_options()("help,h", "Wyświetl pomoc")(
      "input,i",
      po::value<std::string>()->default_value(std::string(PROJECT_ROOT_DIR) +
                                              "assets/sphere/s.obj"),
      "Ścieżka do pliku wejściowego (.obj)")(
      "output,o", po::value<std::string>()->default_value("stylized_model.obj"),
      "Ścieżka do zapisu pliku wyjściowego (.obj)")(
      "lambda,l", po::value<double>()->default_value(0.6),
      "Parametr lambda (siła sześcienności)")(
      "rotX,x", po::value<double>()->default_value(0.0),
      "Początkowa rotacja wokół osi X (w stopniach)")(
      "rotY,y", po::value<double>()->default_value(0.0),
      "Początkowa rotacja wokół osi Y (w stopniach)")(
      "rotZ,z", po::value<double>()->default_value(0.0),
      "Początkowa rotacja wokół osi Z (w stopniach)");

  po::variables_map vm;
  try {
    po::store(po::parse_command_line(argc, argv, desc), vm);
    po::notify(vm);
  } catch (const po::error &e) {
    std::cerr << "Błąd parsowania argumentów: " << e.what() << "\n";
    return -1;
  }

  if (vm.count("help")) {
    std::cout << "Sześcienna Stylizacja 3D\n" << desc << "\n";
    return 0;
  }
    printf("test\n");


  std::string path = vm["input"].as<std::string>();
  std::string output_path = vm["output"].as<std::string>();
  double lambda_param = vm["lambda"].as<double>();

  double rotX_deg = vm["rotX"].as<double>();
  double rotY_deg = vm["rotY"].as<double>();
  double rotZ_deg = vm["rotZ"].as<double>();

  std::cout << "--- Parametry uruchomienia ---\n";
  std::cout << "Input:  " << path << "\n";
  std::cout << "Output: " << output_path << "\n";
  std::cout << "Lambda: " << lambda_param << "\n";
  std::cout << "Rotacja początkowa (X, Y, Z): " << rotX_deg << "°, " << rotY_deg
            << "°, " << rotZ_deg << "°\n";
  std::cout << "------------------------------\n";
  if (!glfwInit()) {
    std::cerr << "Błąd inicjalizacji GLFW!" << std::endl;
    return -1;
  }


  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
  glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);

  GLFWwindow *window =
      glfwCreateWindow(WIDTH, HEIGHT, "CubicStyle", nullptr, nullptr);
  if (!window) {
    std::cerr << "Window could not open" << std::endl;
    glfwTerminate();
    return -1;
  }
  
	App app;
	glfwMakeContextCurrent(window);
	if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
		std::cout << "Failed to initialize GLAD" << std::endl;
    return -1;
  }
	
  camera = new Camera(glm::vec3(0.0f, 0.0f, 3.0f), WIDTH, HEIGHT);
  GLuint shader = LoadShaders(PROJECT_ROOT_DIR "shaders/v.glsl",
		PROJECT_ROOT_DIR "shaders/f.glsl");
	set_callbacks(window);

  Model model = Model(path);

  glEnable(GL_DEPTH_TEST);
  glm::vec3 center = model.GetCenterPoint();
  float diagonal = model.GetDiagonalLength();
  camera->fitToModel(center, diagonal);
  glDisable(GL_CULL_FACE);

  // Scal WSZYSTKIE meshe modelu w jedną macierz V i F
  Eigen::MatrixXd V_in = model.to_eigenV();
  Eigen::MatrixXi F_in = model.to_eigenF();

  Eigen::MatrixXd V_clean;
  Eigen::MatrixXi F_clean;
  Eigen::VectorXi SVI, SVJ;

  // Epsilon 1e-4 żeby dobrze zespawać szwy tekstur
  igl::remove_duplicate_vertices(V_in, F_in, 0.0, V_clean, SVI, SVJ, F_clean);

  double rotX_rad = glm::radians(rotX_deg);
  double rotY_rad = glm::radians(rotY_deg);
  double rotZ_rad = glm::radians(rotZ_deg);

  Eigen::AngleAxisd rollAngle(rotX_rad, Eigen::Vector3d::UnitX());
  Eigen::AngleAxisd pitchAngle(rotY_rad, Eigen::Vector3d::UnitY());
  Eigen::AngleAxisd yawAngle(rotZ_rad, Eigen::Vector3d::UnitZ());

  // Eigen::Quaterniond q = yawAngle * pitchAngle * rollAngle;
  // Eigen::Matrix3d R_init = q.matrix();

  Stylizer stylizer(V_clean, F_clean);

  // cubic_style.rotateInitialOrientation(R_init);
  // cubic_style.stylize(lambda_param, 60);
  // Eigen::MatrixXd V_def = cubic_style.getDeformedVertices();

  // Eigen::MatrixXd N_def;
  // igl::per_vertex_normals(V_def, F_clean, N_def);

  int current_iter = 0;
  int max_iters = 60;
  bool space_was_pressed = false;

  while (!glfwWindowShouldClose(window)) {
    float currentFrame = static_cast<float>(glfwGetTime());
    app.deltaTime = currentFrame - app.lastFrame;
    app.lastFrame = currentFrame;

    int screenWidth, screenHeight;
    glfwGetFramebufferSize(window, &screenWidth, &screenHeight);
    resize_viewport(screenWidth, screenHeight);
    processInput(window);

    // itercyjne wyświetlanie modelu
    bool space_is_pressed = glfwGetKey(window, GLFW_KEY_N) == GLFW_PRESS;
    if (space_is_pressed && !space_was_pressed && current_iter < max_iters) {
			double change = stylizer.doSingleIteration(lambda_param);
      current_iter++;
      std::cout << "Iteracja: " << current_iter << "/" << max_iters
                << " | Zmiana: " << change << "\n";
      Eigen::MatrixXd V_def = stylizer.getDeformedVertices();
      Eigen::MatrixXd N_def;

      igl::per_vertex_normals(V_def, F_clean, N_def);

      // Zaktualizuj model
      int v_idx = 0;
      for (Mesh &mesh : model.meshes) {
        for (Vertex &vertex : mesh.vertices) {
          int new_idx = SVJ(v_idx);

          vertex.Position.x = (float)V_def(new_idx, 0);
          vertex.Position.y = (float)V_def(new_idx, 1);
          vertex.Position.z = (float)V_def(new_idx, 2);

          vertex.Normal.x = (float)N_def(new_idx, 0);
          vertex.Normal.y = (float)N_def(new_idx, 1);
          vertex.Normal.z = (float)N_def(new_idx, 2);
          v_idx++;
        }
      }
      model.updateBuffors();
      if (change < 1e-4 && current_iter >25) {
        std::cout << "Zbieżność osiągnięta, koniec algorytmu.\n";
        current_iter = max_iters;
      }

    }
    space_was_pressed = space_is_pressed;

    glClearColor(0.5f, 0.7f, 1.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glm::mat4 view = camera->getViewMatrix();
    glm::mat4 projection = camera->getProjection();

    glUseProgram(shader);
    glUniformMatrix4fv(glGetUniformLocation(shader, "projection"), 1, GL_FALSE,
                       glm::value_ptr(projection));
    glUniformMatrix4fv(glGetUniformLocation(shader, "view"), 1, GL_FALSE,
                       glm::value_ptr(view));
    glUniform3fv(glGetUniformLocation(shader, "viewPos"), 1,
                 glm::value_ptr(camera->position));
    // Model
    glm::mat4 modelMatrix = glm::mat4(1.0f);

    glUniformMatrix4fv(glGetUniformLocation(shader, "model"), 1, GL_FALSE,
                       glm::value_ptr(modelMatrix));

    model.Draw(shader);

    glfwSwapBuffers(window);
    glfwPollEvents();
  }
  Eigen::MatrixXd V_def = stylizer.getDeformedVertices();

  bool success = igl::writeOBJ(output_path, V_def, F_clean);
  if (success) {
    std::cout << "Pomyślnie zapisano plik: " << output_path << "\n";
  } else {
    std::cerr << "Błąd podczas zapisu pliku: " << output_path << "\n";
  }
  glfwTerminate();
  delete camera;
  return 0;
}