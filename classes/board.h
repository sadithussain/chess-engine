#ifndef BOARD_H
#define BOARD_H

#include "../enums/piece.h"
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
   * Returns a board in the standard chess starting position.
   *
   * Squares are numbered from white's perspective. Square 0 is a1 at the
   * bottom left, and indices increase left to right along a rank (a, b, c,
   * d, e, f, g, h), then upward one rank at a time. Rank r, file f is square
   * (r - 1) * 8 + f, with files a-h numbered 0-7.
   *
   * For each file i from 0 to 7:
   *  - square i is white's back rank (rank 1, a1-h1)
   *  - square i + 8 is a white pawn (rank 2, a2-h2)
   *  - square i + 48 is a black pawn (rank 7, a7-h7)
   *  - square i + 56 is black's back rank (rank 8, a8-h8)
   *
   * Both back ranks, from file a to file h, are rook, knight, bishop, queen,
   * king, bishop, knight, rook. The remaining squares are empty.
   *
   * @return A new Board with all 32 pieces on their starting squares.
   */
  static Board startingPosition();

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

  /**
   * Returns a bitboard of the squares a knight attacks from a given square.
   *
   * A knight jumps over pieces, so the result depends only on the square and
   * not on what is on the board. Jumps that would land off the board are
   * dropped, so a knight on a corner attacks only 2 squares and one in the
   * center attacks 8. For example, a knight on a1 (square 0) attacks b3 and c2
   * (squares 17 and 10).
   *
   * Precondition (checked with assert in debug builds): square is in the range
   * 0-63 inclusive.
   *
   * @param square Index of the knight's square, in the range 0-63 inclusive.
   * @return A bitboard with bit i set for each on-board square with index i
   *         that a knight on square attacks.
   */
  static uint64_t knightAttacks(int square);

  /**
   * Returns a bitboard of the squares a bishop on a given square attacks.
   *
   * A bishop slides along the four diagonals. Each ray includes every empty
   * square up to and including the first occupied square, then stops. Squares
   * past that blocker are left out. A blocker of either color ends the ray and
   * is itself included; piece color is not consulted.
   *
   * The result depends only on the square and the occupancy bitboard, so the
   * same routine covers the diagonal moves of a queen.
   *
   * Precondition (checked with assert in debug builds): square is in the range
   * 0-63 inclusive.
   *
   * @param square   Index of the bishop's square, in the range 0-63 inclusive.
   * @param occupied Bitboard with bit i set for every square i that blocks a
   *                 ray. Bits past the first blocker in each direction have no
   *                 effect.
   * @return A bitboard with bit i set for each square i the bishop attacks,
   *         including the first occupied square on each diagonal.
   */
  static uint64_t bishopAttacks(int square, uint64_t occupied);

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

  /**
   * Returns whether a square is occupied according to an occupancy bitboard.
   *
   * Precondition (checked with assert in debug builds): square is in the range
   * 0-63 inclusive.
   *
   * @param square   Index of the square to test, in the range 0-63 inclusive.
   * @param occupied Bitboard with bit i set for every occupied square i.
   * @return true if bit square of occupied is set, false otherwise.
   */
  static bool squareIsOccupied(int square, uint64_t occupied);

  /**
   * Returns whether two pieces are the same color.
   *
   * Both pieces must be real pieces. Piece::Empty has no color, but
   * colorIndex() gives it 0, the same as white, so passing it would wrongly
   * match any white piece. This is not checked.
   *
   * @param p1 The first piece. Must not be Piece::Empty.
   * @param p2 The second piece. Must not be Piece::Empty.
   * @return true if both are white or both are black, false otherwise.
   */
  static bool sameColor(Piece p1, Piece p2);
};

#endif // BOARD_H