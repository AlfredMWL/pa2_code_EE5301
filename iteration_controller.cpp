#include "iteration_controller.h"

#include <algorithm>
#include <iostream>
#include <stdexcept>
#include <vector>

#include "cg_solver.h"
#include "config.h"
#include "grid_spreading.h"

namespace fastplace {
namespace {

bool solveOneDirection(const PlacementProblem& problem,
                       const std::vector<double>& fixed,
                       const std::vector<double>& spreading,
                       std::vector<double>& coordinates,
                       int& iterations) {
    if (fixed.size() != problem.variableCount() ||
        spreading.size() != problem.variableCount() ||
        coordinates.size() != problem.variableCount()) {
        throw std::invalid_argument(
            "Phase 2 solve vector dimensions do not match");
    }

    // Q*x = -fixedDx/dy + spreadingDx/dy for each placement direction.
    std::vector<double> rightHandSide(problem.variableCount(), 0.0);
    for (std::size_t variable = 0;
         variable < problem.variableCount(); ++variable) {
        rightHandSide[variable] =
            -fixed[variable] + spreading[variable];
    }

    return solveConjugateGradient(
        problem.q,
        rightHandSide,
        coordinates,
        kConjugateGradientTolerance,
        kConjugateGradientMaximumIterations,
        iterations);
}

void clipMovableCells(const PlacementProblem& problem,
                      Placement& placement) {
    for (std::size_t cell = 0;
         cell < problem.movableCellCount; ++cell) {
        placement.x[cell] = std::clamp(
            placement.x[cell], 0.0, problem.chipWidth);
        placement.y[cell] = std::clamp(
            placement.y[cell], 0.0, problem.chipHeight);
    }
}

}  // namespace

Phase2Result runPhase2Iterations(const PlacementProblem& problem,
                                 const Placement& initialGuess,
                                 double& initialWirelength,
                                 bool verbose) {
    Phase2Result result;
    result.before = initialGuess;
    result.first = initialGuess;
    result.final = initialGuess;
    result.wirelengths.clear();

    // Solve the original wirelength system before applying spreading forces.
    const std::vector<double> noSpreading(problem.variableCount(), 0.0);
    int initialXIterations = 0;
    int initialYIterations = 0;
    const bool solvedInitialX =
        solveOneDirection(problem, problem.dx, noSpreading,
                          result.before.x, initialXIterations);
    const bool solvedInitialY =
        solveOneDirection(problem, problem.dy, noSpreading,
                          result.before.y, initialYIterations);
    if (!solvedInitialX || !solvedInitialY) {
        throw std::runtime_error(
            "Conjugate-gradient solve did not converge for initial placement");
    }

    clipMovableCells(problem, result.before);
    result.first = result.before;
    result.final = result.before;
    initialWirelength = calculateWirelength(problem, result.before);

    for (int iteration = 1;
         iteration <= kPhase2Iterations; ++iteration) {
        std::vector<double> spreadingDx;
        std::vector<double> spreadingDy;
        calculateGridSpreadingForces(
            problem, result.final, spreadingDx, spreadingDy);

        Placement candidate = result.final;
        int xIterations = 0;
        int yIterations = 0;
        const bool solvedX =
            solveOneDirection(problem, problem.dx, spreadingDx,
                              candidate.x, xIterations);
        const bool solvedY =
            solveOneDirection(problem, problem.dy, spreadingDy,
                              candidate.y, yIterations);
        if (!solvedX || !solvedY) {
            throw std::runtime_error(
                "Conjugate-gradient solve did not converge in iteration " +
                std::to_string(iteration));
        }

        clipMovableCells(problem, candidate);
        result.final = candidate;
        if (iteration == 1) {
            result.first = candidate;
        }

        const double wirelength =
            calculateWirelength(problem, candidate);
        result.wirelengths.push_back(wirelength);
        if (verbose) {
            std::cout << "Iteration " << iteration
                      << " wirelength: " << wirelength
                      << " (CG: " << xIterations << "/"
                      << yIterations << ")\n";
        }
    }
    return result;
}

}  // namespace fastplace
