#include "eval.h"
#include <array>
#include <bit>

#define KNIGHT_VALUE 320
#define BISHOP_VALUE 330
#define ROOK_VALUE 500
#define QUEEN_VALUE 900
#define PAWN_VALUE 100

using namespace std;

namespace {

// Bonuses in centipawns, one row per rank from a1 to h8 for White.
// Knights favor the center. Bishops get a smaller bonus for developing
// off the back rank and toward the center.
constexpr array<int, 64> knightSquares = {
    -24, -16, -10, -8, -8, -10, -16, -24,
    -16,  -6,   0,  2,  2,   0,  -6, -16,
    -10,   0,   8, 12, 12,   8,   0, -10,
     -8,   4,  12, 20, 20,  12,   4,  -8,
     -8,   4,  12, 20, 20,  12,   4,  -8,
    -10,   0,   8, 12, 12,   8,   0, -10,
    -16,  -6,   0,  2,  2,   0,  -6, -16,
    -24, -16, -10, -8, -8, -10, -16, -24,
};

constexpr array<int, 64> bishopSquares = {
    -10, -6, -6, -6, -6, -6, -6, -10,
     -4,  4,  2,  4,  4,  2,  4,  -4,
     -4,  4,  8,  8,  8,  8,  4,  -4,
     -4,  2,  6, 10, 10,  6,  2,  -4,
     -4,  2,  6, 10, 10,  6,  2,  -4,
     -4,  2,  6,  6,  6,  6,  2,  -4,
     -6,  0,  2,  2,  2,  2,  0,  -6,
    -10, -6, -4, -4, -4, -4, -6, -10,
};

int scoreSquares(uint64_t pieces, Color color, const array<int, 64> &table) {
  int score = 0;
  while (pieces != 0) {
    const int square = countr_zero(pieces);
    // Flip the rank for Black while keeping the file, so a8 maps to a1.
    const int tableSquare = color == Color::White ? square : (square ^ 56);
    score += table[tableSquare];
    pieces &= pieces - 1;
  }
  return score;
}

} // namespace

int eval::evaluateMaterial(const Board &board, Color side) {
  int whiteMaterial = 0;

  whiteMaterial +=
      KNIGHT_VALUE * popcount(board.getKnightBitboard(Color::White));
  whiteMaterial +=
      BISHOP_VALUE * popcount(board.getBishopBitboard(Color::White));
  whiteMaterial += ROOK_VALUE * popcount(board.getRookBitboard(Color::White));
  whiteMaterial += QUEEN_VALUE * popcount(board.getQueenBitboard(Color::White));
  whiteMaterial += PAWN_VALUE * popcount(board.getPawnBitboard(Color::White));

  int blackMaterial = 0;

  blackMaterial +=
      KNIGHT_VALUE * popcount(board.getKnightBitboard(Color::Black));
  blackMaterial +=
      BISHOP_VALUE * popcount(board.getBishopBitboard(Color::Black));
  blackMaterial += ROOK_VALUE * popcount(board.getRookBitboard(Color::Black));
  blackMaterial += QUEEN_VALUE * popcount(board.getQueenBitboard(Color::Black));
  blackMaterial += PAWN_VALUE * popcount(board.getPawnBitboard(Color::Black));

  return side == Color::White ? whiteMaterial - blackMaterial
                              : blackMaterial - whiteMaterial;
}

int eval::evaluatePieceSquares(const Board &board, Color side) {
  const Color opponent = side == Color::White ? Color::Black : Color::White;
  const int ownScore =
      scoreSquares(board.getKnightBitboard(side), side, knightSquares) +
      scoreSquares(board.getBishopBitboard(side), side, bishopSquares);
  const int opponentScore =
      scoreSquares(board.getKnightBitboard(opponent), opponent, knightSquares) +
      scoreSquares(board.getBishopBitboard(opponent), opponent, bishopSquares);
  return ownScore - opponentScore;
}

int eval::evaluatePosition(const Board &board, Color side) {
  return evaluateMaterial(board, side) + evaluatePieceSquares(board, side);
}
