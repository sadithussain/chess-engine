#ifndef SEARCH_H
#define SEARCH_H

#include "../classes/board.h"
#include "../enums/color.h"
#include "../structs/move.h"
#include <atomic>
#include <chrono>
#include <optional>

#define MATE_SCORE 100000

namespace search {
std::optional<Move> findBestMove(const Board &board, Color side, int depth = 1);
// Timed searches can stop on a stable choice. Unlimited keeps searching
// to maxDepth unless the move is forced or a mate has been resolved.
// Both extend forcing exchanges past the nominal depth.
std::optional<Move> timedMove(const Board &board, Color side, int maxDepth,
                              std::optional<std::chrono::milliseconds> budget,
                              const std::atomic_bool *cancel = nullptr,
                              int lossLimit = 0);
int negamax(const Board &board, Color side, int depth, int ply);

// Searches from side's perspective with alpha < beta and nonnegative depth.
// ply is the number of moves from the root and adjusts mate scores.
// A score at or below alpha is an upper bound on the true score. A score at or
// above beta is a lower bound. A score inside the window is exact.
int negamaxAlphaBeta(const Board &board, Color side, int depth, int ply,
                     int alpha, int beta);
} // namespace search

#endif // SEARCH_H
