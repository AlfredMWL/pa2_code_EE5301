#include <exception>
#include <filesystem>
#include <iostream>
#include <string>

#include "iteration_controller.h"
#include "phase2_io.h"
#include "placement.h"
#include "suraj_parser.h"
#include "system_builder.h"

namespace {

// Parses and runs one benchmark, then writes its Phase 2 outputs.
int run(const std::string& basename) {
    const std::filesystem::path inputBase(basename);
    if (basename.empty() || inputBase.has_parent_path() ||
        inputBase.filename() != inputBase || basename == "." ||
        basename == "..") {
        std::cerr << "Input must be a benchmark basename without a path.\n";
        return 2;
    }

    std::string areaFile = basename + ".are";
    std::string netFile = basename + ".net";
    std::string padFile = basename + ".kiaPad";
    if (parseIbmFile(areaFile.data(), netFile.data(), padFile.data()) != 0) {
        return 1;
    }

    const fastplace::PlacementProblem problem =
        fastplace::buildPlacementProblem();
    fastplace::Placement before =
        fastplace::makeInitialPlacement(problem);

    double initialWirelength = 0.0;
    const fastplace::Phase2Result result =
        fastplace::runPhase2Iterations(
            problem, before, initialWirelength, true);
    fastplace::writePhase2Outputs(
        basename, problem, result, initialWirelength);

    std::cout << "Q dimensions: " << problem.q.rows() << " x "
              << problem.q.columns() << '\n'
              << "Q nonzero entries: " << problem.q.values().size() << '\n'
              << "Before spreading wirelength: " << initialWirelength << '\n'
              << "After first iteration: "
              << result.wirelengths.front() << '\n'
              << "After final iteration: "
              << result.wirelengths.back() << '\n'
              << "Wrote " << basename << "/pre_spreading.txt, "
              << basename << "/post_spreading.txt, and "
              << basename << "/wire_length.txt\n";
    return 0;
}

}  // namespace

// Validates the command-line arguments and reports run-time failures.
int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "Usage: " << argv[0] << " <benchmark-basename>\n";
        return 2;
    }

    try {
        return run(argv[1]);
    } catch (const std::exception& error) {
        std::cerr << "FastPlace: " << error.what() << '\n';
        return 1;
    }
}