#ifndef SEARCH_H
#define SEARCH_H

#include "../classes/board.h"
#include "../enums/color.h"
#include "../structs/move.h"
#include <optional>

#define MATE_SCORE 100000

namespace search {
std::optional<Move> findBestMove(const Board &board, Color side, int depth = 1);
int negamax(const Board &board, Color side, int depth, int ply);
} // namespace search

#endif // SEARCH_H