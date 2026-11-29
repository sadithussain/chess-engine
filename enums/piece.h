#ifndef PIECE_H
#define PIECE_H

#include <cstdint>

/**
 * A chess piece, or Piece::Empty for an empty square.
 *
 * Values are encoded so that the low 3 bits hold the piece kind (1 = pawn,
 * 2 = knight, 3 = bishop, 4 = rook, 5 = queen, 6 = king) and the bit above
 * them holds the color (+0 = white, +8 = black). Piece::Empty is 0. Values
 * 7, 8, and 15 and above are not valid pieces.
 */
enum class Piece : uint8_t {
  Empty = 0,
  WhitePawn = 1,
  WhiteKnight,
  WhiteBishop,
  WhiteRook,
  WhiteQueen,
  WhiteKing,
  BlackPawn = 9,
  BlackKnight,
  BlackBishop,
  BlackRook,
  BlackQueen,
  BlackKing,
};

/**
 * Returns the type index of a piece, used to index a per-type bitboard array.
 *
 * Takes the low 3 bits (the piece kind, 1-6) and subtracts 1 so the result
 * starts at 0.
 *
 * @param piece A valid, non-empty Piece.
 * @return 0 = pawn, 1 = knight, 2 = bishop, 3 = rook, 4 = queen, 5 = king.
 *         Piece::Empty gives -1, which is not a usable index.
 */
constexpr int typeIndex(Piece piece) {
  return (static_cast<std::uint8_t>(piece) & 0b111) - 1;
}

/**
 * Returns the color index of a piece, used to index a per-color bitboard array.
 *
 * White pieces are 1-6, so shifting right by 3 gives 0. Black pieces are 9-14,
 * so shifting right by 3 gives 1.
 *
 * @param piece A valid, non-empty Piece.
 * @return 0 = white, 1 = black. Piece::Empty also gives 0, so it is not
 *         distinguishable from white by this function alone.
 */
constexpr int colorIndex(Piece piece) {
  return static_cast<std::uint8_t>(piece) >> 3;
}

#endif // PIECE_H