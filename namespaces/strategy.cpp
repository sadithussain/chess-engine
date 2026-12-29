#include "v2.h"
#include <algorithm>
#include <cstdlib>
using namespace std;
namespace v2 {
namespace {
constexpr int value[] = {100, 320, 335, 500, 930, 20000};
int distance(int a, int b) {
  return max(abs(a / 8 - b / 8), abs(a % 8 - b % 8));
}
constexpr uint64_t fileA = 0x0101010101010101ULL;
uint64_t neighbors(int f) {
  return (f ? fileA << (f - 1) : 0) | (f < 7 ? fileA << (f + 1) : 0);
}
uint64_t front(int s, Color c) {
  return int(c) ? bit(s / 8 * 8) - 1 : ~(bit(s / 8 * 8 + 7) * 2 - 1);
}
struct Score {
  int mg = 0, eg = 0;
  void add(int m, int e) {
    mg += m;
    eg += e;
  }
};
struct Pawns {
  uint64_t own = 0, enemy = 0, passed = 0, attacks = 0;
  Score score;
  Color side{};
};
// Per-worker cache. Only pawn-dependent terms belong here.
const Pawns &structure(const Board &b, Color c) {
  thread_local array<Pawns, 4096> cache{};
  uint64_t us = b.getPawnBitboard(c), them = b.getPawnBitboard(flip(c));
  auto &p = cache[((us ^ rotl(them, 19) ^ uint64_t(int(c))) *
                   0x9e3779b97f4a7c15ULL) >>
                  52];
  if (p.own == us && p.enemy == them && p.side == c)
    return p;
  p = {us, them, 0, 0, {}, c};
  int islands = 0;
  bool prev = false;
  for (int f = 0; f < 8; f++) {
    auto file = fileA << f, adj = neighbors(f);
    uint64_t group = file & us;
    if (group && !prev)
      islands++;
    prev = bool(group);
    if (!group)
      continue;
    int doubled = popcount(group) - 1;
    p.score.add(-13 * doubled, -20 * doubled);
    while (group) {
      int s = pop(group), r = int(c) ? 7 - s / 8 : s / 8;
      auto attacks = Board::pawnAttacks(s, c);
      auto ahead = front(s, c);
      p.attacks |= attacks;
      bool protectedPawn = Board::pawnAttacks(s, flip(c)) & us;
      bool neighbor = us & adj & (255ULL << (s / 8 * 8));
      if (!(adj & us))
        p.score.add(-13, -12);
      else if (!(adj & us & ~ahead) && r < 7 &&
               (Board::pawnAttacks(s + (int(c) ? -8 : 8), c) & them))
        p.score.add(-9, -10);
      if (protectedPawn || neighbor)
        p.score.add(5 + r, 4 + r);
      if (!(ahead & ((file & us) | ((file | adj) & them)))) {
        p.passed |= bit(s);
        p.score.add(r * r, 3 * r * r);
        if (protectedPawn || neighbor)
          p.score.add(r, 4 * r);
      }
    }
  }
  p.score.add(-4 * islands, -5 * islands);
  return p;
}
Score sideScore(const Board &b, Color c, Color turn) {
  Color e = flip(c);
  const auto pawns = structure(b, c);
  const auto enemy = structure(b, e);
  Score score = pawns.score;
  auto us = pieces(b, c), them = pieces(b, e), occ = us | them;
  int k = countr_zero(b.getKingBitboard(c)),
      ek = countr_zero(b.getKingBitboard(e));
  int d = int(c) ? -8 : 8;
  auto zone = Board::kingAttacks(ek) | bit(ek);
  auto bishops = b.getBishopBitboard(c), rooks = b.getRookBitboard(c);
  score.add(6 * b.hasKingsideCastlingRight(c) +
                4 * b.hasQueensideCastlingRight(c),
            0);
  for (auto wing : {0x0707070707070707ULL, 0xe0e0e0e0e0e0e0e0ULL}) {
    if (popcount(pawns.own & wing) > popcount(enemy.own & wing))
      score.add(1, 9);
  }
  if (popcount(bishops) > 1)
    score.add(30, 48);
  auto shield = Board::pawnAttacks(k, c) | (int(c) ? bit(k) >> 8 : bit(k) << 8);
  score.add(12 * popcount(shield & pawns.own), 0);
  for (int f = max(0, k % 8 - 1); f <= min(7, k % 8 + 1); ++f) {
    if (!(pawns.own & (fileA << f)))
      score.add(-14, 0);
    auto storm = enemy.own & (fileA << f);
    while (storm)
      score.add(-5 * max(0, 5 - distance(k, pop(storm))), 0);
  }
  if (!(Board::kingAttacks(k) & ~us & ~enemy.attacks) &&
      (k / 8 == 0 || k / 8 == 7))
    score.add(-15, 0);
  auto passed = pawns.passed;
  while (passed) {
    int s = pop(passed), r = int(c) ? 7 - s / 8 : s / 8;
    int goal = (int(c) ? 0 : 56) + s % 8;
    auto path = front(s, c) & (fileA << (s % 8));
    if (occ & bit(s + d))
      score.add(-3 * r, -6 * r);
    score.add(0, 4 * (distance(ek, s + d) - distance(k, s + d)));
    if (!(them & ~(enemy.own | b.getKingBitboard(e))) && !(path & occ) &&
        distance(ek, goal) > min(5, 7 - r) + (turn != c))
      score.add(0, 160);
    if (Board::rookAttacks(s, occ) & rooks & front(s, e) & (fileA << (s % 8)))
      score.add(9, 24);
  }
  auto men = us & ~(pawns.own | b.getKingBitboard(c));
  int pressure = 0, count = 0;
  while (men) {
    int s = pop(men), t = typeIndex(b.pieceAt(s)),
        r = int(c) ? 7 - s / 8 : s / 8;
    auto file = fileA << (s % 8);
    uint64_t attacks;
    if (t == 1) {
      attacks = Board::knightAttacks(s);
      if (r >= 3 && r <= 5 && (pawns.attacks & bit(s)) &&
          !(front(s, c) & neighbors(s % 8) & enemy.own))
        score.add(27, 16);
      score.add(2 * (popcount(pawns.own | enemy.own) - 10), 0);
    } else if (t == 2) {
      attacks = Board::bishopAttacks(s, occ);
      constexpr uint64_t dark = 0xaa55aa55aa55aa55ULL;
      int blocked = popcount(pawns.own & ((bit(s) & dark) ? dark : ~dark));
      score.add(6 - 3 * blocked + (12 - popcount(pawns.own | enemy.own)),
                6 - 2 * blocked);
      if (popcount(attacks & 0x0000001818000000ULL) >= 2)
        score.add(10, 5);
    } else if (t == 3) {
      attacks = Board::rookAttacks(s, occ);
      if (!(file & pawns.own))
        score.add(file & enemy.own ? 12 : 23, 10);
      if (attacks & rooks)
        score.add(6, 8);
      if (attacks & rooks & file)
        score.add(5, 7);
    } else {
      attacks = Board::queenAttacks(s, occ);
      auto minors = b.getBishopBitboard(c) | b.getKnightBitboard(c);
      if (attacks & minors)
        score.add(4, 3);
      if (r >= 2 &&
          popcount(minors & (int(c) ? 0xff00000000000000ULL : 255ULL)) >= 2 &&
          attackers(b, s, e, occ))
        score.add(-18, 0);
    }
    int mobility = popcount(attacks & ~us & ~enemy.attacks);
    constexpr int weight[] = {0, 4, 4, 2, 1}, base[] = {0, 4, 6, 7, 11};
    int activity = (mobility - base[t]) * weight[t];
    score.add(activity, activity + mobility);
    if (!mobility)
      score.add(-19, -12);
    if (attacks & zone) {
      pressure += popcount(attacks & zone) + (t == 4 ? 4 : t == 3 ? 2 : 1);
      count++;
    }
    // Count available checks that cannot be taken immediately by an enemy pawn.
    auto checking = t == 1   ? Board::knightAttacks(ek)
                    : t == 2 ? Board::bishopAttacks(ek, occ)
                    : t == 3 ? Board::rookAttacks(ek, occ)
                             : Board::queenAttacks(ek, occ);
    if (attacks & checking & ~us & ~enemy.attacks & ~Board::kingAttacks(ek))
      pressure += 2;
    auto threats = attacks & them & ~enemy.own;
    if (popcount(threats) >= 2)
      score.add(16, 12);
    if (attacks & us & ~pawns.own)
      score.add(3, 3);
    if (enemy.attacks & bit(s))
      score.add(-21, -18);
    else if (attackers(b, s, e, occ) && !attackers(b, s, c, occ))
      score.add(-26, -28);
    if (t >= 2) {
      auto path = Board::between(s, ek);
      auto blockers = path & occ;
      if (has_single_bit(blockers) &&
          (t == 4 || (t == 2 ? abs(s % 8 - ek % 8) == abs(s / 8 - ek / 8)
                             : s % 8 == ek % 8 || s / 8 == ek / 8))) {
        if (blockers & them)
          score.add(15, 11);
        else
          score.add(8, 6);
      }
    }
  }
  score.add(min(160, pressure * min(5, count)), 0);
  if (them == b.getKingBitboard(e) &&
      us & ~(pawns.own | b.getKingBitboard(c))) {
    int edge = min({ek % 8, 7 - ek % 8, ek / 8, 7 - ek / 8});
    score.add(0, 100 - 20 * edge - 8 * distance(k, ek));
  }
  return score;
}
} // namespace
int evaluate(const Board &b, Color c) {
  if (b.insufficientMaterial())
    return 0;
  if (auto score = ending(b, c))
    return *score;
  int phase = 0;
  for (auto side : {Color::White, Color::Black})
    phase += popcount(b.getBishopBitboard(side) | b.getKnightBitboard(side)) +
             2 * popcount(b.getRookBitboard(side)) +
             4 * popcount(b.getQueenBitboard(side));
  phase = min(phase, 24);
  auto w = sideScore(b, Color::White, c), bl = sideScore(b, Color::Black, c);
  int score = ((b.staticScore(false) + w.mg - bl.mg) * phase +
               (b.staticScore(true) + w.eg - bl.eg) * (24 - phase)) /
              24;
  auto bishops =
      b.getBishopBitboard(Color::White) | b.getBishopBitboard(Color::Black);
  if (phase == 2 && popcount(bishops) == 2 &&
      popcount(bishops & 0xaa55aa55aa55aa55ULL) == 1 &&
      b.getBishopBitboard(Color::White) && b.getBishopBitboard(Color::Black))
    score = score * 2 / 3;
  return (int(c) ? -score : score) + 9;
}

// Least valuable attacker swap list. Recompute rays as blockers disappear.
// Used for ordering only: a pinned recapturer can make this estimate
// pessimistic.
int exchange(const Board &b, Move m) {
  Piece mover = b.pieceAt(m.from);
  int target = typeIndex(b.pieceAt(m.to)), kind = typeIndex(mover);
  int gain[33] = {target < 0 ? 0 : value[target]}, n = 0;
  Color side = flip(Color(colorIndex(mover)));
  auto occ = b.getOccupiedBitboard() & ~bit(m.from);
  if (target < 0 && kind == 0 && m.from % 8 != m.to % 8) {
    gain[0] = 100;
    occ &= ~bit(m.from / 8 * 8 + m.to % 8);
  }
  if (m.promotion != Piece::Empty) {
    kind = typeIndex(m.promotion);
    gain[0] += value[kind] - 100;
  }
  while (n < 31) {
    auto a = attackers(b, m.to, side, occ);
    if (!a)
      break;
    uint64_t least = 0;
    for (auto group : {b.getPawnBitboard(side), b.getKnightBitboard(side),
                       b.getBishopBitboard(side), b.getRookBitboard(side),
                       b.getQueenBitboard(side), b.getKingBitboard(side)})
      if ((least = group & a))
        break;
    int s = countr_zero(least);
    occ &= ~bit(s);
    int next = typeIndex(b.pieceAt(s));
    if (next == 5 && attackers(b, m.to, flip(side), occ))
      break;
    gain[n + 1] = value[kind] - gain[n];
    ++n;
    if (next == 0 && (m.to < 8 || m.to >= 56)) {
      gain[n] += 830;
      next = 4;
    }
    kind = next;
    side = flip(side);
  }
  while (n > 0) {
    gain[n - 1] = min(gain[n - 1], -gain[n]);
    --n;
  }
  return gain[0];
}
} // namespace v2
