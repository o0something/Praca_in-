#include "core/types.hpp"
#include "comp/stylizer.hpp"
#include <cstddef>
#include <igl/per_vertex_normals.h>
#include <iostream>

Stylizer::Stylizer(const matrixXd& V_in, const matrixXi& F_in) : V(V_in), F(F_in), V_def(V_in){
  int n = V.rows();
  R.resize(n, matrix3d::Identity());
  z_admm.resize(n, vector3d::Zero());
  u_admm.resize(n, vector3d::Zero());
  rho_admm.resize(n, 1.0);
  precompute();
};

void Stylizer::precompute(){
  buildLaplacian();
  buildSolver();
  updateNormals();
  buildLocalMatrices();
};

void Stylizer::stylize(double lambda_param, int max_iters){
  matrixXd V_prev = V;
  if (lambda_param == 0) {
    return;
  }
  for (int iter = 0; iter < max_iters; ++iter) {
    localStep(lambda_param);
    globalStep();
    change = (V_def - V_prev).norm() / V_def.rows();

    if (iter > 25 && change < 1e-4) {
      std::cout << "Zbieżność po " << iter << " iteracjach\n";
      break;
    }
    V_prev = V_def;
  }
};

double Stylizer::get_change(){
  return change;
}

matrixXd Stylizer::getDeformedVertices() const{
  return V_def;
};

void Stylizer::updateModel(Model &m){
  int v_idx = 0;

  for (Mesh &mesh : m.meshes) {

    for (Vertex &vertex : mesh.vertices) {
      vertex.Position.x = (float)V_def(v_idx, 0);
      vertex.Position.y = (float)V_def(v_idx, 1);
      vertex.Position.z = (float)V_def(v_idx, 2);
      v_idx++;
    }
  }
  m.updateBuffors();
};
void Stylizer::rotateInitialOrientation(const matrix3d& rotation){
  V = (V * rotation.transpose()).eval();

  V_def = V;

  updateNormals();
  buildLocalMatrices();
};

void Stylizer::updateNormals(){
  igl::per_vertex_normals(V, F, normals);

  // Sanitacja zdegenerowanych normalnych
  for (int i = 0; i < normals.rows(); i++) {
    double len = normals.row(i).norm();
    if (std::isnan(len) || len < 1e-6)
      normals.row(i) = Eigen::RowVector3d(0.0, 1.0, 0.0);
    else
      normals.row(i) /= len;
  }
};

void Stylizer::buildLocalMatrices(){
  D.clear();
  D.reserve(V.rows());
  W.clear();
  W.reserve(V.rows());

  for (int i = 0; i < V.rows(); i++) {
    const auto &Negih = A[i];
    int deg = (int)Negih.size();

    matrixXd Di(3, deg);
    matrixXd Wi = matrixXd::Zero(deg, deg);

    for (int j = 0; j < deg; j++) {
      int idx_j = Negih[j];
      Di.col(j) = (V.row(idx_j) - V.row(i)).transpose();

      double w = L.coeff(i, idx_j);
      if (std::isnan(w) || std::isinf(w))
        w = 0.0;
      double safe_w = std::min(std::max(1e-5, w), 10.0);

      Wi(j, j) = safe_w;
    }
    D.push_back(Di);
    W.push_back(Wi);
  }
};


matrix3d Stylizer::solveOrthogonalProcrustes(const matrix3d& M){
  if (M.hasNaN() || !M.allFinite()) {
    return Eigen::Matrix3d::Identity();
  }

  Eigen::JacobiSVD<Eigen::Matrix3d> svd(M, Eigen::ComputeFullU |
                                               Eigen::ComputeFullV);

  Eigen::Matrix3d U = svd.matrixU();
  Eigen::Matrix3d V = svd.matrixV();

  Eigen::Matrix3d R = V * U.transpose();

  // wymóg to R w SO(3) (czyste obroty), wyznacznik musi wynosić dokładnie 1.
  // Jeśli wyznacznik wynosi -1 (odbicie), musimy skorygować znak ostatniej
  // kolumny macierzy V.
  if (R.determinant() < 0) {
    V.col(2) *= -1.0;
    R = V * U.transpose();
  }

  return R;
};

vector3d Stylizer::shrinkage(const vector3d& x, double k){
  vector3d s;
  for (int j = 0; j < 3; ++j) {
    if (x(j) == 0.0) {
      s(j) = 0.0;
    } else {
      s(j) = x(j) * std::max(0.0, 1.0 - (k / std::abs(x(j))));
    }
  }
  return s;
};

void Stylizer::update(int i, matrix3d& R_i, vector3d& z_old){
  const double mu = 10.0;
  const double tau = 2.0;
  const double rho_max = 1e4;
  const double rho_min = 1e-6;

  Eigen::Vector3d n_i = normals.row(i).transpose();
  double primal = (R_i * n_i - z_admm[i]).norm();
  double dual = rho_admm[i] * (z_admm[i] - z_old).norm();

  if (primal > mu * dual && rho_admm[i] * tau < rho_max) {
    rho_admm[i] *= tau;
    u_admm[i] /= tau;
  } else if (dual > mu * primal && rho_admm[i] / tau > rho_min) {
    rho_admm[i] /= tau;
    u_admm[i] *= tau;
  }
};
  
void Stylizer::localStep(double lambda_param){
  size_t n = V.rows();
  // ON CUDA
  // A[i] - neighbours of v_i
  // di_def fix for comp
  for (int i = 1; i<n ;++i){
    matrixXd Di_def(3, A[i].size());
    for (int j = 0; j < A[i].size(); j++) {
      int indx_j = A[i][j];
      vector3d d_ij = (V_def.row(indx_j) - V_def.row(i)).transpose();
      Di_def(0, j) = d_ij.x();
      Di_def(1, j) = d_ij.y();
      Di_def(2, j) = d_ij.z();
    }

    vector3d n_i = normals.row(i).transpose();

    // Eq. 8 (Rozwiązanie problemu Procrustesa)
    Eigen::Matrix3d Mi =
        D[i] * W[i] * Di_def.transpose() +
        rho_admm[i] * n_i * (z_admm[i] - u_admm[i]).transpose();

    double scale = Mi.norm();
    if (scale < 1e-8)
      scale = 1e-8;
    Mi += (scale * 1e-3) * R[i];
    Eigen::Matrix3d R_i = solveOrthogonalProcrustes(Mi);
    R[i] = R_i;

    vector3d pre_z = z_admm[i];

    // Eq. 9 (Shrinkage)
    vector3d xi = R_i * n_i + u_admm[i];
    double k = lambda_param * area_weights[i] / rho_admm[i];
    z_admm[i] = shrinkage(xi, k);

    // Eq. 6 (Aktualizacja zmiennej dualnej U)
    u_admm[i] = u_admm[i] + R_i * n_i - z_admm[i];
    (update(i, R_i, pre_z));
  }

};
  
void Stylizer::globalStep(){
  matrixXd B = matrixXd::Zero(V.rows(), 3);
  // A[i] - neighbours for v_i
  for (int i = 0; i < V.rows(); i++) {
    vector3d target_edge;
    for (int j = 0; j < A[i].size(); j++) {
      int indx_j = A[i][j];
      vector3d d_ij = (V.row(i) - V.row(indx_j)).transpose();

      vector3d target_edge =
          0.5 * W[i](j, j) * (R[i] + R[indx_j]) * d_ij;
      B.row(i) += target_edge.transpose();
    }
    B.row(i) += 1e-4 * V.row(i);
  }

  // in arap user choose anchors
  double penalty = 1e8;
  for (int a : anchors) {
    B.row(a) += penalty * V.row(a);
  }

  V_def = solver.solve(B);
  if (solver.info() != Eigen::Success) {
    std::cerr << "BŁĄD: Solver nie powiódł się!\n";
  }
};

double Stylizer::doSingleIteration(double lambda_param) {
  if (lambda_param == 0) return 0.0;

  Eigen::MatrixXd V_prev = V_def; 

  localStep(lambda_param);
  globalStep();

  double change = (V_def - V_prev).norm() / V_def.rows();
  return change;
}

    