#pragma once

#include "BlockGrid.hpp"
#include "DeepslateLayer.hpp"
#include <array>
#include <vector>

using Cell = std::array<int, 4>; // x y z ore type

// the largest face-connected ore cluster holding all 16 stone / deepslate variants; its size (0: none)
int largestCluster(BlockGrid &grid, const DeepslateLayer &layer, std::vector<Cell> &best);
