#ifndef FASTPLACE_GRID_SPREADING_H
#define FASTPLACE_GRID_SPREADING_H

#include <vector>

#include "placement.h"
#include "system_builder.h"

namespace fastplace {

// Calculates density-balancing spreading forces on a 5x5 chip grid.
void calculateGridSpreadingForces(const PlacementProblem& problem,
                                  const Placement& placement,
                                  std::vector<double>& spreadingDx,
                                  std::vector<double>& spreadingDy);

}  // namespace fastplace

#endif
