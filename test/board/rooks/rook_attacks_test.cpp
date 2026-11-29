// Unit tests for Board::rookAttacks.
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

// Converts a Square to the int index that Board::rookAttacks expects.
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

// One test case: a rook on `from`, with `occupied` blockers, should attack
// exactly `expected`. The first occupied square on a ray is included.
struct Case {
  const char *name;
  Square from;
  std::initializer_list<Square> occupied;
  std::initializer_list<Square> expected;
};

// Checks that a rook on a given square attacks exactly the expected squares,
// and that the number of attacked squares matches.
void testCase(const Case &c) {
  const uint64_t actual = Board::rookAttacks(index(c.from), maskOf(c.occupied));
  const uint64_t expected = maskOf(c.expected);

  CHECK(actual == expected,
        std::string(c.name) + ": attacked squares differ from expected");
  CHECK(countBits(actual) == static_cast<int>(c.expected.size()),
        std::string(c.name) + ": wrong number of attacked squares");
}

// A rook in a corner on an empty board, blockers on every ray, and a rook
// boxed in by its neighbors. The last case also has the rook's own square in
// the occupancy, which must not affect the result.
void testKnownPositions() {
  const std::vector<Case> cases = {
      {"H1 corner, empty board",
       Square::H1,
       {},
       {Square::A1, Square::B1, Square::C1, Square::D1, Square::E1, Square::F1,
        Square::G1, Square::H2, Square::H3, Square::H4, Square::H5, Square::H6,
        Square::H7, Square::H8}},
      {"D4 blockers on all four rays",
       Square::D4,
       {Square::D6, Square::D8, Square::D2, Square::B4, Square::G4},
       {Square::D5, Square::D6, Square::D3, Square::D2, Square::C4, Square::B4,
        Square::E4, Square::F4, Square::G4}},
      {"D4 immediately surrounded, origin occupied",
       Square::D4,
       {Square::D4, Square::D5, Square::D3, Square::C4, Square::E4},
       {Square::D5, Square::D3, Square::C4, Square::E4}},
  };

  for (const Case &c : cases)
    testCase(c);
}

// On an empty board a rook attacks exactly 14 squares (7 on its rank and 7 on
// its file) from every square, and never attacks its own square.
void testEmptyBoardCounts() {
  for (int square = 0; square < 64; square++) {
    const uint64_t attacks = Board::rookAttacks(square, 0);

    CHECK(countBits(attacks) == 14,
          "square " + std::to_string(square) + " has " +
              std::to_string(countBits(attacks)) +
              " attacks on an empty board, expected 14");
    CHECK(((attacks >> square) & 1) == 0,
          "square " + std::to_string(square) + " attacks itself");
  }
}

} // namespace

int main() {
  testKnownPositions();
  testEmptyBoardCounts();

  if (failures == 0) {
    std::cout << "All rookAttacks tests passed.\n";
    return 0;
  }
  std::cerr << failures << " check(s) failed.\n";
  return 1;
}
