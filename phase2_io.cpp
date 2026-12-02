#include "phase2_io.h"

#include <filesystem>
#include <fstream>
#include <iomanip>
#include <stdexcept>
#include <string>

namespace fastplace {
namespace {

// Writes cell and pad coordinates to an output placement file.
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

// Writes the initial and per-iteration wirelength measurements.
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

// Creates the benchmark folder and writes its three Phase 2 text outputs.
void writePhase2Outputs(const std::string& basename,
                        const PlacementProblem& problem,
                        const Phase2Result& result,
                        double initialWirelength) {
    const std::filesystem::path outputDirectory(basename);
    std::filesystem::create_directories(outputDirectory);

    writeChecklistPlacement(
        (outputDirectory / "pre_spreading.txt").string(), basename,
        problem, result.before);
    writeChecklistPlacement(
        (outputDirectory / "post_spreading.txt").string(), basename,
        problem, result.final);
    writeChecklistWirelength(
        (outputDirectory / "wire_length.txt").string(),
        initialWirelength, result.wirelengths);
}

}  // namespace fastplace
