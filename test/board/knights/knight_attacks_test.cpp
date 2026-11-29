// Unit tests for Board::knightAttacks.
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

// Converts a Square to the int index that Board::knightAttacks expects.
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

// One test case: a knight on `from` should attack exactly `expected`.
struct Case {
  const char *name;
  Square from;
  std::initializer_list<Square> expected;
};

// Checks that a knight on a given square attacks exactly the expected squares,
// and that the number of attacked squares matches.
void testCase(const Case &c) {
  const uint64_t actual = Board::knightAttacks(index(c.from));
  const uint64_t expected = maskOf(c.expected);

  CHECK(actual == expected,
        std::string(c.name) + ": attacked squares differ from expected");
  CHECK(countBits(actual) == static_cast<int>(c.expected.size()),
        std::string(c.name) + ": wrong number of attacked squares");
}

// Corners (2 attacks), an edge (3), a file edge (4), and the center (8).
void testKnownPositions() {
  const std::vector<Case> cases = {
      {"A1 corner", Square::A1, {Square::C2, Square::B3}},
      {"H1 corner", Square::H1, {Square::F2, Square::G3}},
      {"A8 corner", Square::A8, {Square::B6, Square::C7}},
      {"H8 corner", Square::H8, {Square::G6, Square::F7}},
      {"B1 edge", Square::B1, {Square::D2, Square::A3, Square::C3}},
      {"A4 edge",
       Square::A4,
       {Square::B2, Square::C3, Square::C5, Square::B6}},
      {"D4 center",
       Square::D4,
       {Square::C2, Square::E2, Square::B3, Square::F3, Square::B5, Square::F5,
        Square::C6, Square::E6}},
  };

  for (const Case &c : cases)
    testCase(c);
}

// A knight move is reversible: if a knight on X attacks Y, then a knight on Y
// attacks X. This also catches moves that wrap around the edge of the board,
// since a wrapped move would not have a matching reverse move.
void testAttacksAreSymmetric() {
  for (int from = 0; from < 64; from++) {
    const uint64_t attacks = Board::knightAttacks(from);
    for (int to = 0; to < 64; to++) {
      const bool forward = (attacks >> to) & 1;
      const bool backward = (Board::knightAttacks(to) >> from) & 1;
      CHECK(forward == backward, "attacks not symmetric between squares " +
                                     std::to_string(from) + " and " +
                                     std::to_string(to));
    }
  }
}

// A knight never attacks its own square, and always attacks between 2 and 8
// squares. Summed over all 64 squares there are exactly 336 knight moves.
void testAttackCounts() {
  int total = 0;
  for (int square = 0; square < 64; square++) {
    const uint64_t attacks = Board::knightAttacks(square);
    const int count = countBits(attacks);

    CHECK(((attacks >> square) & 1) == 0,
          "square " + std::to_string(square) + " attacks itself");
    CHECK(count >= 2 && count <= 8,
          "square " + std::to_string(square) + " has " + std::to_string(count) +
              " attacks, expected 2 to 8");
    total += count;
  }
  CHECK(total == 336, "total attacks over all squares is " +
                          std::to_string(total) + ", expected 336");
}

} // namespace

int main() {
  testKnownPositions();
  testAttacksAreSymmetric();
  testAttackCounts();

  if (failures == 0) {
    std::cout << "All knightAttacks tests passed.\n";
    return 0;
  }
  std::cerr << failures << " check(s) failed.\n";
  return 1;
}
