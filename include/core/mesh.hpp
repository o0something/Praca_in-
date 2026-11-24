#pragma once
#include <Eigen/Core>
#include <vector>
#include <glm/fwd.hpp>
#include <glm/glm.hpp>
#include <glad/glad.h>
#include <string>

struct Texture {
  unsigned int id;
  std::string type;
  std::string path;
};

struct Vertex {
  glm::vec3 Position;
  glm::vec3 Normal;
  glm::vec2 TexCoords;
};

class Mesh {
public:
  // mesh data
  glm::vec3 diffuseColor;
  std::vector<Vertex> vertices;
  std::vector<uint32_t> indices;
  std::vector<Texture> textures;

  Mesh(std::vector<Vertex> vertices, std::vector<unsigned int> indices,
       std::vector<Texture> textures,glm::vec3 diffuseColor = glm::vec3(1.0f));
  void Draw(GLuint &shader);
  void updateBuffers();
  void setupMesh();
  Eigen::MatrixXd to_eigenV();
  Eigen::MatrixXi to_eigenF();

private:
  //  render data
  unsigned int VAO, VBO, EBO;

};