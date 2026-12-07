#include "core/mesh.hpp"
#include <assimp/Importer.hpp> // C++ importer interface
#include <assimp/postprocess.h>
#include <assimp/scene.h> //

class Model {
public:
  glm::vec3 GetCenterPoint();
  float GetDiagonalLength();
  Model(std::string path) { loadModel(path); }
  Model (){};
  void Draw(GLuint &shader);
  Mesh processMesh(aiMesh *mesh, const aiScene *scene);
  std::vector<Mesh> meshes;

  Eigen::MatrixXd to_eigenV();
  Eigen::MatrixXi to_eigenF();
  void updateBuffors();
  void loadModel(std::string path);

private:
  std::string directory;
  std::vector<Texture> textures_loaded;

  void processNode(aiNode *node, const aiScene *scene);
  std::vector<Texture> loadMaterialTextures(aiMaterial *mat, aiTextureType type,
                                            std::string typeName);
};