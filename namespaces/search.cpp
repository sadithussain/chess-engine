#include "search.h"
#include "choice.h"
#include "eval.h"
#include "movegen.h"
#include <algorithm>
#include <bit>
#include <cassert>
#include <cstdint>
#include <limits>

using namespace std;

namespace {
using Clock = chrono::steady_clock;
constexpr int infinity = numeric_limits<int>::max();

Color other(Color side) {
  return side == Color::White ? Color::Black : Color::White;
}

enum Bound { Exact, Lower, Upper };
struct Entry {
  uint64_t key = 0;
  Move move{};
  int score = 0, depth = -1, ply = 0;
  Bound bound = Exact;
};

// The table belongs to one search. Include every field affecting legal moves.
uint64_t positionKey(const Board &b, Color side) {
  uint64_t key = 1 + int(side);
  auto mix = [&](uint64_t bits) {
    key = rotl(key ^ bits, 27) * 0x9e3779b97f4a7c15ULL;
  };
  for (auto c : {Color::White, Color::Black}) {
    mix(b.getPawnBitboard(c));
    mix(b.getKnightBitboard(c));
    mix(b.getBishopBitboard(c));
    mix(b.getRookBitboard(c));
    mix(b.getQueenBitboard(c));
    mix(b.getKingBitboard(c));
    mix(b.hasKingsideCastlingRight(c) + 2 * b.hasQueensideCastlingRight(c));
  }
  mix(b.hasEnPassantSquare() ? b.getEnPassantSquare() + 1 : 0);
  return key ^ (key >> 32);
}

struct Search {
  Clock::time_point deadline = Clock::time_point::max();
  const atomic_bool *cancel = nullptr;
  vector<Entry> table;
  array<Move, 64> killers{};

  bool stopped() const {
    return (cancel && cancel->load(memory_order_relaxed)) ||
           (deadline != Clock::time_point::max() && Clock::now() >= deadline);
  }
};

// A diagonal pawn move to an empty square is en passant.
int tacticalPriority(const Board &b, Move m) {
  int victim = typeIndex(b.pieceAt(m.to)) + 1;
  int attacker = typeIndex(b.pieceAt(m.from)) + 1;
  if (!victim && attacker == 1 && m.from % 8 != m.to % 8)
    victim = 1;
  return (victim ? 10 * victim - attacker : 0) +
         20 * (typeIndex(m.promotion) + 1);
}

// The public negamax comparison routines use a strict depth cutoff. During
// play, extend captures, promotions and all check evasions at the horizon.
optional<int> searchAlphaBeta(const Board &board, Color side, int depth,
                              int ply, int64_t alpha, int64_t beta,
                              Search &ctx) {
  if (ctx.stopped())
    return nullopt;
  const bool playing = !ctx.table.empty();
  if (playing && board.insufficientMaterial())
    return 0;
  const bool quietSearch = depth <= 0;
  const bool checked = board.inCheck(side);
  const int64_t originalAlpha = alpha;
  Entry *slot = nullptr;
  uint64_t key = 0;
  Move preferred{};
  if (playing && !quietSearch) {
    key = positionKey(board, side);
    slot = &ctx.table[key % ctx.table.size()];
    if (slot->key == key && slot->depth >= 0) {
      preferred = slot->move;
      // Mate scores are relative to the root, so only reuse at the same ply.
      if (slot->ply == ply && slot->depth == depth &&
          (slot->bound == Exact || (slot->bound == Lower && slot->score >= beta) ||
           (slot->bound == Upper && slot->score <= alpha)))
        return slot->score;
    }
  }

  auto moves = movegen::generatePseudoLegalMoves(board, side);
  const bool cutoff = quietSearch && (!playing || depth <= -12);
  const bool standPat = quietSearch && !checked;
  int best = -infinity;
  if (standPat || cutoff)
    best = eval::evaluatePosition(board, side);
  alpha = max<int64_t>(alpha, best);

  // Check for at least one legal move before accepting a static score.
  bool legal = false;
  Move bestMove{};
  const Move killer = ply >= 0 && ply < int(ctx.killers.size()) ? ctx.killers[ply] : Move{};
  if (playing && !cutoff && alpha < beta) {
    // Only sort tactical moves. Most positions have many quiet moves.
    auto quiet = partition(moves.begin(), moves.end(), [&](Move m) {
      return tacticalPriority(board, m) != 0;
    });
    sort(moves.begin(), quiet, [&](Move a, Move b) {
      return tacticalPriority(board, a) > tacticalPriority(board, b);
    });
    if (!quietSearch) {
      auto k = find(quiet, moves.end(), killer);
      if (k != moves.end())
        iter_swap(quiet, k);
      auto p = find(moves.begin(), moves.end(), preferred);
      if (p != moves.end())
        iter_swap(moves.begin(), p);
    }
  }
  for (Move move : moves) {
    const bool skip = standPat && !tacticalPriority(board, move);
    if (legal && skip)
      break; // All remaining moves are quiet.
    Board child = board;
    child.makeMove(move);
    if (child.inCheck(side))
      continue;
    legal = true;
    if (cutoff || alpha >= beta)
      return best;
    if (skip)
      continue;
    auto reply = searchAlphaBeta(child, other(side), depth - 1, ply + 1,
                                 -beta, -alpha, ctx);
    if (!reply)
      return nullopt;
    if (-*reply > best) {
      best = -*reply;
      bestMove = move;
    }
    alpha = max<int64_t>(alpha, best);
    if (alpha >= beta) {
      if (playing && ply >= 0 && ply < int(ctx.killers.size()) &&
          !tacticalPriority(board, move))
        ctx.killers[ply] = move;
      break;
    }
  }
  if (!legal)
    return checked ? -MATE_SCORE + ply : 0;
  if (slot)
    *slot = {key, bestMove, best, depth, ply,
             best <= originalAlpha ? Upper : best >= beta ? Lower : Exact};
  return best;
}
} // namespace

optional<Move> search::findBestMove(const Board &board, Color side, int depth) {
  return timedMove(board, side, depth, nullopt);
}

optional<Move> search::timedMove(const Board &board, Color side, int maxDepth,
                                 optional<chrono::milliseconds> budget,
                                 const atomic_bool *cancel, int lossLimit) {
  assert(maxDepth >= 1);
  const auto start = Clock::now();
  Search ctx;
  ctx.cancel = cancel;
  if (budget)
    ctx.deadline = start + *budget;
  auto moves = movegen::generateLegalMoves(board, side);
  if (moves.empty() || (cancel && cancel->load()))
    return nullopt;
  Move best = moves.front();
  if (moves.size() == 1 || ctx.stopped())
    return best;

  Move selected = best;
  vector<choice::ScoredMove> scores;
  ctx.table.resize(1 << 16);
  int previous = 0, stable = 0;
  for (int depth = 1; depth <= maxDepth; ++depth) {
    int score = -infinity;
    Move candidate = best;
    bool clear = true;
    // Try last iteration's winner first. Search challengers with enough
    // slack to distinguish a clear lead from a narrow fail-low.
    constexpr int margin = 70;
    scores.clear();
    // Fail-low bounds must be strictly outside the allowed loss.
    const int window = max(margin, lossLimit + 1);
    for (Move move : moves) {
      Board child = board;
      child.makeMove(move);
      auto reply = searchAlphaBeta(child, other(side), depth - 1, 1, -infinity,
                                   min<int64_t>(infinity, int64_t(window) - score), ctx);
      if (cancel && cancel->load())
        return nullopt;
      if (!reply)
        return selected;
      if (lossLimit && -*reply > int64_t(score) - window)
        scores.push_back({move, -*reply});
      if (-*reply == MATE_SCORE - 1)
        return move;
      if (-*reply > score) {
        clear = score <= -*reply - margin;
        score = -*reply;
        candidate = move;
      } else if (-*reply > score - margin) {
        clear = false;
      }
    }
    stable = candidate == best && abs(score - previous) <= 35 ? stable + 1 : 1;
    best = candidate;
    selected = choice::select({best, score}, lossLimit, scores).move;
    previous = score;
    if (abs(score) >= MATE_SCORE - depth - 12)
      break;
    if (budget && stable >= 3 && depth >= 4 &&
        (clear || Clock::now() - start >= *budget / 5))
      break;
    iter_swap(moves.begin(), find(moves.begin(), moves.end(), best));
  }
  return selected;
}

int search::negamaxAlphaBeta(const Board &board, Color side, int depth, int ply,
                             int alpha, int beta) {
  assert(depth >= 0);
  assert(alpha < beta);
  Search ctx;
  return searchAlphaBeta(board, side, depth, ply, alpha, beta, ctx).value();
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
