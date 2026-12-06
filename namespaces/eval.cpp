#include "eval.h"
#include <bit>

#define KNIGHT_VALUE 320
#define BISHOP_VALUE 330
#define ROOK_VALUE 500
#define QUEEN_VALUE 900
#define PAWN_VALUE 100

using namespace std;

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

int eval::evaluatePosition(const Board &board, Color side) {
  return evaluateMaterial(board, side);
}