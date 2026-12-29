#pragma once
#include "../structs/move.h"
#include <cmath>
#include <random>
#include <vector>

namespace choice {
inline int draw(int count) {
  thread_local std::mt19937 rng{std::random_device{}()};
  return std::uniform_int_distribution<int>(0, count - 1)(rng);
}

// A single roll per turn, never per candidate or iterative deepening pass.
struct Policy {
  int percent = 0, maxLoss = 0;
  int allowance(int roll) const { return roll < percent ? maxLoss : 0; }
  int sample() const { return percent ? allowance(draw(100)) : 0; }
};

struct ScoredMove {
  Move move;
  int score;
};

inline ScoredMove select(ScoredMove best, int limit,
                         const std::vector<ScoredMove> &scores) {
  if (!limit || std::abs(best.score) >= 99000)
    return best;
  int eligible = 0;
  auto picked = best;
  for (auto candidate : scores) {
    int loss = best.score - candidate.score;
    if (loss > 0 && loss <= limit && std::abs(candidate.score) < 99000 &&
        draw(++eligible) == 0)
      picked = candidate;
  }
  return picked;
}
} // namespace choice
