#pragma once
#include "types.hpp"
#include <map>
#include <string>
#include <vector>

namespace santa {
using FeatureMap = std::map<std::string, double>;
FeatureMap extract_features(const Puzzle& p);
std::vector<Value> unique_candidates(const Puzzle& p);
ArithmeticCounts arithmetic_matches_cpu(const Puzzle& p);
ArithmeticCounts arithmetic_matches(const Puzzle& p);
void write_feature_csv(const std::string& path,
                       const std::vector<Puzzle>& puzzles);
}
