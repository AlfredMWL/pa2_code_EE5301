#ifndef FASTPLACE_CG_SOLVER_H
#define FASTPLACE_CG_SOLVER_H

#include <vector>

#include "sparse_matrix.h"

namespace fastplace {

// Solves A*x = b using diagonally preconditioned conjugate gradient.
bool solveConjugateGradient(const SparseMatrix& matrix,
                            const std::vector<double>& rightHandSide,
                            std::vector<double>& solution,
                            double tolerance,
                            int maximumIterations,
                            int& iterations);

}  // namespace fastplace

#endif
