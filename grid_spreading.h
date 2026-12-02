#ifndef FASTPLACE_GRID_SPREADING_H
#define FASTPLACE_GRID_SPREADING_H

#include <vector>

#include "placement.h"
#include "system_builder.h"

namespace fastplace {

// Calculates damped coordinate shifts toward target bins on a 5x5 grid.
void calculateGridSpreadingShifts(const PlacementProblem& problem,
                                  const Placement& placement,
                                  std::vector<double>& spreadingDx,
                                  std::vector<double>& spreadingDy);

}  // namespace fastplace

#endif
