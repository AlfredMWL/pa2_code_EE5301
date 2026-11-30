#ifndef FASTPLACE_CONFIG_H
#define FASTPLACE_CONFIG_H

namespace fastplace {

enum class HyperedgeModel {
    Clique,
    Star
};

constexpr HyperedgeModel kHyperedgeModel = HyperedgeModel::Star;
constexpr double kCellWidth = 1.0;
constexpr double kCellHeight = 1.0;
constexpr double kDiagonalRegularization = 1e-6;
constexpr int kPhase2Iterations = 10;
constexpr int kSpreadingGridRows = 5;
constexpr int kSpreadingGridColumns = 5;
constexpr double kSpreadingAlphaX = 0.8;
constexpr double kSpreadingAlphaY = 0.8;
constexpr double kConjugateGradientTolerance = 1e-8;
constexpr int kConjugateGradientMaximumIterations = 2000;

}  // namespace fastplace

#endif