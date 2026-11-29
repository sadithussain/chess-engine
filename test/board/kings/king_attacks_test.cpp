// Unit tests for Board::kingAttacks.
//
// Build and run all tests (from the project root, see the Makefile):
//   mingw32-make test

#include "../../../classes/board.h"
#include "../../../enums/square.h"
#include <initializer_list>
#include <iostream>
#include <string>
#include <vector>

namespace {

int failures = 0;

// Records a failed check without stopping, so one run reports every failure.
// This does not use assert() so the tests still run with -DNDEBUG.
#define CHECK(condition, message)                                              \
  do {                                                                         \
    if (!(condition)) {                                                        \
      failures++;                                                              \
      std::cerr << "FAIL: " << (message) << "\n";                              \
    }                                                                          \
  } while (0)

// Converts a Square to the int index that Board::kingAttacks expects.
int index(Square square) { return static_cast<int>(square); }

// Builds a bitboard with one bit set for each of the given squares.
uint64_t maskOf(std::initializer_list<Square> squares) {
  uint64_t mask = 0;
  for (Square square : squares)
    mask |= uint64_t(1) << index(square);
  return mask;
}

// Counts the set bits in a bitboard.
int countBits(uint64_t bitboard) {
  int count = 0;
  for (; bitboard != 0; bitboard &= bitboard - 1)
    count++;
  return count;
}

// One test case: a king on `from` should attack exactly `expected`.
struct Case {
  const char *name;
  Square from;
  std::initializer_list<Square> expected;
};

// Checks that a king on a given square attacks exactly the expected squares,
// and that the number of attacked squares matches.
void testCase(const Case &c) {
  const uint64_t actual = Board::kingAttacks(index(c.from));
  const uint64_t expected = maskOf(c.expected);

  CHECK(actual == expected,
        std::string(c.name) + ": attacked squares differ from expected");
  CHECK(countBits(actual) == static_cast<int>(c.expected.size()),
        std::string(c.name) + ": wrong number of attacked squares");
}

// A corner (3 attacks), a file edge (5), and the center (8).
void testKnownPositions() {
  const std::vector<Case> cases = {
      {"A1 corner", Square::A1, {Square::A2, Square::B1, Square::B2}},
      {"H4 edge",
       Square::H4,
       {Square::G3, Square::H3, Square::G4, Square::G5, Square::H5}},
      {"D4 center",
       Square::D4,
       {Square::C3, Square::D3, Square::E3, Square::C4, Square::E4, Square::C5,
        Square::D5, Square::E5}},
  };

  for (const Case &c : cases)
    testCase(c);
}

// A king move is reversible: if a king on X attacks Y, then a king on Y
// attacks X. This also catches moves that wrap around the edge of the board,
// since a wrapped move would not have a matching reverse move.
void testAttacksAreSymmetric() {
  for (int from = 0; from < 64; from++) {
    const uint64_t attacks = Board::kingAttacks(from);
    for (int to = 0; to < 64; to++) {
      const bool forward = (attacks >> to) & 1;
      const bool backward = (Board::kingAttacks(to) >> from) & 1;
      CHECK(forward == backward, "attacks not symmetric between squares " +
                                     std::to_string(from) + " and " +
                                     std::to_string(to));
    }
  }
}

// A king never attacks its own square, and attacks 3 squares from a corner, 5
// from an edge, and 8 from anywhere else. Summed over all 64 squares there are
// exactly 420 king moves: 4 * 3 + 24 * 5 + 36 * 8.
void testAttackCounts() {
  int total = 0;
  for (int square = 0; square < 64; square++) {
    const uint64_t attacks = Board::kingAttacks(square);
    const int count = countBits(attacks);

    const int rank = square / 8;
    const int file = square % 8;
    const bool onRankEdge = rank == 0 || rank == 7;
    const bool onFileEdge = file == 0 || file == 7;
    const int expectedCount =
        (onRankEdge && onFileEdge) ? 3 : (onRankEdge || onFileEdge) ? 5 : 8;

    CHECK(((attacks >> square) & 1) == 0,
          "square " + std::to_string(square) + " attacks itself");
    CHECK(count == expectedCount,
          "square " + std::to_string(square) + " has " + std::to_string(count) +
              " attacks, expected " + std::to_string(expectedCount));
    total += count;
  }
  CHECK(total == 420, "total attacks over all squares is " +
                          std::to_string(total) + ", expected 420");
}

} // namespace

int main() {
  testKnownPositions();
  testAttacksAreSymmetric();
  testAttackCounts();

  if (failures == 0) {
    std::cout << "All kingAttacks tests passed.\n";
    return 0;
  }
  std::cerr << failures << " check(s) failed.\n";
  return 1;
}
