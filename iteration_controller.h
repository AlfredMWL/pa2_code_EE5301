#ifndef FASTPLACE_ITERATION_CONTROLLER_H
#define FASTPLACE_ITERATION_CONTROLLER_H

#include <vector>

#include "placement.h"
#include "system_builder.h"

namespace fastplace {

struct Phase2Result {
    Placement before;
    Placement first;
    Placement final;
    std::vector<double> wirelengths;
};

// Runs the Phase 2 spreading and quadratic-reoptimization iterations.
Phase2Result runPhase2Iterations(const PlacementProblem& problem,
                                 const Placement& before,
                                 double& initialWirelength,
                                 bool verbose);

}  // namespace fastplace

#endif
