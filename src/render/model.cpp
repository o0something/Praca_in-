#include "include/render/model.hpp"
#include "core/mesh.hpp"
#include <Eigen/Core>
#include <assimp/material.h>
#include <assimp/postprocess.h>
#include <cstddef>
#include <glad/glad.h>
#include <glm/fwd.hpp>
#include <iostream>
#define STB_IMAGE_IMPLEMENTATION
#include "io/stb_image.h"

unsigned int TextureFromFile(const char *path, const std::string &directory,
                             bool gamma = false) {
  std::string filename = std::string(path);
  if (filename.find_first_of("/") != 0) {
    filename = directory + '/' + filename;
  }

  unsigned int textureID;
  glGenTextures(1, &textureID);
  unsigned char *data;
  int width, height, nrComponents;
  data = stbi_load(filename.c_str(), &width, &height, &nrComponents, 0);

  if (data) {

    GLenum format;
    if (nrComponents == 1)
      format = GL_RED;
    else if (nrComponents == 3)
      format = GL_RGB;
    else if (nrComponents == 4)
      format = GL_RGBA;

    glBindTexture(GL_TEXTURE_2D, textureID);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format,
                 GL_UNSIGNED_BYTE, data);
    glGenerateMipmap(GL_TEXTURE_2D);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER,
                    GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    stbi_image_free(data);
  } else {
    std::cout << "Texture failed to load at path: " << filename << std::endl;
    stbi_image_free(data);
  }

  return textureID;
}

Mesh::Mesh(std::vector<Vertex> vertices, std::vector<unsigned int> indices,
           std::vector<Texture> textures, glm::vec3 color)
    : vertices(vertices), indices(indices), textures(textures),
      diffuseColor(color) {
  setupMesh();
}

void Mesh::setupMesh() {
  glGenVertexArrays(1, &VAO);
  glGenBuffers(1, &VBO);
  glGenBuffers(1, &EBO);

  glBindVertexArray(VAO);
  glBindBuffer(GL_ARRAY_BUFFER, VBO);

  glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), &vertices[0],
               GL_STATIC_DRAW);

  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
  glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(uint32_t),
               &indices[0], GL_STATIC_DRAW);

  glEnableVertexAttribArray(0);
  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void *)0);
  glEnableVertexAttribArray(1);
  glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                        (void *)offsetof(Vertex, Normal));
  glEnableVertexAttribArray(2);
  glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                        (void *)offsetof(Vertex, TexCoords));

  glBindVertexArray(0);
}

void Mesh::Draw(GLuint &shaderID) {
  unsigned int diffuseNr = 1;
  unsigned int specularNr = 1;
  unsigned int normalNr = 1;

  bool hasTexture = !textures.empty();

  glUseProgram(shaderID);

  GLint colorLoc = glGetUniformLocation(shaderID, "material.color_diffuse");
  glUniform3f(colorLoc, diffuseColor.x, diffuseColor.y, diffuseColor.z);

  glUniform1i(glGetUniformLocation(shaderID, "useTexture"), hasTexture ? 1 : 0);
  for (unsigned int i = 0; i < textures.size(); i++) {
    glActiveTexture(GL_TEXTURE0 + i);
    std::string number;
    std::string name = textures[i].type;
    if (name == "texture_diffuse")
      number = std::to_string(diffuseNr++);
    else if (name == "texture_specular")
      number = std::to_string(specularNr++);
    else if (name == "texture_normal")
      number = std::to_string(normalNr++);
    else
      number = std::to_string(diffuseNr++);

    std::string uniformName = "material." + name + number;

    GLint location = glGetUniformLocation(shaderID, uniformName.c_str());
    if (location != -1) {
      glUniform1i(location, i);
      glBindTexture(GL_TEXTURE_2D, textures[i].id);
    }
  }
  glActiveTexture(GL_TEXTURE0);

  // draw mesh
  glBindVertexArray(VAO);
  glDrawElements(GL_TRIANGLES, static_cast<unsigned int>(indices.size()),
                 GL_UNSIGNED_INT, 0);
  glBindVertexArray(0);
}

// ----MODEL----
void Model::Draw(GLuint &shaderID) {
  size_t s = meshes.size();
  for (size_t i = 0; i <s; i++) {
    meshes[i].Draw(shaderID);
  }
}

void Model::loadModel(std::string path) {
  Assimp::Importer import;
  const aiScene *scene = import.ReadFile(
      path, aiProcess_Triangulate | aiProcess_FlipUVs | aiProcess_SortByPType |
                aiProcess_PreTransformVertices |
                aiProcess_ValidateDataStructure);

  if (!scene || scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE ||
      !scene->mRootNode) {
    std::cout << "ERROR::ASSIMP::" << import.GetErrorString() << "\n";
    return;
  }
  directory = path.substr(0, path.find_last_of('/'));

  processNode(scene->mRootNode, scene);
}

void Model::processNode(aiNode *node, const aiScene *scene) {
  for (unsigned int i = 0; i < node->mNumMeshes; i++) {
    aiMesh *mesh = scene->mMeshes[node->mMeshes[i]];
    meshes.push_back(processMesh(mesh, scene));
  }
  for (unsigned int i = 0; i < node->mNumChildren; i++) {
    processNode(node->mChildren[i], scene);
  }
}

Mesh Model::processMesh(aiMesh *mesh, const aiScene *scene) {
  // data to fill
  std::vector<Vertex> vertices;
  std::vector<unsigned int> indices;
  std::vector<Texture> textures;

  for (unsigned int i = 0; i < mesh->mNumVertices; i++) {
    Vertex vertex;
    glm::vec3 vector;

    vector.x = mesh->mVertices[i].x;
    vector.y = mesh->mVertices[i].y;
    vector.z = mesh->mVertices[i].z;
    vertex.Position = vector;
    // normals
    if (mesh->HasNormals()) {
      vector.x = mesh->mNormals[i].x;
      vector.y = mesh->mNormals[i].y;
      vector.z = mesh->mNormals[i].z;
      vertex.Normal = vector;
    }
    // texture coordinates
    if (mesh->mTextureCoords[0]) {
      glm::vec2 vec;
      vec.x = mesh->mTextureCoords[0][i].x;
      vec.y = mesh->mTextureCoords[0][i].y;
      vertex.TexCoords = vec;

    } else
      vertex.TexCoords = glm::vec2(0.0f, 0.0f);

    vertices.push_back(vertex);
  }
  for (unsigned int i = 0; i < mesh->mNumFaces; i++) {
    aiFace face = mesh->mFaces[i];
    for (unsigned int j = 0; j < face.mNumIndices; j++)
      indices.push_back(face.mIndices[j]);
  }
  // process materials, color
  aiMaterial *material = scene->mMaterials[mesh->mMaterialIndex];
  aiColor3D color(1.f, 1.f, 1.f); //
  material->Get(AI_MATKEY_COLOR_DIFFUSE, color);
  glm::vec3 meshColor(color.r, color.g, color.b);

  // 1. diffuse maps
  std::vector<Texture> baseMaps = loadMaterialTextures(
      material, aiTextureType_BASE_COLOR, "texture_diffuse");
  textures.insert(textures.end(), baseMaps.begin(), baseMaps.end());

  if (textures.empty()) {
    std::vector<Texture> diffuseMaps = loadMaterialTextures(
        material, aiTextureType_DIFFUSE, "texture_diffuse");
    textures.insert(textures.end(), diffuseMaps.begin(), diffuseMaps.end());
  }

  if (textures.empty()) {
    std::vector<Texture> ambientMaps = loadMaterialTextures(
        material, aiTextureType_AMBIENT, "texture_diffuse");
    textures.insert(textures.end(), ambientMaps.begin(), ambientMaps.end());
  }
  // 2. specular maps
  std::vector<Texture> specularMaps = loadMaterialTextures(
      material, aiTextureType_SPECULAR, "texture_specular");
  textures.insert(textures.end(), specularMaps.begin(), specularMaps.end());
  // 3. normal maps
  std::vector<Texture> normalMaps =
      loadMaterialTextures(material, aiTextureType_NORMALS, "texture_normal");
  if (normalMaps.empty())
    normalMaps =
        loadMaterialTextures(material, aiTextureType_HEIGHT, "texture_normal");
  textures.insert(textures.end(), normalMaps.begin(), normalMaps.end());

  std::vector<Texture> heightMaps = loadMaterialTextures(
      material, aiTextureType_DISPLACEMENT, "texture_height");
  if (heightMaps.empty())
    heightMaps =
        loadMaterialTextures(material, aiTextureType_AMBIENT, "texture_height");
  textures.insert(textures.end(), heightMaps.begin(), heightMaps.end());

  return Mesh(vertices, indices, textures, meshColor);
}

std::vector<Texture> Model::loadMaterialTextures(aiMaterial *mat,
                                                 aiTextureType type,
                                                 std::string typeName) {
  std::vector<Texture> textures;

  for (unsigned int i = 0; i < mat->GetTextureCount(type); i++) {
    aiString str;
    mat->GetTexture(type, i, &str);
    std::string filename = std::string(str.C_Str());

    if (filename.find("_NOR") != std::string::npos ||
        filename.find("_Normal") != std::string::npos) {
      typeName = "texture_normal";
    } else if (filename.find("_COL") != std::string::npos ||
               filename.find("_Color") != std::string::npos) {
      typeName = "texture_diffuse";
    }

    bool skip = false;
    for (unsigned int j = 0; j < textures_loaded.size(); j++) {
      if (std::strcmp(textures_loaded[j].path.data(), str.C_Str()) == 0) {
        Texture texture = textures_loaded[j];
        texture.type = typeName;
        textures.push_back(texture);
        skip = true;
        break;
      }
    }
    if (!skip) {
      Texture texture;
      texture.id = TextureFromFile(str.C_Str(), this->directory);
      texture.type = typeName;
      texture.path = str.C_Str();
      textures.push_back(texture);
      textures_loaded.push_back(texture);
    }
  }
  return textures;
};

glm::vec3 Model::GetCenterPoint() {
  if (meshes.empty())
    return glm::vec3(0.0f);

  float minX = 1e9, minY = 1e9, minZ = 1e9;
  float maxX = -1e9, maxY = -1e9, maxZ = -1e9;

  for (unsigned int i = 0; i < meshes.size(); i++) {
    for (unsigned int j = 0; j < meshes[i].vertices.size(); j++) {
      glm::vec3 pos = meshes[i].vertices[j].Position;
      if (pos.x < minX)
        minX = pos.x;
      if (pos.y < minY)
        minY = pos.y;
      if (pos.z < minZ)
        minZ = pos.z;

      if (pos.x > maxX)
        maxX = pos.x;
      if (pos.y > maxY)
        maxY = pos.y;
      if (pos.z > maxZ)
        maxZ = pos.z;
    }
  }
  return glm::vec3((minX + maxX) / 2.0f, (minY + maxY) / 2.0f,
                   (minZ + maxZ) / 2.0f);
}

float Model::GetDiagonalLength() {
  if (meshes.empty())
    return 0.0f;
  float minX = 1e9, minY = 1e9, minZ = 1e9;
  float maxX = -1e9, maxY = -1e9, maxZ = -1e9;

  for (auto &mesh : meshes) {
    for (auto &v : mesh.vertices) {
      if (v.Position.x < minX)
        minX = v.Position.x;
      if (v.Position.x > maxX)
        maxX = v.Position.x;
      if (v.Position.y < minY)
        minY = v.Position.y;
      if (v.Position.y > maxY)
        maxY = v.Position.y;
      if (v.Position.z < minZ)
        minZ = v.Position.z;
      if (v.Position.z > maxZ)
        maxZ = v.Position.z;
    }
  }
  glm::vec3 minBound(minX, minY, minZ);
  glm::vec3 maxBound(maxX, maxY, maxZ);
  return glm::distance(minBound, maxBound);
}
Eigen::MatrixXd Model::to_eigenV() {
  size_t v_size = 0;
  for (auto &mesh : meshes) {
    v_size += mesh.vertices.size();
  }

  if (v_size == 0)
    return Eigen::MatrixXd(0, 3);

  float minX = std::numeric_limits<float>::max();
  float minY = std::numeric_limits<float>::max();
  float minZ = std::numeric_limits<float>::max();
  float maxX = std::numeric_limits<float>::lowest();
  float maxY = std::numeric_limits<float>::lowest();
  float maxZ = std::numeric_limits<float>::lowest();

  for (auto &mesh : meshes) {
    for (auto &v : mesh.vertices) {
      minX = std::min(minX, v.Position.x);
      minY = std::min(minY, v.Position.y);
      minZ = std::min(minZ, v.Position.z);

      maxX = std::max(maxX, v.Position.x);
      maxY = std::max(maxY, v.Position.y);
      maxZ = std::max(maxZ, v.Position.z);
    }
  }

  float rangeX = maxX - minX;
  float rangeY = maxY - minY;
  float rangeZ = maxZ - minZ;

  float maxRange = std::max({rangeX, rangeY, rangeZ});

  float midX = minX + (rangeX / 2.0f);
  float midY = minY + (rangeY / 2.0f);
  float midZ = minZ + (rangeZ / 2.0f);

  Eigen::MatrixXd V(v_size, 3);
  size_t i = 0;
  for (auto &mesh : meshes) {
    for (auto &v : mesh.vertices) {
      if (maxRange > 0.0f) {
        V(i, 0) = ((v.Position.x - midX) / maxRange) * 2.0f;
        V(i, 1) = ((v.Position.y - midY) / maxRange) * 2.0f;
        V(i, 2) = ((v.Position.z - midZ) / maxRange) * 2.0f;
      } else {
        V(i, 0) = 0.0f;
        V(i, 1) = 0.0f;
        V(i, 2) = 0.0f;
      }
      i++;
    }
  }
  return V;
}

Eigen::MatrixXi Model::to_eigenF() {
  size_t f_size = 0;
  for (auto &mesh : meshes) {
    f_size += mesh.indices.size() / 3;
  }

  Eigen::MatrixXi F(f_size, 3);
  int row = 0;
  int v_offset = 0;
  for (auto &mesh : meshes) {
    for (int i = 0; i < mesh.indices.size(); i += 3) {
      F(row, 0) = mesh.indices[i] + v_offset;
      F(row, 1) = mesh.indices[i + 1] + v_offset;
      F(row, 2) = mesh.indices[i + 2] + v_offset;
      row++;
    }
    v_offset += mesh.vertices.size();
  }
  return F;
}

void Model::updateBuffors() {
  for (auto &mesh : meshes) {
    mesh.updateBuffers();
  }
}

void Mesh::updateBuffers() {
  glBindVertexArray(VAO);
  glBindBuffer(GL_ARRAY_BUFFER, VBO);
  glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), &vertices[0],
               GL_STATIC_DRAW);
  glBindVertexArray(0);
}

Eigen::MatrixXd Mesh::to_eigenV() {
  // Rozmiar macierzy: liczba wierzchołków x 3 (X, Y, Z)
  Eigen::MatrixXd V(vertices.size(), 3);

  for (size_t i = 0; i < vertices.size(); i++) {
    V(i, 0) = vertices[i].Position.x;
    V(i, 1) = vertices[i].Position.y;
    V(i, 2) = vertices[i].Position.z;
  }

  return V;
}

Eigen::MatrixXi Mesh::to_eigenF() {
  // Rozmiar macierzy: liczba trójkątów x 3 wierzchołki
  size_t f_size = indices.size() / 3;
  Eigen::MatrixXi F(f_size, 3);

  int row = 0;
  for (size_t i = 0; i < indices.size(); i += 3) {
    F(row, 0) = indices[i];
    F(row, 1) = indices[i + 1];
    F(row, 2) = indices[i + 2];
    row++;
  }

  return F;
}
