#include "v2.h"
#include <array>
using namespace std;
namespace v2 {
namespace {
// Normalize the pawn to White. Each bit represents a defending king square.
// Solve one pawn square at a time, from promotion backwards. A position is
// won if the attacker has a winning successor or all legal defenses lose.
// Cycles outside the winning set are draws.
uint64_t adjacent(uint64_t squares) {
  constexpr uint64_t a = 0x0101010101010101ULL;
  auto horizontal = ((squares & ~a) >> 1) | ((squares & ~(a << 7)) << 1);
  auto row = squares | horizontal;
  return horizontal | (row << 8) | (row >> 8);
}
struct PawnEndings {
  uint64_t won[48][64][2]{};
  PawnEndings() {
    for (int pawn = 55; pawn >= 8; --pawn) {
      auto &table = won[pawn - 8];
      const auto attacks = Board::pawnAttacks(pawn, Color::White);
      bool changed;
      do {
        changed = false;
        for (int king = 0; king < 64; king++) {
          if (king == pawn)
            continue;
          auto safe = ~(Board::kingAttacks(king) | bit(king));
          auto kings = Board::kingAttacks(king) & ~bit(pawn);
          uint64_t white = 0;
          while (kings) {
            int to = pop(kings);
            white |= table[to][1];
          }
          int to = pawn + 8;
          if (to != king) {
            if (to >= 56) {
              // Q or R wins unless immediately capturable or stalemating.
              for (int defender = 0; defender < 64; defender++) {
                if (defender == to || !(safe & bit(defender)))
                  continue;
                if ((Board::kingAttacks(defender) & bit(to)) &&
                    (safe & bit(to)))
                  continue;
                auto occ = bit(to) | bit(king);
                for (auto controls : {Board::queenAttacks(to, occ),
                                      Board::rookAttacks(to, occ)}) {
                  if ((controls & bit(defender)) ||
                      (Board::kingAttacks(defender) & safe & ~controls &
                       ~bit(to)))
                    white |= bit(defender);
                }
              }
            } else {
              white |= won[to - 8][king][1];
              if (pawn < 16 && king != to + 8)
                white |= won[to][king][1] & ~bit(to);
            }
          }
          white &= safe & ~bit(pawn) & ~attacks;
          if (white != table[king][0]) {
            table[king][0] = white;
            changed = true;
          }
          // A legal defense can capture the pawn or enter another draw.
          // Exclude stalemate, but include checkmate in the winning set.
          auto legal = safe & ~attacks;
          auto black = safe & ~bit(pawn) & ~adjacent(legal & ~white) &
                       (attacks | adjacent(legal));
          if (black != table[king][1]) {
            table[king][1] = black;
            changed = true;
          }
        }
      } while (changed);
    }
  }
};
} // namespace
optional<int> ending(const Board &b, Color side) {
  if (popcount(b.getOccupiedBitboard()) > 4)
    return nullopt;
  for (auto c : {Color::White, Color::Black}) {
    auto pawns = b.getPawnBitboard(c);
    if (!has_single_bit(pawns) ||
        pieces(b, flip(c)) != b.getKingBitboard(flip(c)))
      continue;
    int mirror = int(c) ? 56 : 0;
    int pawn = countr_zero(pawns) ^ mirror;
    if (pawn < 8 || pawn >= 56)
      continue;
    int king = countr_zero(b.getKingBitboard(c)) ^ mirror;
    int defender = countr_zero(b.getKingBitboard(flip(c))) ^ mirror;
    if (popcount(pieces(b, c)) == 2) {
      static const PawnEndings endings;
      if (!(endings.won[pawn - 8][king][side != c] & bit(defender)))
        return 0;
      return (side == c ? 1 : -1) * (800 + pawn / 8 * 35);
    }
    if (auto bishops = b.getBishopBitboard(c);
        bishops && (pawn % 8 == 0 || pawn % 8 == 7)) {
      int corner = 56 + pawn % 8, bishop = countr_zero(bishops) ^ mirror;
      if (defender == corner &&
          ((bishop % 8 + bishop / 8 + corner % 8 + 7) % 2))
        return 0;
    }
  }
  return nullopt;
}
} // namespace v2
