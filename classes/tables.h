#pragma once
#include <algorithm>
#include <bit>
#include <cstdint>
namespace tables {
using namespace std;
struct Geometry {
  uint64_t knights[64]{}, kings[64]{}, pawns[2][64]{}, rays[8][64]{},
      gaps[64][64]{};
  constexpr Geometry() {
    for (int s = 0; s < 64; s++) {
      for (int t = 0; t < 64; t++) {
        int dx = t % 8 - s % 8, dy = t / 8 - s / 8;
        auto bit = 1ULL << t;
        if (dx * dx + dy * dy == 5)
          knights[s] |= bit;
        if (s != t && dx * dx + dy * dy <= 2)
          kings[s] |= bit;
        if (dx * dx == 1 && dy * dy == 1)
          pawns[dy < 0][s] |= bit;
      }
      constexpr int x[] = {1, -1, 0, 0, 1, -1, 1, -1},
                    y[] = {0, 0, 1, -1, 1, 1, -1, -1};
      for (int d = 0; d < 8; d++) {
        for (int f = s % 8 + x[d], r = s / 8 + y[d];
             f >= 0 && f < 8 && r >= 0 && r < 8; f += x[d], r += y[d]) {
          int to = r * 8 + f;
          gaps[s][to] = rays[d][s];
          rays[d][s] |= 1ULL << to;
        }
      }
    }
  }
};
inline constexpr Geometry geo;
inline uint64_t slide(int s, uint64_t occ, int start) {
  uint64_t result = 0;
  for (int d = start; d < start + 4; d++) {
    auto ray = geo.rays[d][s], blocks = ray & occ;
    if (blocks) {
      int first = (d == 1 || d == 3 || d >= 6) ? 63 - countl_zero(blocks)
                                               : countr_zero(blocks);
      ray ^= geo.rays[d][first];
    }
    result |= ray;
  }
  return result;
}

// Deterministic Zobrist keys and separate middlegame/endgame placement tables.
struct Tables {
  uint64_t keys[1024]{};
  int value[2][16][64]{};
  constexpr Tables() {
    uint64_t seed = 0x97b315934e19af41ULL;
    for (auto &k : keys) {
      seed ^= seed << 13;
      seed ^= seed >> 7;
      seed ^= seed << 17;
      k = seed;
    }
    constexpr int material[2][6] = {{100, 320, 335, 500, 940, 0},
                                    {120, 305, 340, 530, 920, 0}};
    for (int eg = 0; eg < 2; eg++)
      for (int c = 0; c < 2; c++)
        for (int s = 0; s < 64; s++) {
          int f = s % 8, r = c ? 7 - s / 8 : s / 8;
          int center = min(f, 7 - f) + min(r, 7 - r);
          int pst[] = {
              r * (eg ? 7 : 3) + (f == 3 || f == 4 ? min(r, 3) * 6 : 0),
              11 * center - 36 - (r == 0 ? 10 : 0),
              5 * center - 15 - (r == 0 ? 9 : 0),
              (r == 6 ? 22 : 0) + center * 2,
              (eg ? 5 : 1) * center - (r > 1 && !eg ? 7 : 0),
              eg ? 11 * center
                 : ((r == 0 && (f == 6 || f == 2) ? 26 : 0) - min(r, 3) * 17)};
          for (int t = 0; t < 6; t++)
            value[eg][c * 8 + t + 1][s] =
                (c ? -1 : 1) * (material[eg][t] + pst[t]);
        }
  }
};
inline constexpr Tables dataTables;
} // namespace tables
