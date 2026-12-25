#pragma once
#include "types.hpp"
namespace santa {
Simulation simulate(const Puzzle& puzzle, const Program& program);
PruneResult dependency_prune(const Puzzle& puzzle, const Program& program);
}
