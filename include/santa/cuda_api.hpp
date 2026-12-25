#pragma once
#include "types.hpp"
namespace santa {
#ifdef SANTA_HAS_CUDA
bool cuda_available();
ArithmeticCounts arithmetic_matches_cuda(const Puzzle& p);
#else
inline bool cuda_available() { return false; }
#endif
}
