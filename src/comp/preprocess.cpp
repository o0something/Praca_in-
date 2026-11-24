#include "comp/stylizer.hpp"
#include <iostream>
#include <queue>
#include <igl/adjacency_list.h>
#include <igl/connected_components.h>
#include <igl/cotmatrix.h>
#include <igl/massmatrix.h>

void Stylizer::buildLaplacian(){  Eigen::SparseMatrix<double> M;
  igl::massmatrix(V, F, igl::MASSMATRIX_TYPE_BARYCENTRIC, M);
  area_weights = M.diagonal();

  igl::cotmatrix(V, F, L);
  igl::adjacency_list(F, A);

  assert(F.maxCoeff() < V.rows() && "F odwołuje się poza V!");
  assert((int)A.size() == V.rows() && "A i V niezgodne rozmiary!");
};

void Stylizer::buildSolver(){
    Eigen::SparseMatrix<double> L_spd = -L;
  std::vector<Eigen::Triplet<double>> triplets;
  /*
  Regularyzacja macierzy Laplace'a i automatyczny wybór punktów kotwiczących (anchors) 
  w celu zapewnienia jednoznacznego rozwiązania układu równań.
  */
  for (int i = 0; i < V.rows(); i++) {
    double diag_sum = 0.0;
    for (int indx_j : A[i]) {
      double orig_w = L.coeff(i, indx_j);
      if (std::isnan(orig_w) || std::isinf(orig_w))
        orig_w = 0.0;

      double safe_w = std::min(std::max(1e-5, orig_w), 10.0);

      triplets.push_back(Eigen::Triplet<double>(i, indx_j, -safe_w));
      diag_sum += safe_w;
    }
    triplets.push_back(Eigen::Triplet<double>(i, i, diag_sum + 1e-4));
  }
  L_spd.setFromTriplets(triplets.begin(), triplets.end());

  std::vector<bool> visited(V.rows(), false);
  anchors.clear();

  for (int i = 0; i < V.rows(); ++i) {
    if (!visited[i]) {
      std::vector<int> component_vertices;

      std::queue<int> q;
      q.push(i);
      visited[i] = true;
      component_vertices.push_back(i);

      while (!q.empty()) {
        int curr = q.front();
        q.pop();
        for (int neighbor : A[curr]) {
          if (!visited[neighbor]) {
            visited[neighbor] = true;
            q.push(neighbor);
            component_vertices.push_back(neighbor);
          }
        }
      }

      Eigen::RowVector3d comp_center = Eigen::RowVector3d::Zero();
      for (int v_idx : component_vertices) {
        comp_center += V.row(v_idx);
      }
      comp_center /= component_vertices.size();

      int best_anchor = component_vertices[0];
      double min_dist = (V.row(best_anchor) - comp_center).norm();

      for (int v_idx : component_vertices) {
        double dist = (V.row(v_idx) - comp_center).norm();
        if (dist < min_dist) {
          min_dist = dist;
          best_anchor = v_idx;
        }
      }

      anchors.push_back(best_anchor);
    }
  }

  double penalty = 1e8;
  for (int a : anchors) {
    L_spd.coeffRef(a, a) += penalty;
  }

  L_spd.makeCompressed();
  solver.compute(L_spd);

  if (solver.info() != Eigen::Success) {
    std::cerr
        << "BŁAD Solver!\n";
  }
};
void Stylizer::pre_process(int m){

};