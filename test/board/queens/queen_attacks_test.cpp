// Unit tests for Board::queenAttacks.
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

// Converts a Square to the int index that Board::queenAttacks expects.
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

// One test case: a queen on `from`, with `occupied` blockers, should attack
// exactly `expected`. The first occupied square on a ray is included.
struct Case {
  const char *name;
  Square from;
  std::initializer_list<Square> occupied;
  std::initializer_list<Square> expected;
};

// Checks that a queen on a given square attacks exactly the expected squares,
// and that the number of attacked squares matches.
void testCase(const Case &c) {
  const uint64_t actual =
      Board::queenAttacks(index(c.from), maskOf(c.occupied));
  const uint64_t expected = maskOf(c.expected);

  CHECK(actual == expected,
        std::string(c.name) + ": attacked squares differ from expected");
  CHECK(countBits(actual) == static_cast<int>(c.expected.size()),
        std::string(c.name) + ": wrong number of attacked squares");
}

// A corner queen with blockers on a rank, a file, and a diagonal, and a center
// queen immediately surrounded on all eight sides.
void testKnownPositions() {
  const std::vector<Case> cases = {
      {"A1 corner, blockers on rank, file, and diagonal",
       Square::A1,
       {Square::D1, Square::A3, Square::C3},
       {Square::B1, Square::C1, Square::D1, Square::A2, Square::A3, Square::B2,
        Square::C3}},
      {"D4 immediately surrounded",
       Square::D4,
       {Square::D5, Square::D3, Square::C4, Square::E4, Square::C5, Square::E5,
        Square::C3, Square::E3},
       {Square::D5, Square::D3, Square::C4, Square::E4, Square::C5, Square::E5,
        Square::C3, Square::E3}},
  };

  for (const Case &c : cases)
    testCase(c);
}

// A queen on an empty board attacks 21 squares from a corner, 23 from B2, and
// 27 from the center, and never attacks its own square.
void testEmptyBoardCounts() {
  CHECK(countBits(Board::queenAttacks(index(Square::A1), 0)) == 21,
        "A1 should attack 21 squares on an empty board");
  CHECK(countBits(Board::queenAttacks(index(Square::B2), 0)) == 23,
        "B2 should attack 23 squares on an empty board");
  CHECK(countBits(Board::queenAttacks(index(Square::D4), 0)) == 27,
        "D4 should attack 27 squares on an empty board");

  for (int square = 0; square < 64; square++) {
    const uint64_t attacks = Board::queenAttacks(square, 0);
    CHECK(((attacks >> square) & 1) == 0,
          "square " + std::to_string(square) + " attacks itself");
  }
}

} // namespace

int main() {
  testKnownPositions();
  testEmptyBoardCounts();

  if (failures == 0) {
    std::cout << "All queenAttacks tests passed.\n";
    return 0;
  }
  std::cerr << failures << " check(s) failed.\n";
  return 1;
}
