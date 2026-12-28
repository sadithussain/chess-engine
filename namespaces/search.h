#ifndef SEARCH_H
#define SEARCH_H

#include "../classes/board.h"
#include "../enums/color.h"
#include "../structs/move.h"
#include <chrono>
#include <optional>

#define MATE_SCORE 100000

namespace search {
std::optional<Move> findBestMove(const Board &board, Color side, int depth = 1);
// Always finish depth 3, then deepen while the per-move budget allows.
std::optional<Move> timedMove(const Board &board, Color side, int maxDepth,
                             std::chrono::milliseconds budget);
int negamax(const Board &board, Color side, int depth, int ply);

// Searches from side's perspective with alpha < beta and nonnegative depth.
// ply is the number of moves from the root and adjusts mate scores.
// A score at or below alpha is an upper bound on the true score. A score at or
// above beta is a lower bound. A score inside the window is exact.
int negamaxAlphaBeta(const Board &board, Color side, int depth, int ply,
                     int alpha, int beta);
} // namespace search

#endif // SEARCH_H
