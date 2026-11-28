#ifndef BOARD_H
#define BOARD_H

#include "piece.h"
#include <array>
#include <cstdint>

using namespace std;

class Board {
public:
  /**
   * Creates an empty board.
   *
   * All squares start as Piece::Empty, and no bits are set in the bitboards.
   */
  Board();

  /**
   * Returns the piece currently on a square.
   *
   * Precondition (checked with assert in debug builds): square is in the range
   * 0-63 inclusive.
   *
   * @param square Index of the square to query, in the range 0-63 inclusive.
   * @return The Piece on that square, or Piece::Empty if the square is empty.
   */
  Piece pieceAt(int square) const;

private:
  // The piece on each square, indexed 0-63. Every square starts as
  // Piece::Empty. See piece.h for how Piece values are encoded.
  array<Piece, 64> squares{Piece::Empty};

  // One bitboard per piece type, regardless of color. Bit i of types[t] is set
  // if square i holds a piece of type t. Indexed by typeIndex():
  // 0 = pawn, 1 = knight, 2 = bishop, 3 = rook, 4 = queen, 5 = king.
  array<uint64_t, 6> types{};

  // One bitboard per color. Bit i of colors[c] is set if square i holds a piece
  // of color c. Indexed by colorIndex(): 0 = white, 1 = black.
  array<uint64_t, 2> colors{};

  /**
   * Places a piece on a square and updates the bitboards to match.
   *
   * The target square must be empty. To replace a piece, call removePiece()
   * on that square first; otherwise the old piece's bits would stay set in the
   * bitboards.
   *
   * Preconditions (checked with assert in debug builds):
   *  - piece is a valid Piece enumerator: WhitePawn through WhiteKing, or
   *    BlackPawn through BlackKing. Piece::Empty is not valid.
   *  - square is in the range 0-63 inclusive.
   *  - The target square is currently Piece::Empty.
   *
   * @param piece  The piece to place. Must not be Piece::Empty.
   * @param square Index of the target square, in the range 0-63 inclusive. Bit
   *               0 is the least significant bit of the uint64_t bitboards.
   */
  void putPiece(Piece piece, int square);

  /**
   * Removes whatever piece is on a square and updates the bitboards to match.
   *
   * If the square is already empty, nothing changes and Piece::Empty is
   * returned.
   *
   * Precondition (checked with assert in debug builds): square is in the range
   * 0-63 inclusive.
   *
   * @param square Index of the square to clear, in the range 0-63 inclusive.
   * @return The piece that was removed, or Piece::Empty if the square was
   *         already empty.
   */
  Piece removePiece(int square);
};

#endif // BOARD_H