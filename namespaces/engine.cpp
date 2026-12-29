#include "v2.h"
#include "choice.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <mutex>
#include <thread>
using namespace std;
namespace v2 {
namespace {
using Clock = chrono::steady_clock;
constexpr int Mate = 100000, MaxPly = 96, Win = Mate - MaxPly;
enum Bound : uint8_t { Empty, Exact, Lower, Upper };
struct Entry {
  uint64_t key = 0;
  uint64_t context = 0;
  int score = 0;
  uint16_t move = 0;
  uint8_t depth = 0, age = 0;
  Bound bound = Empty;
};
uint16_t pack(Move m) {
  return m.from | (m.to << 6) | (int(m.promotion) << 12);
}
int encode(int s, int ply) {
  return s >= Win ? s + ply : s <= -Win ? s - ply : s;
}
} // namespace
// Short striped locks protect entire bucket reads and replacements. A search
// owns its table until every helper has joined.
class Table {
  using Bucket = array<Entry, 4>;
  vector<Bucket> buckets;
  mutex locks[1024];

public:
  uint8_t age = 0;
  explicit Table(int mb)
      : buckets(size_t(clamp(mb, 1, 256)) * 1024 * 1024 / sizeof(Bucket)) {}
  Entry probe(uint64_t k) {
    auto i = k % buckets.size();
    lock_guard guard(locks[i % 1024]);
    for (auto &e : buckets[i])
      if (e.bound && e.key == k)
        return e;
    return {};
  }
  void save(Entry e) {
    auto i = e.key % buckets.size();
    lock_guard guard(locks[i % 1024]);
    auto &bucket = buckets[i];
    auto *victim = &bucket[0];
    auto merit = [&](const Entry &old) {
      return old.depth - 8 * int(uint8_t(age - old.age)) +
             (old.bound == Exact ? 3 : 0);
    };
    for (auto &old : bucket) {
      if (!old.bound || old.key == e.key) {
        if (old.bound && old.age == age && old.depth > e.depth + 2 &&
            e.bound != Exact)
          return;
        victim = &old;
        break;
      }
      if (merit(old) < merit(*victim))
        victim = &old;
    }
    *victim = e;
  }
};
namespace {
struct Shared {
  Table &table;
  const atomic_bool *cancel;
  Clock::time_point deadline;
  atomic_bool done{false};
  atomic<uint64_t> nodes{0}, hits{0};
  bool cancelled() const {
    return cancel && cancel->load(memory_order_relaxed);
  }
  bool stopped() const {
    return done.load(memory_order_relaxed) || cancelled() ||
           Clock::now() >= deadline;
  }
};
bool capture(const Board &b, Move m) {
  return b.pieceAt(m.to) != Piece::Empty ||
         (typeIndex(b.pieceAt(m.from)) == 0 && m.from % 8 != m.to % 8);
}
uint64_t appendKey(uint64_t context, uint64_t k) {
  return rotl(context, 13) ^ (k * 0x9e3779b97f4a7c15ULL);
}
struct Worker {
  Shared &shared;
  Board b;
  vector<uint64_t> path;
  uint64_t context = 0, nodes = 0, hits = 0;
  int history[2][64][64]{};
  uint16_t killers[MaxPly][2]{};
  bool aborted = false;
  Worker(Shared &s, const Position &p) : shared(s), b(p.board), path(p.prior) {
    path.reserve(path.size() + MaxPly);
    for (auto k : path)
      context = appendKey(context, k);
  }
  ~Worker() {
    shared.nodes += nodes;
    shared.hits += hits;
  }
  bool repeated(uint64_t key, int half) const {
    int count = 0;
    for (int i = 2; i <= half && i <= int(path.size()); i += 2)
      if (path[path.size() - i] == key && ++count == 2)
        return true;
    return false;
  }
  int priority(Color c, Move m, uint16_t tt, int ply) {
    auto code = pack(m);
    if (tt == code)
      return 1000000;
    if (capture(b, m) || m.promotion != Piece::Empty) {
      int gain = exchange(b, m);
      return (gain >= 0 ? 100000 : -50000) + gain * 8 -
             typeIndex(b.pieceAt(m.from));
    }
    if (killers[ply][0] == code)
      return 30000;
    if (killers[ply][1] == code)
      return 29000;
    return history[int(c)][m.from][m.to];
  }
  int search(Color c, int depth, int ply, int alpha, int beta, int half,
             uint64_t ctx, bool nullBranch = false, int extensions = 0) {
    ++nodes;
    if (shared.stopped()) {
      aborted = true;
      return 0;
    }
    if (b.insufficientMaterial())
      return 0;
    auto key = repetitionKey(b, c);
    bool check = b.inCheck(c);
    if (!nullBranch && (half >= 100 || repeated(key, half)))
      return check && !generate(b, c).n ? -Mate + ply : 0;
    alpha = max(alpha, -Mate + ply);
    beta = min(beta, Mate - ply - 1);
    if (alpha >= beta)
      return alpha;
    const int original = alpha;
    bool pv = beta - alpha > 1;
    if (check && depth > 0 && extensions < 2) {
      ++depth;
      ++extensions;
    }
    bool q = depth <= 0;
    bool tactical = q && !check;
    auto tag = appendKey(ctx, half);
    Entry hit;
    if (!q && !nullBranch) {
      hit = shared.table.probe(key);
      if (hit.bound) {
        ++hits;
        int score = encode(hit.score, -ply);
        // Reuse the move across histories, but bounds only on matching paths.
        if (!pv && hit.context == tag && hit.depth >= depth &&
            (hit.bound == Exact || (hit.bound == Lower && score >= beta) ||
             (hit.bound == Upper && score <= alpha)))
          return score;
      }
    }
    auto moves = generate(b, c, tactical);
    if (!moves.n && (!tactical || !generate(b, c).n))
      return check ? -Mate + ply : 0;
    if (popcount(b.getOccupiedBitboard()) <= 4) {
      auto special = ending(b, c);
      if (special && !*special)
        return 0;
    }
    int stand = evaluate(b, c);
    if (depth <= -14 || ply >= MaxPly - 1)
      return stand;
    int best = tactical ? stand : -Mate;
    if (tactical) {
      if (best >= beta) {
        return best;
      }
      alpha = max(alpha, stand);
    }
    bool prune = !pv && !check && !q && abs(beta) < Win && half < 90;
    bool heavy = b.getRookBitboard(c) || b.getQueenBitboard(c);
    if (prune && heavy && depth <= 3 && stand - 115 * depth >= beta)
      return stand;

    // Disable null moves in low material and in the entire synthetic subtree.
    if (prune && !nullBranch && depth >= 3 && stand >= beta && heavy &&
        popcount(pieces(b, c) & ~b.getPawnBitboard(c)) >= 3) {
      int ep = b.hasEnPassantSquare() ? b.getEnPassantSquare() : -1;
      b.clearEnPassantSquare();
      int v = -search(flip(c), depth - 3 - depth / 5, ply + 1, -beta, -beta + 1,
                      0, 0, true, extensions);
      if (ep >= 0)
        b.setEnPassantSquare(ep);
      if (aborted)
        return 0;
      if (v >= beta && v < Win)
        return v;
    }

    // Verify very low static scores with a capture search before giving up.
    if (prune && heavy && depth <= 2 && stand + 300 * depth < alpha) {
      int qscore =
          search(c, 0, ply, alpha, beta, half, ctx, nullBranch, extensions);
      if (aborted || qscore <= alpha)
        return qscore;
    }
    // Seed move ordering at deep PV nodes missing an entry.
    if (pv && !nullBranch && !hit.move && depth >= 6 && !check) {
      search(c, depth - 3, ply, alpha, beta, half, ctx, false, extensions);
      if (aborted)
        return 0;
      hit = shared.table.probe(key);
    }
    int scores[256];
    for (int i = 0; i < moves.n; i++)
      scores[i] = priority(c, moves.m[i], hit.move, ply);
    uint16_t winner = 0;
    int searched = 0;
    path.push_back(key);
    for (int i = 0; i < moves.n; ++i) {
      // Pick the next move lazily so cutoffs avoid sorting the tail.
      int j = int(max_element(scores + i, scores + moves.n) - scores);
      swap(scores[i], scores[j]);
      swap(moves.m[i], moves.m[j]);
      auto m = moves.m[i];
      bool quiet = !capture(b, m) && m.promotion == Piece::Empty;
      auto undo = b.makeMove(m);
      bool pawn = typeIndex(undo.mover) == 0;
      bool reset = pawn || undo.captured != Piece::Empty;
      bool gives = b.inCheck(flip(c));
      bool critical = gives || check || m.promotion != Piece::Empty ||
                      (pawn && (m.to < 16 || m.to >= 48));
      if (!critical && prune && heavy && quiet && searched > 0 && best > -Win &&
          depth <= 2 &&
          (stand + 140 * depth <= alpha || searched >= 6 + depth * 4)) {
        b.unmakeMove(m, undo);
        continue;
      }
      constexpr int victim[] = {0, 120, 325, 345, 535, 950, 20000};
      if (tactical && !critical && heavy &&
          stand + victim[1 + typeIndex(undo.captured)] + 230 < alpha &&
          alpha < Win) {
        b.unmakeMove(m, undo);
        continue;
      }
      auto child = [&](int d, int lo, int hi) {
        return -search(flip(c), d, ply + 1, -hi, -lo, reset ? 0 : half + 1,
                       reset ? 0 : appendKey(ctx, key), nullBranch, extensions);
      };
      int d = depth - 1;
      int score;
      if (!searched || q)
        score = child(d, alpha, beta);
      else {
        int reduce = quiet && !critical && depth >= 3 && searched >= 4 &&
                             scores[i] < 29000
                         ? 1 + (depth >= 6 && searched >= 9 && !pv)
                         : 0;
        score = child(d - reduce, alpha, alpha + 1);
        if (!aborted && reduce && score > alpha)
          score = child(d, alpha, alpha + 1);
        if (!aborted && score > alpha && score < beta)
          score = child(d, alpha, beta);
      }
      b.unmakeMove(m, undo);
      if (aborted)
        break;
      searched++;
      if (score > best) {
        best = score;
        winner = pack(m);
      }
      alpha = max(alpha, best);
      if (alpha >= beta) {
        if (quiet && !q) {
          auto &k = killers[ply];
          if (k[0] != pack(m)) {
            k[1] = k[0];
            k[0] = pack(m);
          }
          int &h = history[int(c)][m.from][m.to];
          h += min(depth * depth, 500) * (16000 - h) / 16000;
        }
        break;
      }
    }
    path.pop_back();
    if (!q && !aborted && !nullBranch)
      shared.table.save({key, tag, encode(best, ply), winner, uint8_t(depth),
                         shared.table.age,
                         best <= original ? Upper
                         : best >= beta   ? Lower
                                          : Exact});
    return best;
  }

  Result iterate(const Position &p, Options opt, List moves, int worker,
                 Clock::time_point start) {
    Result result;
    if (worker)
      rotate(moves.m, moves.m + worker % moves.n, moves.m + moves.n);
    result.move = moves.m[0];
    Result selected = result;
    const int limit = worker ? 0 : opt.lossLimit;
    vector<choice::ScoredMove> scores;
    int stable = 0;
    auto rootKey = repetitionKey(b, p.side);
    path.push_back(rootKey);
    for (int d = 1; d <= clamp(opt.depth, 1, 64); ++d) {
      auto began = Clock::now();
      // On a handicap turn, include every eligible alternative inside the
      // root window. Never sample bounds from failed probes or partial depths.
      int width = d >= 4 && !limit ? 35 : 2 * Mate;
      scores.clear();
      int best = -Mate, second = -Mate;
      Move chosen = *result.move;
      for (;;) {
        int lo = max(-Mate, result.score - width),
            hi = min(Mate, result.score + width);
        best = second = -Mate;
        for (auto m : moves) {
          auto undo = b.makeMove(m);
          bool reset =
              typeIndex(undo.mover) == 0 || undo.captured != Piece::Empty;
          int a = max(lo, best - max(65, limit + 1));
          auto child = [&](int upper) {
            return -search(flip(p.side), d - 1, 1, -upper, -a,
                           reset ? 0 : p.half + 1,
                           reset ? 0 : appendKey(context, rootKey));
          };
          int score = child(limit || best == -Mate ? hi : a + 1);
          if (!limit && !aborted && score > a && score < hi && best != -Mate)
            score = child(hi);
          b.unmakeMove(m, undo);
          if (aborted)
            return selected;
          if (limit && score > a)
            scores.push_back({m, score});
          if (score > best) {
            second = best;
            best = score;
            chosen = m;
          } else
            second = max(second, score);
          if (best == Mate - 1 || best >= hi)
            break;
        }
        if (best == Mate - 1 || (best > lo && best < hi))
          break;
        width = min(2 * Mate, width * 3);
      }
      int change = abs(best - result.score);
      stable = chosen == result.move && change <= 30 ? stable + 1 : 1;
      result.move = chosen;
      result.depth = d;
      result.score = best;
      const auto pick = choice::select({chosen, best}, limit, scores);
      selected = result;
      selected.move = pick.move;
      selected.score = pick.score;
      if (abs(best) >= Win)
        break;
      iter_swap(moves.m, find(moves.m, moves.m + moves.n, chosen));
      if (!worker && opt.time && d >= 4 && stable >= 3) {
        auto now = Clock::now();
        auto elapsed = now - start;
        bool clear = best - second >= 65;
        auto target = *opt.time / (clear ? 8 : 4);
        if ((clear && capture(b, chosen) && change < 15) || elapsed >= target ||
            now + 3 * (now - began) >= shared.deadline)
          break;
      }
    }
    return selected;
  }
};
} // namespace
Engine::Engine(int mb) { reset(mb); }
void Engine::reset(int mb) { table = make_shared<Table>(mb); }
Result Engine::think(const Position &p, Options opt,
                     const atomic_bool *cancel) {
  auto start = Clock::now();
  Shared shared{*table, cancel,
                opt.time ? start + *opt.time : Clock::time_point::max()};
  auto moves = generate(p.board, p.side);
  Result r;
  if (shared.cancelled())
    return r;
  if (!moves.n) {
    r.score = p.board.inCheck(p.side) ? -Mate : 0;
    return r;
  }
  auto key = repetitionKey(p.board, p.side);
  if (p.half >= 100 || count(p.prior.begin(), p.prior.end(), key) >= 2 ||
      p.board.insufficientMaterial())
    return r;
  r.move = moves.m[0];
  if (moves.n == 1 || shared.stopped())
    return r;
  if (opt.useBook && p.half < 80) {
    if (auto m = book(p);
        m && find(moves.begin(), moves.end(), *m) != moves.end()) {
      r.move = m;
      r.fromBook = true;
      return r;
    }
  }
  ++table->age;
  int threads = clamp(opt.threads, 1, 8);
  vector<jthread> helpers;
  for (int i = 1; i < threads; i++) {
    try {
      helpers.emplace_back(
          [&, i] { Worker(shared, p).iterate(p, opt, moves, i, start); });
    } catch (const system_error &) {
      break;
    }
  }
  r = Worker(shared, p).iterate(p, opt, moves, 0, start);
  shared.done = true;
  helpers.clear();
  if (shared.cancelled() && !opt.keepOnStop)
    return {};
  r.nodes = shared.nodes;
  r.hits = shared.hits;
  return r;
}
} // namespace v2
