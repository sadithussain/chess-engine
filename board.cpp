#include "board.h"
#include <cassert>

// Constructor: squares is already filled with Piece::Empty by the default
// member initializer in board.h, and the bitboards are zero-initialized, so
// there is nothing else to set up here.
Board::Board() {}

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
