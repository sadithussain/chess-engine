#ifndef BOARD_H
#define BOARD_H

#include <array>
#include <cstdint>
#include "piece.h"

using namespace std;    

class Board {
public:
    Board();

private:
    // 0 = empty, 1 = pawn, 2 = knight, 3 = bishop, 4 = rook, 5 = queen, 6 = king
    // 1 = white, 0 = black
    array<uint8_t, 64> squares{};

    // 0 = pawn, 1 = knight, 2 = bishop, 3 = rook, 4 = queen, 5 = king
    array<uint64_t, 6> types{};

    // 0 = white, 1 = black
    array<uint64_t, 2> colors{};

    
};

#endif // BOARD_H