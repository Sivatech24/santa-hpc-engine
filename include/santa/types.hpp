#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include <array>

namespace santa {
using Value = std::uint64_t;

struct Puzzle {
    std::string id;
    std::vector<Value> starts;
    std::vector<Value> targets;
    Value value_limit{};
    int registers{};
    std::string family;
    std::string design_tier;
    int lower_bound{-1};
};

struct Instruction {
    char op{};
    int i{}, j{}, d{};
};

using Program = std::vector<Instruction>;

struct ArithmeticCounts {
    std::uint64_t add{}, sub{}, mul{}, div{};
    std::uint64_t total() const { return add + sub + mul + div; }
};

struct Simulation {
    bool valid{false};
    std::size_t covered{};
    std::size_t target_count{};
    std::size_t executed{};
    Value peak{};
    std::string error;
};

struct PruneResult {
    Program program;
    bool changed{false};
    bool valid{false};
};
}
