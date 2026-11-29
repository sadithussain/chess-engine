// Unit tests for Board::isSquareAttacked.
//
// Build and run all tests (from the project root, see the Makefile):
//   mingw32-make test

#include "../../../classes/board.h"
#include "../../../enums/color.h"
#include "../../../enums/piece.h"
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

// Converts a Square to the int index that Board::isSquareAttacked expects.
int index(Square square) { return static_cast<int>(square); }

// A piece to place on the board before a query.
struct Placement {
  Piece piece;
  Square square;
};

// Builds an otherwise empty board with the given pieces on it.
Board boardWith(const std::vector<Placement> &placements) {
  Board board;
  for (const Placement &placement : placements)
    board.putPiece(placement.piece, index(placement.square));
  return board;
}

// One test case: with `pieces` on an empty board, asking whether `target` is
// attacked by `by` should return `expected`.
struct Case {
  const char *name;
  std::vector<Placement> pieces;
  Square target;
  Color by;
  bool expected;
};

// Places the pieces, runs the query, and compares it with the expected answer.
void testCase(const Case &c) {
  const Board board = boardWith(c.pieces);
  const bool actual = board.isSquareAttacked(index(c.target), c.by);

  CHECK(actual == c.expected,
        std::string(c.name) + ": expected " + (c.expected ? "true" : "false") +
            " but got " + (actual ? "true" : "false"));
}

// One case per piece type, plus the cases that are easy to get wrong: pawn
// direction, a color filter, a defended friendly piece, a blocked sliding ray,
// a queen on both ray types, and a king that must not attack its own square.
void testKnownPositions() {
  const std::vector<Case> cases = {
      // Pawns attack diagonally forward, and forward depends on color.
      {"black pawn D5 attacks E4",
       {{Piece::BlackPawn, Square::D5}},
       Square::E4,
       Color::Black,
       true},
      {"black pawn D5 does not attack E6 (reversed lookup would)",
       {{Piece::BlackPawn, Square::D5}},
       Square::E6,
       Color::Black,
       false},
      {"white pawn D5 attacks E6",
       {{Piece::WhitePawn, Square::D5}},
       Square::E6,
       Color::White,
       true},

      // A knight reaches its target, and only for its own color.
      {"white knight F3 attacks E5 for white",
       {{Piece::WhiteKnight, Square::F3}},
       Square::E5,
       Color::White,
       true},
      {"white knight F3 does not attack E5 for black",
       {{Piece::WhiteKnight, Square::F3}},
       Square::E5,
       Color::Black,
       false},

      // A bishop ray ends at the first piece, and that piece can be defended.
      {"white bishop C1 defends white pawn E3",
       {{Piece::WhiteBishop, Square::C1}, {Piece::WhitePawn, Square::E3}},
       Square::E3,
       Color::White,
       true},
      {"white pawn E3 attacks F4 although it blocks the bishop",
       {{Piece::WhiteBishop, Square::C1}, {Piece::WhitePawn, Square::E3}},
       Square::F4,
       Color::White,
       true},
      {"white rook E3 blocks the bishop and does not attack F4",
       {{Piece::WhiteBishop, Square::C1}, {Piece::WhiteRook, Square::E3}},
       Square::F4,
       Color::White,
       false},

      // A blocker of the opposite color stops a rook ray too.
      {"white pawn E2 blocks black rook E8 from E1",
       {{Piece::BlackRook, Square::E8}, {Piece::WhitePawn, Square::E2}},
       Square::E1,
       Color::Black,
       false},

      // A queen is recognized on both straight and diagonal rays.
      {"black queen D4 attacks D1 on a straight ray",
       {{Piece::BlackQueen, Square::D4}},
       Square::D1,
       Color::Black,
       true},
      {"black queen D4 attacks G7 on a diagonal ray",
       {{Piece::BlackQueen, Square::D4}},
       Square::G7,
       Color::Black,
       true},

      // A king attacks an adjacent square but not the square it stands on.
      {"white king H1 attacks G2",
       {{Piece::WhiteKing, Square::H1}},
       Square::G2,
       Color::White,
       true},
      {"white king H1 does not attack its own square",
       {{Piece::WhiteKing, Square::H1}},
       Square::H1,
       Color::White,
       false},
  };

  for (const Case &c : cases)
    testCase(c);
}

} // namespace

int main() {
  testKnownPositions();

  if (failures == 0) {
    std::cout << "All isSquareAttacked tests passed.\n";
    return 0;
  }
  std::cerr << failures << " check(s) failed.\n";
  return 1;
}
