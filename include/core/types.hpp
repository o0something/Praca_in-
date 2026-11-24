#pragma once

#include <Eigen/Core>
#include <Eigen/Sparse>
#include <assimp/Importer.hpp> // C++ importer interface
#include <assimp/postprocess.h>
#include <assimp/scene.h> // Output data structure
#include <glad/glad.h>
#include <glm/fwd.hpp>
#include <glm/glm.hpp>

#ifndef PROJECT_ROOT_DIR
#define PROJECT_ROOT_DIR "./"
#endif

enum CameraMovement {
  ORBIT_LEFT,
  ORBIT_RIGHT,
  ORBIT_UP,
  ORBIT_DOWN,
  ZOOM_IN,
  ZOOM_OUT,
  FRONT,
  BACK,
  LEFT,
  RIGHT
};


#define vector_vector3d std::vector<Eigen::Vector3d>
#define matrixXd Eigen::MatrixXd
#define vectorXd Eigen::VectorXd
#define matrixXi Eigen::MatrixXi 
#define matrix3d Eigen::Matrix3d
#define vector3d Eigen::Vector3d
