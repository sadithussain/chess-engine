#include "search.h"
#include "eval.h"
#include "movegen.h"
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <limits>

using namespace std;

namespace {
using Clock = chrono::steady_clock;
struct Limits {
  Clock::time_point deadline = Clock::time_point::max();
  const atomic_bool *cancel = nullptr;
};

// Use a symmetric range wider than any evaluation or mate score.
constexpr int infinity = numeric_limits<int>::max();

// Scores are from the side to move's perspective. Alpha is the best score
// this side can already count on. Beta is the score at which the opponent
// would choose a different line.
//
// Use wider bounds so a caller can pass INT_MIN without overflow when the
// window is negated for the opponent.
// An interrupted subtree has no score. Discard the incomplete iteration.
optional<int> searchAlphaBeta(const Board &board, Color side, int depth,
                              int ply, int64_t alpha, int64_t beta,
                              const Limits &limits = {}) {
  if ((limits.cancel && limits.cancel->load(memory_order_relaxed)) ||
      (limits.deadline != Clock::time_point::max() &&
       Clock::now() >= limits.deadline))
    return nullopt;
  const auto moves = movegen::generateLegalMoves(board, side);

  // Check for mate or stalemate even at the depth limit. Adding ply to a
  // losing mate score favors delaying a loss and, after negation, winning
  // sooner.
  if (moves.empty()) {
    return board.inCheck(side) ? -MATE_SCORE + ply : 0;
  }

  // At the depth limit, evaluate positions that still have legal moves.
  if (depth == 0) {
    return eval::evaluatePosition(board, side);
  }

  const Color opponent = side == Color::White ? Color::Black : Color::White;
  int bestScore = -infinity;
  for (const Move &move : moves) {
    Board child = board;
    child.makeMove(move);

    // The recursive score favors the opponent, so negate it. Negating the
    // window reverses the endpoints, turning [alpha, beta] into [-beta,
    // -alpha].
    auto reply = searchAlphaBeta(child, opponent, depth - 1, ply + 1, -beta,
                                 -alpha, limits);
    if (!reply)
      return nullopt;
    const int score = -*reply;

    // Track the best result found here separately from the inherited alpha.
    // A better result raises the lower bound for the remaining moves.
    bestScore = max(bestScore, score);
    alpha = max(alpha, static_cast<int64_t>(score));

    // The opponent can avoid this line once our score reaches beta, so any
    // additional improvement here would leave their decision unchanged.
    if (alpha >= beta) {
      break;
    }
  }

  // A result outside the original window gives a bound. Inside it, the score
  // is exact for this search depth.
  return bestScore;
}

optional<Move> searchRoot(const Board &board, Color side, int depth,
                          const Limits &limits, const vector<Move> &moves) {
  assert(depth >= 1);

  const Color opponent = side == Color::White ? Color::Black : Color::White;

  if (moves.empty()) {
    return nullopt;
  }

  Move bestMove = moves.front();
  int bestScore = -infinity;
  for (const Move &move : moves) {
    Board child = board;
    child.makeMove(move);

    // At the root, bestScore is alpha and the upper bound is open. In the
    // opponent's window, -bestScore becomes beta. If our best is +50 and a
    // reply leaves us with +30, the opponent scores -30 and reaches beta (-50).
    auto reply = searchAlphaBeta(child, opponent, depth - 1, 1, -infinity,
                                 -bestScore, limits);
    if (!reply)
      return nullopt;
    const int score = -*reply;

    // Only a strict improvement replaces the best move, preserving the first
    // move among ties.
    if (score > bestScore) {
      bestScore = score;
      bestMove = move;
    }
  }

  return bestMove;
}
} // namespace

optional<Move> search::findBestMove(const Board &board, Color side, int depth) {
  return searchRoot(board, side, depth, {},
                    movegen::generateLegalMoves(board, side));
}

optional<Move> search::timedMove(const Board &board, Color side, int maxDepth,
                                 optional<chrono::milliseconds> budget,
                                 const atomic_bool *cancel) {
  assert(maxDepth >= 1);
  const Limits limits{
      budget ? Clock::now() + *budget : Clock::time_point::max(), cancel};
  const auto moves = movegen::generateLegalMoves(board, side);
  if (moves.empty())
    return nullopt;
  Move best = moves.front();
  for (int depth = budget ? 1 : maxDepth; depth <= maxDepth; ++depth) {
    auto completed = searchRoot(board, side, depth, limits, moves);
    if (cancel && cancel->load())
      return nullopt;
    if (!completed)
      break;
    best = *completed;
  }
  return best;
}

int search::negamaxAlphaBeta(const Board &board, Color side, int depth, int ply,
                             int alpha, int beta) {
  assert(depth >= 0);
  assert(alpha < beta);
  return searchAlphaBeta(board, side, depth, ply, alpha, beta).value();
}

// Plain negamax uses the same scoring rules and searches every legal reply
// at each node above the depth limit.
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
