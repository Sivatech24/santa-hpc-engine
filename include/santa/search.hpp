#pragma once
#include "types.hpp"
#include <vector>
namespace santa {
struct SearchConfig {
    std::size_t max_depth{2};
    std::size_t max_candidates_per_puzzle{100000};
};
struct Candidate {
    Instruction instruction;
    Value result{};
    int target_index{-1};
};
// Enumerates one-step executable instructions from the current register state.
// This is a bounded candidate explorer, not a complete multi-step solver.
std::vector<Candidate> enumerate_one_step(const Puzzle& p,
                                          const std::vector<Value>& registers,
                                          const SearchConfig& config);
}
