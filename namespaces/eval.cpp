#include "eval.h"
#include <algorithm>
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

// Count remaining non-pawn material in phase units (24 at the start).
int phaseUnits(const Board &b, Color c) {
  return popcount(b.getKnightBitboard(c) | b.getBishopBitboard(c)) +
         2 * popcount(b.getRookBitboard(c)) + 4 * popcount(b.getQueenBitboard(c));
}

int structure(const Board &b, Color c, Color enemy, int phase) {
  const auto pawns = b.getPawnBitboard(c);
  const auto opposing = b.getPawnBitboard(enemy);
  int score = popcount(b.getBishopBitboard(c)) >= 2 ? 30 : 0;
  constexpr uint64_t fileA = 0x0101010101010101ULL;
  for (int f = 0; f < 8; ++f) {
    const auto file = fileA << f;
    const auto adjacent = (f ? file >> 1 : 0) | (f < 7 ? file << 1 : 0);
    auto group = pawns & file;
    if (!group) {
      score += popcount(file & b.getRookBitboard(c)) * (opposing & file ? 10 : 18);
      continue;
    }
    score -= 14 * (popcount(group) - 1);
    if (!(pawns & adjacent))
      score -= 11 * popcount(group);
    while (group) {
      const int sq = countr_zero(group);
      group &= group - 1;
      const int rank = c == Color::White ? sq / 8 : 7 - sq / 8;
      if (rank == 0 || rank == 7)
        continue;
      if (f == 3 || f == 4)
        score += min(2, rank - 1) * 11;
      if (Board::pawnAttacks(sq, enemy) & pawns)
        score += 7;
      const auto ahead = c == Color::White ? ~0ULL << (sq / 8 * 8 + 8)
                                           : ~0ULL >> (64 - sq / 8 * 8);
      if (!(ahead & ((opposing & (file | adjacent)) | (pawns & file)))) {
        constexpr int passed[] = {0, 6, 10, 18, 32, 55, 95};
        score += passed[rank] * (48 - phase) / 24;
      }
    }
  }

  if (auto king = b.getKingBitboard(c)) {
    const int sq = countr_zero(king);
    const int f = sq % 8, r = c == Color::White ? sq / 8 : 7 - sq / 8;
    const int center = min(f, 7 - f) + min(r, 7 - r);
    const auto shield = (c == Color::White ? king << 8 : king >> 8) |
                        Board::pawnAttacks(sq, c);
    const int safety = 10 * popcount(shield & pawns) - 15 * min(r, 3) +
                       (r == 0 && (f == 2 || f == 6) ? 24 : 0);
    score += (phase * safety + (24 - phase) * 8 * center) / 24;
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
  if (board.insufficientMaterial())
    return 0;
  const Color enemy = side == Color::White ? Color::Black : Color::White;
  const int phase = min(24, phaseUnits(board, side) + phaseUnits(board, enemy));
  return evaluateMaterial(board, side) + evaluatePieceSquares(board, side) +
         structure(board, side, enemy, phase) - structure(board, enemy, side, phase);
}
