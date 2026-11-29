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

// Returns a bitboard of the squares a knight attacks from the given square.
// Knights jump over pieces, so the result depends only on the square.
uint64_t Board::knightAttacks(int square) {
  // Catch bad input early: the square must be on the board.
  assert(square >= 0 && square < 64);

  // The eight L-shaped jumps a knight can make, as {rank change, file change}
  // pairs. They are listed in order around the square.
  constexpr array<array<int, 2>, 8> knightMoves = {
      {{2, 1}, {1, 2}, {-1, 2}, {-2, 1}, {-2, -1}, {-1, -2}, {1, -2}, {2, -1}}};

  // Bitboard of attacked squares. Starts empty and gets one bit per valid jump.
  uint64_t attacks = 0;

  // Split the square index into rank (row, 0-7) and file (column, 0-7).
  // Since square = rank * 8 + file, division and modulo recover both parts.
  int rank = square / 8;
  int file = square % 8;

  for (const auto &move : knightMoves) {
    // Apply the jump to get the destination's rank and file.
    int newRank = rank + move[0];
    int newFile = file + move[1];

    // Skip jumps that land off the board. Near an edge or corner, some of the
    // eight jumps go past it, and those are not attacks.
    if (newRank >= RANK_1 && newRank <= RANK_8 && newFile >= FILE_A &&
        newFile <= FILE_H) {
      // Convert the destination back to a square index and set its bit.
      int newSquare = newRank * 8 + newFile;
      attacks |= (uint64_t(1) << newSquare);
    }
  }

  // Every on-board destination now has its bit set.
  return attacks;
}

// Returns true if the square's bit is set in the occupied bitboard.
bool Board::squareIsOccupied(int square, uint64_t occupied) {
  // Catch bad input early: shifting by 64 or more bits is undefined behavior.
  assert(square >= 0 && square < 64);

  // Mask with only this square's bit set, then keep just that bit of occupied.
  // The result is non-zero exactly when the square is occupied.
  return (occupied & (uint64_t(1) << square)) != 0;
}

// Returns true if both pieces have the same color.
bool Board::sameColor(Piece p1, Piece p2) {
  // colorIndex() gives 0 for white and 1 for black. It also gives 0 for
  // Piece::Empty, so callers must only pass real pieces.
  return colorIndex(p1) == colorIndex(p2);
}

// Returns a bitboard of the squares a bishop on the given square attacks.
// Each diagonal ray includes every empty square up to and including the first
// occupied square, then stops. A blocker of either color is included.
uint64_t Board::bishopAttacks(int square, uint64_t occupied) {
  // Catch bad input early: the square must be on the board.
  assert(square >= 0 && square < 64);

  // The four diagonal directions, as {rank change, file change} pairs.
  constexpr array<array<int, 2>, 4> bishopMoves{
      {{1, 1}, {-1, 1}, {1, -1}, {-1, -1}}};

  // Bitboard of attacked squares. Starts empty and gets one bit per square.
  uint64_t attacks = 0;

  // Split the square index into rank (row, 0-7) and file (column, 0-7).
  int rank = square / 8;
  int file = square % 8;

  for (const auto &move : bishopMoves) {
    // Walk outward along this diagonal. A ray is at most 7 squares long.
    for (int i = 1; i < 8; i++) {
      // Step i squares in this direction from the starting square.
      int newRank = rank + move[0] * i;
      int newFile = file + move[1] * i;

      // Stop at the edge of the board. This is checked before computing the
      // square index, because an off-board index is not a valid bit position.
      if (newRank < RANK_1 || newRank > RANK_8 || newFile < FILE_A ||
          newFile > FILE_H) {
        break;
      }

      int newSquare = newRank * 8 + newFile;
      const uint64_t bit = uint64_t(1) << newSquare;

      // Every square reached is attacked, including a blocker.
      attacks |= bit;

      // A piece of either color ends the ray. Squares beyond it are skipped.
      if (squareIsOccupied(newSquare, occupied))
        break;
    }
  }
  return attacks;
}

uint64_t Board::rookAttacks(int square, uint64_t occupied) {
  // Catch bad input early: the square must be on the board.
  assert(square >= 0 && square < 64);

  // The four orthogonal directions, as {rank change, file change} pairs.
  constexpr array<array<int, 2>, 4> rookMoves{
      {{1, 0}, {-1, 0}, {0, 1}, {0, -1}}};

  // Bitboard of attacked squares. Starts empty and gets one bit per square.
  uint64_t attacks = 0;

  // Split the square index into rank (row, 0-7) and file (column, 0-7).
  int rank = square / 8;
  int file = square % 8;

  for (const auto &move : rookMoves) {
    // Walk outward along this direction. A ray is at most 7 squares long.
    for (int i = 1; i < 8; i++) {
      // Step i squares in this direction from the starting square.
      int newRank = rank + move[0] * i;
      int newFile = file + move[1] * i;

      // Stop at the edge of the board. This is checked before computing the
      // square index, because an off-board index is not a valid bit position.
      if (newRank < RANK_1 || newRank > RANK_8 || newFile < FILE_A ||
          newFile > FILE_H) {
        break;
      }

      int newSquare = newRank * 8 + newFile;
      const uint64_t bit = uint64_t(1) << newSquare;

      // Every square reached is attacked, including a blocker.
      attacks |= bit;

      // A piece of either color ends the ray. Squares beyond it are skipped.
      if (squareIsOccupied(newSquare, occupied)) {
        break;
      }
    }
  }

  return attacks;
}

uint64_t Board::queenAttacks(int square, uint64_t occupied) {
  // Catch bad input early: the square must be on the board.
  assert(square >= 0 && square < 64);

  // A queen moves like a rook and a bishop combined, so its attacks are the
  // union of the two sliding attack sets from the same square and occupancy.
  uint64_t attacks =
      rookAttacks(square, occupied) | bishopAttacks(square, occupied);
  return attacks;
}

uint64_t Board::kingAttacks(int square) {
  // Catch bad input early: the square must be on the board.
  assert(square >= 0 && square < 64);

  // The eight adjacent squares, as {rank change, file change} pairs.
  constexpr array<array<int, 2>, 8> kingMoves{
      {{1, 0}, {-1, 0}, {0, 1}, {0, -1}, {1, 1}, {-1, 1}, {1, -1}, {-1, -1}}};

  // Bitboard of attacked squares. Starts empty and gets one bit per valid step.
  uint64_t attacks = 0;

  // Split the square index into rank (row, 0-7) and file (column, 0-7).
  int rank = square / 8;
  int file = square % 8;

  for (const auto &move : kingMoves) {
    // Apply the one-square step to get the destination's rank and file.
    int newRank = rank + move[0];
    int newFile = file + move[1];

    // Skip steps that land off the board. Edge and corner squares have fewer
    // neighbors, and those missing neighbors are not attacks.
    if (newRank >= RANK_1 && newRank <= RANK_8 && newFile >= FILE_A &&
        newFile <= FILE_H) {
      // Convert the destination back to a square index and set its bit.
      int newSquare = newRank * 8 + newFile;
      const uint64_t bit = uint64_t(1) << newSquare;
      attacks |= bit;
    }
  }

  return attacks;
}

uint64_t Board::pawnAttacks(int square, Color color) {
  // Catch bad input early: the square must be on the board.
  assert(square >= 0 && square < 64);

  // The two diagonal capture directions, given as file changes. A pawn always
  // captures one file to the left or right, so only the file varies here. The
  // rank change depends on color and is computed below.
  constexpr array<int, 2> fileOffsets{1, -1};

  // Bitboard of attacked squares. Starts empty and gets one bit per capture.
  uint64_t attacks = 0;

  // Split the square index into rank (row, 0-7) and file (column, 0-7).
  int rank = square / 8;
  int file = square % 8;

  // A pawn captures one rank forward, and "forward" depends on color. White
  // pawns move toward higher ranks, so the rank goes up by 1. Black pawns move
  // toward lower ranks, so the rank goes down by 1. Both captures share this
  // rank, so it is computed once here instead of inside the loop.
  int newRank = rank + (color == Color::White ? 1 : -1);

  for (const auto &fileOffset : fileOffsets) {
    // Move one file left or right to get the capture square's file. The file
    // step is the same for both colors.
    int newFile = file + fileOffset;

    // Skip diagonals that land off the board. Edge pawns have only one capture
    // square, and a pawn on the last rank has none.
    if (newRank >= RANK_1 && newRank <= RANK_8 && newFile >= FILE_A &&
        newFile <= FILE_H) {
      // Convert the destination back to a square index and set its bit.
      int newSquare = newRank * 8 + newFile;
      const uint64_t bit = uint64_t(1) << newSquare;
      attacks |= bit;
    }
  }

  return attacks;
}