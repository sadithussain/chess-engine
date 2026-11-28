#ifndef PIECE_H
#define PIECE_H

#include <cstdint>

enum class Piece : uint8_t {
    Empty = 0,
    WhitePawn = 1, WhiteKnight, WhiteBishop, WhiteRook, WhiteQueen, WhiteKing,
    BlackPawn = 9, BlackKnight, BlackBishop, BlackRook, BlackQueen, BlackKing,
};

#endif // PIECE_H