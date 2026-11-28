#include "board.h"
#include <cassert>

#define RANK_1 0
#define RANK_2 1
#define RANK_3 2
#define RANK_4 3
#define RANK_5 4
#define RANK_6 5
#define RANK_7 6
#define RANK_8 7

#define FILE_A 0
#define FILE_B 1
#define FILE_C 2
#define FILE_D 3
#define FILE_E 4
#define FILE_F 5
#define FILE_G 6
#define FILE_H 7

// Constructor: squares is already filled with Piece::Empty by the default
// member initializer in board.h, and the bitboards are zero-initialized, so
// there is nothing else to set up here.
Board::Board() {}

// Returns a board in the standard starting position.
//
// file is the file, 0 = a through 7 = h, seen from white's side. White's back
// rank sits on rank 1 (square file) and black's on rank 8 (square file + 56).
// Both use the same left-to-right order, so the queens share the d-file and the
// kings share the e-file.
Board Board::startingPosition() {
  Board board;

  // Back rank from file a to file h.
  constexpr array<Piece, 8> whiteBackRank = {
      Piece::WhiteRook,   Piece::WhiteKnight, Piece::WhiteBishop,
      Piece::WhiteQueen,  Piece::WhiteKing,   Piece::WhiteBishop,
      Piece::WhiteKnight, Piece::WhiteRook};
  constexpr array<Piece, 8> blackBackRank = {
      Piece::BlackRook,   Piece::BlackKnight, Piece::BlackBishop,
      Piece::BlackQueen,  Piece::BlackKing,   Piece::BlackBishop,
      Piece::BlackKnight, Piece::BlackRook};

  for (int file = FILE_A; file <= FILE_H; file++) {
    board.putPiece(whiteBackRank[file], file);
    board.putPiece(Piece::WhitePawn, file + 8 * RANK_2);
    board.putPiece(Piece::BlackPawn, file + 8 * RANK_7);
    board.putPiece(blackBackRank[file], file + 8 * RANK_8);
  }

  return board;
}

// Returns the piece on a square by reading it straight from the square array.
Piece Board::pieceAt(int square) const {
  assert(square >= 0 && square < 64);
  return squares[square];
}

// Places a piece by updating the square array and the matching type and color
// bitboards. The target square must be empty.
void Board::putPiece(Piece piece, int square) {
  // Catch bad input early: the square must be on the board, and the target
  // square must be empty so we don't leave stale bits in the bitboards.
  assert(square >= 0 && square < 64);
  assert(squares[square] == Piece::Empty);

  // Look up which type and color bitboards this piece belongs to.
  const auto type = typeIndex(piece);
  const auto color = colorIndex(piece);

  // Piece::Empty and other invalid values give an out-of-range type or color
  // index, so this also checks that the piece itself is valid.
  assert(type >= 0 && type < static_cast<int>(types.size()));
  assert(color >= 0 && color < static_cast<int>(colors.size()));

  // Build a mask with only this square's bit set.
  const auto bit = uint64_t(1) << square;

  // Store the piece in the square array so pieceAt() can see it.
  squares[square] = piece;

  // Set this square's bit in the matching type bitboard and color bitboard.
  types[type] |= bit;
  colors[color] |= bit;
}

// Removes a piece by clearing the square and the matching type and color bits,
// then returns the removed piece. Returns Piece::Empty if there was nothing to
// remove.
Piece Board::removePiece(int square) {
  // Read the piece that is currently on the square so we know which bitboards
  // to update and what to return. pieceAt() also asserts that square is valid.
  const Piece piece = pieceAt(square);

  // Nothing to remove, so leave the board unchanged.
  if (piece == Piece::Empty)
    return Piece::Empty;

  // Clear the square in the square array.
  squares[square] = Piece::Empty;

  // Look up the type and color indices the same way putPiece() does, and build
  // a mask with only this square's bit set.
  const auto type = typeIndex(piece);
  const auto color = colorIndex(piece);
  const auto bit = uint64_t(1) << square;

  // Clear this square's bit in the matching type bitboard and color bitboard.
  types[type] &= ~bit;
  colors[color] &= ~bit;

  return piece;
}
