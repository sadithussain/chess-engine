// Unit tests for eval::evaluateMaterial.
//
// Material values: pawn 100, knight 320, bishop 330, rook 500, queen 900.
// The score is (own material - opponent material), so the two sides must
// always get opposite scores. Every case checks both colors.
//
// Build and run all tests (from the project root, see the Makefile):
//   mingw32-make test

#include "../../namespaces/eval.h"
#include "../test_support.h"

using namespace testsupport;

namespace {

// Checks the score for both colors on one board.
void checkBoth(const std::string &name, const Board &board, int white,
               int black) {
  const int gotWhite = eval::evaluateMaterial(board, White);
  const int gotBlack = eval::evaluateMaterial(board, Black);
  CHECK(gotWhite == white, name + " (white): expected " +
                               std::to_string(white) + ", got " +
                               std::to_string(gotWhite));
  CHECK(gotBlack == black, name + " (black): expected " +
                               std::to_string(black) + ", got " +
                               std::to_string(gotBlack));
}

void testStartingPosition() {
  checkBoth("starting position", Board::startingPosition(), 0, 0);
}

void testKingsOnly() {
  const Board board = makeBoard({{WK, Square::E1}, {BK, Square::E8}});
  checkBoth("kings only", board, 0, 0);
}

void testPawnCount() {
  const Board board = makeBoard({{WK, Square::E1},
                                 {BK, Square::E8},
                                 {WP, Square::A2},
                                 {WP, Square::B2},
                                 {WP, Square::C2},
                                 {BP, Square::H7}});
  checkBoth("pawn count", board, 200, -200);
}

void testBishopVsKnight() {
  const Board board = makeBoard({{WK, Square::E1},
                                 {BK, Square::E8},
                                 {WB, Square::C3},
                                 {BN, Square::F6}});
  checkBoth("bishop vs knight", board, 10, -10);
}

void testBlackAhead() {
  const Board board = makeBoard({{WK, Square::E1},
                                 {BK, Square::E8},
                                 {WB, Square::C3},
                                 {BR, Square::H6}});
  checkBoth("black ahead", board, -170, 170);
}

void testQueenVsTwoRooks() {
  const Board board = makeBoard({{WK, Square::E1},
                                 {BK, Square::E8},
                                 {WQ, Square::D4},
                                 {BR, Square::A8},
                                 {BR, Square::H7}});
  checkBoth("queen vs two rooks", board, -100, 100);
}

void testEqualMaterialDifferentPieces() {
  const Board board = makeBoard({{WK, Square::E1},
                                 {BK, Square::E8},
                                 {WR, Square::B3},
                                 {WP, Square::C2},
                                 {BP, Square::A7},
                                 {BP, Square::B7},
                                 {BP, Square::C7},
                                 {BP, Square::D7},
                                 {BP, Square::E7},
                                 {BP, Square::F7}});
  checkBoth("equal material, different pieces", board, 0, 0);
}

// White's own pieces are identical before and after the capture, so only a
// score that also counts the opponent's pieces can change.
void testCaptureChangesScore() {
  Board board = makeBoard({{WK, Square::B1},
                           {WR, Square::A2},
                           {BK, Square::H7},
                           {BR, Square::A7}});
  checkBoth("capture: before", board, 0, 0);

  board.makeMove(Move{index(Square::A2), index(Square::A7), Piece::Empty});

  CHECK(board.pieceAt(index(Square::A7)) == WR,
        "capture: white rook should be on a7");
  CHECK(board.getRookBitboard(Black) == 0,
        "capture: black should have no rooks left");
  checkBoth("capture: after", board, 500, -500);
}

} // namespace

int main() {
  testStartingPosition();
  testKingsOnly();
  testPawnCount();
  testBishopVsKnight();
  testBlackAhead();
  testQueenVsTwoRooks();
  testEqualMaterialDifferentPieces();
  testCaptureChangesScore();

  if (failures == 0) {
    std::cout << "All eval::evaluateMaterial tests passed.\n";
    return 0;
  }
  std::cerr << failures << " check(s) failed.\n";
  return 1;
}
