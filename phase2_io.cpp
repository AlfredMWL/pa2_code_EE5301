#include "phase2_io.h"

#include <fstream>
#include <iomanip>
#include <stdexcept>
#include <string>

namespace fastplace {
namespace {

void writeChecklistPlacement(const std::string& filename,
                             const std::string& basename,
                             const PlacementProblem& problem,
                             const Placement& placement) {
    std::ofstream output(filename);
    if (!output) {
        throw std::runtime_error(
            "Cannot open checklist placement file: " + filename);
    }

    output << "# benchmark=" << basename << '\n'
           << "# name x y type\n"
           << std::setprecision(12);
    for (std::size_t cell = 0;
         cell < problem.movableCellCount; ++cell) {
        output << problem.nodeNames[cell] << ' '
               << placement.x[cell] << ' '
               << placement.y[cell] << " cell\n";
    }
    for (std::size_t pad = 0;
         pad < problem.padLocations.size(); ++pad) {
        const std::size_t node =
            problem.movableCellCount + pad;
        output << problem.nodeNames[node] << ' '
               << problem.padLocations[pad].x << ' '
               << problem.padLocations[pad].y << " pad\n";
    }
    if (!output) {
        throw std::runtime_error(
            "Failed while writing checklist placement file: " + filename);
    }
}

void writeChecklistWirelength(const std::string& filename,
                              double initialWirelength,
                              const std::vector<double>& wirelengths) {
    std::ofstream output(filename);
    if (!output) {
        throw std::runtime_error(
            "Cannot open checklist wirelength file: " + filename);
    }

    output << std::setprecision(12)
           << "Before spreading: " << initialWirelength << '\n';
    for (std::size_t index = 0; index < wirelengths.size(); ++index) {
        output << "After iteration " << index + 1 << ": "
               << wirelengths[index] << '\n';
    }
    if (!output) {
        throw std::runtime_error(
            "Failed while writing checklist wirelength file: " + filename);
    }
}

}  // namespace

void writePhase2Outputs(const std::string& basename,
                        const PlacementProblem& problem,
                        const Phase2Result& result,
                        double initialWirelength) {
    writeChecklistPlacement(basename + "_pre_spreading.txt", basename,
                            problem, result.before);
    writeChecklistPlacement(basename + "_post_spreading.txt", basename,
                            problem, result.final);
    writeChecklistWirelength(basename + "_wire_length.txt", initialWirelength,
                             result.wirelengths);
}

}  // namespace fastplace
