#ifndef FASTPLACE_PHASE2_IO_H
#define FASTPLACE_PHASE2_IO_H

#include <string>

#include "iteration_controller.h"
#include "system_builder.h"

namespace fastplace {

// Writes all Phase 2 placement snapshots and wirelength history.
void writePhase2Outputs(const std::string& basename,
                        const PlacementProblem& problem,
                        const Phase2Result& result,
                        double initialWirelength);

}  // namespace fastplace

#endif
