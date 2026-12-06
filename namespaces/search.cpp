#include "search.h"
#include "eval.h"
#include "movegen.h"
#include <cassert>

using namespace std;

optional<Move> search::findBestMove(const Board &board, Color side, int depth) {
  assert(depth >= 1);

  const Color opponent = side == Color::White ? Color::Black : Color::White;

  const auto moves = movegen::generateLegalMoves(board, side);

  if (moves.empty()) {
    return nullopt;
  }

  Move bestMove = moves[0];
  Board child = board;
  child.makeMove(bestMove);
  int bestScore = -negamax(child, opponent, depth - 1, 1);

  for (size_t i = 1; i < moves.size(); i++) {
    const Move &move = moves[i];
    child = board;
    child.makeMove(move);
    int score = -negamax(child, opponent, depth - 1, 1);
    if (score > bestScore) {
      bestScore = score;
      bestMove = move;
    }
  }

  return bestMove;
}

int search::negamax(const Board &board, Color side, int depth, int ply) {
  assert(depth >= 0);

  const auto moves = movegen::generateLegalMoves(board, side);

  if (moves.empty()) {
    return board.inCheck(side) ? -MATE_SCORE + ply : 0;
  }

  if (depth == 0) {
    return eval::evaluatePosition(board, side);
  }

  const Color opponent = side == Color::White ? Color::Black : Color::White;
  Board child = board;
  child.makeMove(moves[0]);
  int bestScore = -negamax(child, opponent, depth - 1, ply + 1);

  for (size_t i = 1; i < moves.size(); i++) {
    const Move &move = moves[i];
    child = board;
    child.makeMove(move);
    int score = -negamax(child, opponent, depth - 1, ply + 1);
    if (score > bestScore) {
      bestScore = score;
    }
  }

  return bestScore;
}