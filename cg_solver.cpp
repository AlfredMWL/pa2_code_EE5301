#include "cg_solver.h"

#include <cmath>
#include <stdexcept>

namespace fastplace {
namespace {

// Returns the dot product of two equally sized vectors.
double dot(const std::vector<double>& left,
           const std::vector<double>& right) {
    double sum = 0.0;
    for (std::size_t index = 0; index < left.size(); ++index) {
        sum += left[index] * right[index];
    }
    return sum;
}

// Multiplies a sparse matrix by a vector.
void multiply(const SparseMatrix& matrix,
              const std::vector<double>& input,
              std::vector<double>& output) {
    if (input.size() != matrix.rows()) {
        throw std::invalid_argument(
            "Sparse matrix input has the wrong dimension");
    }

    output.assign(matrix.rows(), 0.0);
    const std::vector<std::size_t>& offsets = matrix.rowOffsets();
    const std::vector<std::size_t>& columns = matrix.columnIndices();
    const std::vector<double>& values = matrix.values();

    for (std::size_t row = 0; row < matrix.rows(); ++row) {
        for (std::size_t entry = offsets[row];
             entry < offsets[row + 1]; ++entry) {
            output[row] += values[entry] * input[columns[entry]];
        }
    }
}

// Returns a diagonal entry, or zero when it is absent.
double diagonalValue(const SparseMatrix& matrix, std::size_t row) {
    const std::vector<std::size_t>& offsets = matrix.rowOffsets();
    const std::vector<std::size_t>& columns = matrix.columnIndices();
    const std::vector<double>& values = matrix.values();
    for (std::size_t entry = offsets[row];
         entry < offsets[row + 1]; ++entry) {
        if (columns[entry] == row) {
            return values[entry];
        }
    }
    return 0.0;
}

}  // namespace

// Solves a positive-definite sparse system using diagonal preconditioning.
bool solveConjugateGradient(const SparseMatrix& matrix,
                            const std::vector<double>& rightHandSide,
                            std::vector<double>& solution,
                            double tolerance,
                            int maximumIterations,
                            int& iterations) {
    const std::size_t dimension = matrix.rows();
    if (rightHandSide.size() != dimension ||
        solution.size() != dimension) {
        throw std::invalid_argument(
            "Conjugate-gradient vectors have the wrong dimension");
    }
    if (tolerance <= 0.0 || maximumIterations <= 0) {
        throw std::invalid_argument(
            "Conjugate-gradient settings must be positive");
    }

    iterations = 0;
    std::vector<double> product(dimension, 0.0);
    std::vector<double> residual(dimension, 0.0);
    std::vector<double> preconditioned(dimension, 0.0);
    std::vector<double> direction(dimension, 0.0);
    multiply(matrix, solution, product);

    for (std::size_t row = 0; row < dimension; ++row) {
        residual[row] = rightHandSide[row] - product[row];
        const double diagonal = diagonalValue(matrix, row);
        if (!(diagonal > 0.0)) {
            throw std::runtime_error(
                "Sparse matrix has a non-positive diagonal");
        }
        preconditioned[row] = residual[row] / diagonal;
    }

    const double rhsMagnitude =
        std::sqrt(dot(rightHandSide, rightHandSide));
    const double threshold =
        tolerance * std::max(rhsMagnitude, 1.0);
    if (std::sqrt(dot(residual, residual)) <= threshold) {
        return true;
    }

    direction = preconditioned;
    double residualPreconditioned = dot(residual, preconditioned);

    for (int iteration = 0; iteration < maximumIterations; ++iteration) {
        multiply(matrix, direction, product);
        const double denominator = dot(direction, product);
        if (!(denominator > 0.0)) {
            return false;
        }

        const double step =
            residualPreconditioned / denominator;
        for (std::size_t row = 0; row < dimension; ++row) {
            solution[row] += step * direction[row];
            residual[row] -= step * product[row];
        }
        iterations = iteration + 1;

        if (std::sqrt(dot(residual, residual)) <= threshold) {
            return true;
        }

        for (std::size_t row = 0; row < dimension; ++row) {
            const double diagonal = diagonalValue(matrix, row);
            preconditioned[row] = residual[row] / diagonal;
        }

        const double nextResidualPreconditioned =
            dot(residual, preconditioned);
        const double beta =
            nextResidualPreconditioned / residualPreconditioned;
        for (std::size_t row = 0; row < dimension; ++row) {
            direction[row] =
                preconditioned[row] + beta * direction[row];
        }
        residualPreconditioned = nextResidualPreconditioned;
    }
    return false;
}

}  // namespace fastplace
