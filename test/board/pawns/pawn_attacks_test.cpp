// Unit tests for Board::pawnAttacks.
//
// Build and run all tests (from the project root, see the Makefile):
//   mingw32-make test

#include "../../../classes/board.h"
#include "../../../enums/color.h"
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

// Converts a Square to the int index that Board::pawnAttacks expects.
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

// One test case: a pawn of `color` on `from` should attack exactly `expected`.
struct Case {
  const char *name;
  Square from;
  Color color;
  std::initializer_list<Square> expected;
};

// Checks that a pawn of a given color on a given square attacks exactly the
// expected squares, and that the number of attacked squares matches.
void testCase(const Case &c) {
  const uint64_t actual = Board::pawnAttacks(index(c.from), c.color);
  const uint64_t expected = maskOf(c.expected);

  CHECK(actual == expected,
        std::string(c.name) + ": attacked squares differ from expected");
  CHECK(countBits(actual) == static_cast<int>(c.expected.size()),
        std::string(c.name) + ": wrong number of attacked squares");
}

// Center pawns of both colors (2 attacks, in opposite directions), pawns on the
// a-file and h-file (1 attack), pawns one step from promotion, and pawns on the
// far rank, which have nothing left to attack.
void testKnownPositions() {
  const std::vector<Case> cases = {
      {"E4 white", Square::E4, Color::White, {Square::D5, Square::F5}},
      {"E4 black", Square::E4, Color::Black, {Square::D3, Square::F3}},
      {"A4 white on a-file", Square::A4, Color::White, {Square::B5}},
      {"H4 black on h-file", Square::H4, Color::Black, {Square::G3}},
      {"A7 white one step from promotion",
       Square::A7,
       Color::White,
       {Square::B8}},
      {"H2 black one step from promotion",
       Square::H2,
       Color::Black,
       {Square::G1}},
      {"E8 white on last rank", Square::E8, Color::White, {}},
      {"E1 black on last rank", Square::E1, Color::Black, {}},
  };

  for (const Case &c : cases)
    testCase(c);
}

// Pawn attacks are reversible between colors: if a white pawn on X attacks Y,
// then a black pawn on Y attacks X. This also catches attacks that wrap around
// the edge of the board, since a wrapped attack would not have a matching
// reverse attack.
void testAttacksMirrorBetweenColors() {
  for (int from = 0; from < 64; from++) {
    const uint64_t whiteAttacks = Board::pawnAttacks(from, Color::White);
    for (int to = 0; to < 64; to++) {
      const bool forward = (whiteAttacks >> to) & 1;
      const bool backward = (Board::pawnAttacks(to, Color::Black) >> from) & 1;
      CHECK(forward == backward,
            "white and black attacks do not mirror between squares " +
                std::to_string(from) + " and " + std::to_string(to));
    }
  }
}

// A pawn never attacks its own square. On the far rank it attacks nothing, on
// the a-file or h-file it attacks 1 square, and everywhere else it attacks 2.
void testAttackCounts() {
  for (const Color color : {Color::White, Color::Black}) {
    const char *colorName = color == Color::White ? "white" : "black";
    const int farRank = color == Color::White ? 7 : 0;

    for (int square = 0; square < 64; square++) {
      const uint64_t attacks = Board::pawnAttacks(square, color);
      const int count = countBits(attacks);

      const int rank = square / 8;
      const int file = square % 8;
      const bool onFileEdge = file == 0 || file == 7;
      const int expectedCount = rank == farRank ? 0 : onFileEdge ? 1 : 2;

      CHECK(((attacks >> square) & 1) == 0,
            std::string(colorName) + " pawn on square " +
                std::to_string(square) + " attacks itself");
      CHECK(count == expectedCount,
            std::string(colorName) + " pawn on square " +
                std::to_string(square) + " has " + std::to_string(count) +
                " attacks, expected " + std::to_string(expectedCount));
    }
  }
}

} // namespace

int main() {
  testKnownPositions();
  testAttacksMirrorBetweenColors();
  testAttackCounts();

  if (failures == 0) {
    std::cout << "All pawnAttacks tests passed.\n";
    return 0;
  }
  std::cerr << failures << " check(s) failed.\n";
  return 1;
}
