// Unit tests for Board::bishopAttacks.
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

// Converts a Square to the int index that Board::bishopAttacks expects.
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

// One test case: a bishop on `from`, with `occupied` blockers, should attack
// exactly `expected`. The first occupied square on a diagonal is included.
struct Case {
  const char *name;
  Square from;
  std::initializer_list<Square> occupied;
  std::initializer_list<Square> expected;
};

// Checks that a bishop on a given square attacks exactly the expected squares,
// and that the number of attacked squares matches.
void testCase(const Case &c) {
  const uint64_t actual =
      Board::bishopAttacks(index(c.from), maskOf(c.occupied));
  const uint64_t expected = maskOf(c.expected);

  CHECK(actual == expected,
        std::string(c.name) + ": attacked squares differ from expected");
  CHECK(countBits(actual) == static_cast<int>(c.expected.size()),
        std::string(c.name) + ": wrong number of attacked squares");
}

// Open diagonals, a single blocker, two blockers on one ray, blockers on every
// ray, a bishop boxed in by its neighbors, and occupancy that is not on a ray.
void testKnownPositions() {
  const std::vector<Case> cases = {
      {"A1 open diagonal",
       Square::A1,
       {},
       {Square::B2, Square::C3, Square::D4, Square::E5, Square::F6, Square::G7,
        Square::H8}},
      {"H1 open diagonal",
       Square::H1,
       {},
       {Square::G2, Square::F3, Square::E4, Square::D5, Square::C6, Square::B7,
        Square::A8}},
      {"D4 all four diagonals open",
       Square::D4,
       {},
       {Square::E5, Square::F6, Square::G7, Square::H8, Square::C5, Square::B6,
        Square::A7, Square::E3, Square::F2, Square::G1, Square::C3, Square::B2,
        Square::A1}},
      {"C1 one diagonal blocked",
       Square::C1,
       {Square::E3},
       {Square::D2, Square::E3, Square::B2, Square::A3}},
      {"A1 two blockers on one diagonal",
       Square::A1,
       {Square::C3, Square::F6},
       {Square::B2, Square::C3}},
      {"D4 blockers on all four diagonals",
       Square::D4,
       {Square::F6, Square::C5, Square::F2, Square::B2},
       {Square::E5, Square::F6, Square::C5, Square::E3, Square::F2, Square::C3,
        Square::B2}},
      {"D4 immediately surrounded",
       Square::D4,
       {Square::E5, Square::C5, Square::E3, Square::C3},
       {Square::E5, Square::C5, Square::E3, Square::C3}},
      {"C1 occupied origin and an off-diagonal piece",
       Square::C1,
       {Square::C1, Square::C2, Square::E3},
       {Square::D2, Square::E3, Square::B2, Square::A3}},
  };

  for (const Case &c : cases)
    testCase(c);
}

} // namespace

int main() {
  testKnownPositions();

  if (failures == 0) {
    std::cout << "All bishopAttacks tests passed.\n";
    return 0;
  }
  std::cerr << failures << " check(s) failed.\n";
  return 1;
}
