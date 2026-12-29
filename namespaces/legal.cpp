#include "v2.h"
#include <cassert>
#include <cstdlib>
using namespace std;
namespace v2 {
uint64_t attackers(const Board &b, int s, Color c, uint64_t occ) {
  return occ & ((Board::pawnAttacks(s, flip(c)) & b.getPawnBitboard(c)) |
                (Board::knightAttacks(s) & b.getKnightBitboard(c)) |
                (Board::kingAttacks(s) & b.getKingBitboard(c)) |
                (Board::bishopAttacks(s, occ) &
                 (b.getBishopBitboard(c) | b.getQueenBitboard(c))) |
                (Board::rookAttacks(s, occ) &
                 (b.getRookBitboard(c) | b.getQueenBitboard(c))));
}

// Checks and absolute pins restrict legal destinations. King and en passant
// moves change slider visibility and need their own occupancy tests.
List generate(const Board &b, Color c, bool tactical) {
  List out;
  auto us = pieces(b, c), them = pieces(b, flip(c)), occ = us | them;
  Color enemy = flip(c);
  int king = countr_zero(b.getKingBitboard(c));
  auto check = attackers(b, king, enemy, occ);
  auto add = [&](int f, int t, Piece p = Piece::Empty) {
    assert(out.n < 256);
    out.m[out.n++] = {f, t, p};
  };
  uint64_t target = tactical ? them : ~us;
  auto steps = Board::kingAttacks(king) & target;
  while (steps) {
    int to = pop(steps);
    if (!attackers(b, to, enemy, occ & ~bit(king)))
      add(king, to);
  }
  if (popcount(check) > 1)
    return out;
  if (!tactical && !check && king == (c == Color::White ? 4 : 60)) {
    for (int d : {1, -1}) {
      if (!(d > 0 ? b.hasKingsideCastlingRight(c)
                  : b.hasQueensideCastlingRight(c)))
        continue;
      int rook = king + (d > 0 ? 3 : -4);
      if (!(b.getRookBitboard(c) & bit(rook)) ||
          (Board::between(king, rook) & occ))
        continue;
      if (!b.isSquareAttacked(king + d, enemy) &&
          !b.isSquareAttacked(king + 2 * d, enemy))
        add(king, king + 2 * d);
    }
  }
  uint64_t evasion =
      check ? (check | Board::between(king, countr_zero(check))) : ~0ULL;
  auto q = b.getQueenBitboard(enemy);
  auto sliders =
      (Board::bishopAttacks(king, them) & (q | b.getBishopBitboard(enemy))) |
      (Board::rookAttacks(king, them) & (q | b.getRookBitboard(enemy)));
  uint64_t pinned = 0, line[64];
  while (sliders) {
    int s = pop(sliders);
    auto path = Board::between(king, s), blockers = path & us;
    if (has_single_bit(blockers)) {
      pinned |= blockers;
      line[countr_zero(blockers)] = path | bit(s);
    }
  }
  auto rest = us & ~bit(king);
  while (rest) {
    int s = pop(rest);
    uint64_t allowed = evasion & ((pinned & bit(s)) ? line[s] : ~0ULL);
    uint64_t dest = 0;
    switch (typeIndex(b.pieceAt(s))) {
    case 0: {
      int d = c == Color::White ? 8 : -8;
      int to = s + d;
      if (!Board::validSquareIndex(to))
        continue;
      auto attacks = Board::pawnAttacks(s, c);
      dest = attacks & them;
      if (!(occ & bit(to)) && (!tactical || to < 8 || to >= 56)) {
        dest |= bit(to);
        if (Board::pawnStartingRank(s, c) && !(occ & bit(to + d)))
          dest |= bit(to + d);
      }
      if (b.hasEnPassantSquare() && (attacks & bit(b.getEnPassantSquare()))) {
        int ep = b.getEnPassantSquare();
        if ((b.getPawnBitboard(enemy) & bit(ep - d)) && !(occ & bit(ep)) &&
            !attackers(b, king, enemy, (occ ^ bit(s) ^ bit(ep - d)) | bit(ep)))
          add(s, ep);
      }
      dest &= allowed;
      while (dest) {
        int t = pop(dest);
        if (t < 8 || t >= 56)
          for (int kind : {5, 4, 3, 2})
            add(s, t, Piece(int(c) * 8 + kind));
        else
          add(s, t);
      }
      continue;
    }
    case 1:
      dest = Board::knightAttacks(s);
      break;
    case 2:
      dest = Board::bishopAttacks(s, occ);
      break;
    case 3:
      dest = Board::rookAttacks(s, occ);
      break;
    case 4:
      dest = Board::queenAttacks(s, occ);
      break;
    }
    dest &= allowed & target;
    while (dest)
      add(s, pop(dest));
  }
  return out;
}
uint64_t repetitionKey(const Board &b, Color c) {
  if (!b.hasEnPassantSquare())
    return b.key(c);
  int ep = b.getEnPassantSquare();
  if (Board::pawnAttacks(ep, flip(c)) & b.getPawnBitboard(c))
    for (auto m : generate(b, c, true))
      if (m.to == ep && typeIndex(b.pieceAt(m.from)) == 0)
        return b.key(c);
  Board tmp = b;
  tmp.clearEnPassantSquare();
  return tmp.key(c);
}
} // namespace v2
