#ifndef MOVEGEN_H
#define MOVEGEN_H

#include "../classes/board.h"
#include "../structs/move.h"
#include <vector>

namespace movegen {
std::vector<Move> generateKnightMoves(const Board &board, Color side);
}

#endif // MOVEGEN_H