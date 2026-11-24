#pragma once
#include "core/types.hpp"
#include <render/model.hpp>
#include <glad/glad.h>
#include <Eigen/Core>
#include <Eigen/Sparse>

class Stylizer{
  public:

  void pre_process(int m);
  Stylizer(const matrixXd& V_in, const matrixXi& F_in);

  void stylize(double lambda_param, int max_iters = 100);

  matrixXd getDeformedVertices() const;
  void updateModel(Model &m);
  void rotateInitialOrientation(const matrix3d& rotation);
  double get_change();
  double doSingleIteration(double lambda);


  private:
  matrixXd V;  // Oryginalne pozycje wierzchołków (n x 3)
  matrixXi F;  // Topologia siatki (m x 3)

  matrixXd V_def;                  // Zdeformowane pozycje 
  std::vector<matrix3d> R;         // Macierze rotacji R_i dla każdego wierzchołka
  
  // Zmienne pomocnicze dla algorytmu ADMM 
  vector_vector3d z_admm;    
  vector_vector3d u_admm;
  std::vector<double> rho_admm;
  std::vector<std::vector<int>> A;
  std::vector<int> anchors;

  void buildLaplacian();
  void buildSolver();
  void updateNormals();
  void buildLocalMatrices();
  
  Eigen::SparseMatrix<double> L;          // Macierz Laplace'a z wagami cotangensowymi (w_ij)
  Eigen::VectorXd area_weights;           // Pola powierzchni przypisane wierzchołkom (a_i)
  matrixXd normals;                // Oryginalne wektory normalne wierzchołków (ni)
  std::vector<matrixXd> W;
  std::vector<matrixXd> D;

  double change;
  
  Eigen::SimplicialLLT<Eigen::SparseMatrix<double>> solver; 
  
  // Do loklanego kroku 
  matrix3d solveOrthogonalProcrustes(const matrix3d& M);
  vector3d shrinkage(const vector3d& x, double k);
  void update(int i, matrix3d& R_i, vector3d& z_old);
  // Buduje macierz rzadką L, oblicza wagi cotangensowe i przygotowuje solver. 
  void precompute();
  
  // ADMM do znalezienia optymalnych rotacji R
  void localStep(double lambda_param);
  
  // Rozwiązanie układu liniowego L * V_def = B(R)
  void globalStep();
    
};