// Unit tests for Board::inCheck.
//
// Build and run all tests (from the project root, see the Makefile):
//   mingw32-make test

#include "../../../classes/board.h"
#include "../../../enums/color.h"
#include "../../../enums/piece.h"
#include "../../../enums/square.h"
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

// Converts a Square to the int index that Board::putPiece expects.
int index(Square square) { return static_cast<int>(square); }

// A piece to place on the board.
struct Placement {
  Piece piece;
  Square square;
};

// Builds an otherwise empty board with the given pieces on it. inCheck() needs
// exactly one king per side, so every position below includes both kings.
Board boardWith(const std::vector<Placement> &placements) {
  Board board;
  for (const Placement &placement : placements)
    board.putPiece(placement.piece, index(placement.square));
  return board;
}

// One test case: in `board`, each side's check status should match the
// expected values.
struct Case {
  const char *name;
  Board board;
  bool whiteInCheck;
  bool blackInCheck;
};

// Asks about both kings and compares each answer with the expected one.
void testCase(const Case &c) {
  CHECK(c.board.inCheck(Color::White) == c.whiteInCheck,
        std::string(c.name) + ": white check status is wrong");
  CHECK(c.board.inCheck(Color::Black) == c.blackInCheck,
        std::string(c.name) + ": black check status is wrong");
}

// The starting position, a king on an open file, the same attack blocked by a
// pawn, and a knight check on the other side.
void testKnownPositions() {
  const std::vector<Case> cases = {
      {"starting position", Board::startingPosition(), false, false},
      {"black rook E8 checks white king E1 on an open file",
       boardWith({{Piece::WhiteKing, Square::E1},
                  {Piece::BlackKing, Square::A8},
                  {Piece::BlackRook, Square::E8}}),
       true,
       false},
      {"white pawn E2 blocks the rook, so white is not in check",
       boardWith({{Piece::WhiteKing, Square::E1},
                  {Piece::BlackKing, Square::A8},
                  {Piece::BlackRook, Square::E8},
                  {Piece::WhitePawn, Square::E2}}),
       false,
       false},
      {"white knight C6 checks black king B8",
       boardWith({{Piece::WhiteKing, Square::H1},
                  {Piece::BlackKing, Square::B8},
                  {Piece::WhiteKnight, Square::C6}}),
       false,
       true},
  };

  for (const Case &c : cases)
    testCase(c);
}

} // namespace

int main() {
  testKnownPositions();

  if (failures == 0) {
    std::cout << "All inCheck tests passed.\n";
    return 0;
  }
  std::cerr << failures << " check(s) failed.\n";
  return 1;
}
