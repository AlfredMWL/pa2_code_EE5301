#include "grid_spreading.h"

#include <algorithm>
#include <cmath>
#include <vector>

#include "config.h"

namespace fastplace {

void calculateGridSpreadingForces(
    const PlacementProblem& problem,
    const Placement& placement,
    std::vector<double>& spreadingDx,
    std::vector<double>& spreadingDy) {
    const std::size_t movableCount = problem.movableCellCount;
    const int rows = kSpreadingGridRows;
    const int columns = kSpreadingGridColumns;
    const std::size_t binCount =
        static_cast<std::size_t>(rows * columns);

    spreadingDx.assign(problem.variableCount(), 0.0);
    spreadingDy.assign(problem.variableCount(), 0.0);

    std::vector<int> occupancy(binCount, 0);
    std::vector<std::vector<std::size_t>> binCells(binCount);
    const double binWidth =
        problem.chipWidth / static_cast<double>(columns);
    const double binHeight =
        problem.chipHeight / static_cast<double>(rows);

    // Assign every movable cell to exactly one grid bin.
    for (std::size_t cell = 0; cell < movableCount; ++cell) {
        const int column = std::clamp(
            static_cast<int>(placement.x[cell] / binWidth),
            0, columns - 1);
        const int row = std::clamp(
            static_cast<int>(placement.y[cell] / binHeight),
            0, rows - 1);
        const std::size_t bin =
            static_cast<std::size_t>(row * columns + column);
        ++occupancy[bin];
        binCells[bin].push_back(cell);
    }

    const double targetOccupancy =
        static_cast<double>(movableCount) /
        static_cast<double>(rows * columns);
    // Keep source bins from becoming destinations during this same pass.
    const std::vector<int> initialOccupancy = occupancy;
    // Normalize grid overflow by its bin density while retaining alpha=0.8
    // as the actual movement factor.
    const double forceScale =
        1.0 / std::max(1.0, targetOccupancy);

    for (int sourceRow = 0; sourceRow < rows; ++sourceRow) {
        for (int sourceColumn = 0;
             sourceColumn < columns; ++sourceColumn) {
            const std::size_t sourceBin = static_cast<std::size_t>(
                sourceRow * columns + sourceColumn);
            while (static_cast<double>(occupancy[sourceBin]) >
                   targetOccupancy && !binCells[sourceBin].empty()) {
                std::size_t destination = binCount;
                int nearestDistance = rows + columns;
                for (std::size_t candidate = 0;
                     candidate < binCount; ++candidate) {
                    if (static_cast<double>(
                            initialOccupancy[candidate]) >=
                            targetOccupancy ||
                        static_cast<double>(occupancy[candidate]) >=
                            targetOccupancy) {
                        continue;
                    }
                    const int candidateRow =
                        static_cast<int>(candidate) / columns;
                    const int candidateColumn =
                        static_cast<int>(candidate) % columns;
                    const int distance =
                        std::abs(candidateRow - sourceRow) +
                        std::abs(candidateColumn - sourceColumn);
                    if (distance < nearestDistance) {
                        destination = candidate;
                        nearestDistance = distance;
                    }
                }
                if (destination == binCount) {
                    break;
                }

                const int destinationRow =
                    static_cast<int>(destination) / columns;
                const int destinationColumn =
                    static_cast<int>(destination) % columns;
                const double targetX =
                    (static_cast<double>(destinationColumn) + 0.5) *
                    binWidth;
                const double targetY =
                    (static_cast<double>(destinationRow) + 0.5) *
                    binHeight;
                const std::size_t cell = binCells[sourceBin].back();
                binCells[sourceBin].pop_back();

                spreadingDx[cell] += kSpreadingAlphaX *
                    (targetX - placement.x[cell]) * forceScale;
                spreadingDy[cell] += kSpreadingAlphaY *
                    (targetY - placement.y[cell]) * forceScale;
                --occupancy[sourceBin];
                ++occupancy[destination];
            }
        }
    }
}

}  // namespace fastplace
