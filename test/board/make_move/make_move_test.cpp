// Unit tests for Board::makeMove.
//
// Every case starts from a fresh board. The expected board is written out by
// hand as a list of occupied squares; the expected bitboards are derived from
// that list with a local switch (not Board::typeIndex), so a bug in the board's
// own indexing cannot also change the expectation. All 64 squares and every
// bitboard are compared, so any square that should be unchanged is checked too.
//
// Build and run all tests (from the project root, see the Makefile):
//   mingw32-make test

#include "../../test_support.h"
#include <bit>

using namespace testsupport;

namespace {

// Builds the expected snapshot for a board holding exactly these pieces.
Snapshot expectedSnapshot(const std::vector<Placement> &pieces) {
  Snapshot s;
  s.squares.fill(Piece::Empty);
  for (const Placement &p : pieces) {
    const int square = index(p.square);
    s.squares[square] = p.piece;
    const uint64_t b = uint64_t(1) << square;
    int kind = -1;
    bool isWhite = true;
    switch (p.piece) {
    case Piece::WhitePawn:   kind = 0; break;
    case Piece::WhiteKnight: kind = 1; break;
    case Piece::WhiteBishop: kind = 2; break;
    case Piece::WhiteRook:   kind = 3; break;
    case Piece::WhiteQueen:  kind = 4; break;
    case Piece::WhiteKing:   kind = 5; break;
    case Piece::BlackPawn:   kind = 0; isWhite = false; break;
    case Piece::BlackKnight: kind = 1; isWhite = false; break;
    case Piece::BlackBishop: kind = 2; isWhite = false; break;
    case Piece::BlackRook:   kind = 3; isWhite = false; break;
    case Piece::BlackQueen:  kind = 4; isWhite = false; break;
    case Piece::BlackKing:   kind = 5; isWhite = false; break;
    case Piece::Empty:       break;
    }
    if (kind < 0)
      continue;
    if (isWhite) {
      s.white |= b;
      s.whiteTypes[kind] |= b;
    } else {
      s.black |= b;
      s.blackTypes[kind] |= b;
    }
    s.occupied |= b;
  }
  return s;
}

Move makeMove(Square from, Square to, Piece promotion = Piece::Empty) {
  return Move{index(from), index(to), promotion};
}

// A. Quiet move from the starting position.
void testQuietMove() {
  Board board = Board::startingPosition();
  const Snapshot before = snapshot(board);
  CHECK(std::popcount(before.occupied) == 32,
        "quiet: starting position should hold 32 pieces");

  board.makeMove(makeMove(Square::G1, Square::F3));
  const Snapshot after = snapshot(board);

  // Expected: the starting position with the knight moved G1 -> F3.
  Snapshot expected = before;
  expected.squares[index(Square::G1)] = Piece::Empty;
  expected.squares[index(Square::F3)] = WN;
  expected.white = (before.white & ~bit(Square::G1)) | bit(Square::F3);
  expected.occupied = (before.occupied & ~bit(Square::G1)) | bit(Square::F3);
  expected.whiteTypes[1] =
      (before.whiteTypes[1] & ~bit(Square::G1)) | bit(Square::F3);
  compareSnapshots("makeMove A quiet G1->F3", expected, after);

  CHECK(board.pieceAt(index(Square::G1)) == Piece::Empty,
        "makeMove A: G1 should be empty");
  CHECK(board.pieceAt(index(Square::F3)) == WN,
        "makeMove A: F3 should hold WhiteKnight");
  CHECK(board.pieceAt(index(Square::B1)) == WN,
        "makeMove A: the other white knight should remain on B1");
  CHECK(board.getKnightBitboard(White) == (bit(Square::B1) | bit(Square::F3)),
        "makeMove A: white knights should be exactly B1 and F3");
  CHECK(std::popcount(board.getOccupiedBitboard()) == 32,
        "makeMove A: all 32 pieces should still be on the board");
}

// B. Capture between pieces of the same type (rook takes rook).
void testSameTypeCapture() {
  Board board = makeBoard({{WR, Square::A1}, {BR, Square::A8}});
  board.makeMove(makeMove(Square::A1, Square::A8));

  compareSnapshots("makeMove B rook captures rook",
                   expectedSnapshot({{WR, Square::A8}}), snapshot(board));

  CHECK(board.pieceAt(index(Square::A1)) == Piece::Empty,
        "makeMove B: A1 should be empty");
  CHECK(board.pieceAt(index(Square::A8)) == WR,
        "makeMove B: A8 should hold WhiteRook");
  const uint64_t allRooks = board.getRookBitboard(White) |
                            board.getRookBitboard(Black);
  CHECK(allRooks == bit(Square::A8),
        "makeMove B: combined rook bitboard should be exactly A8, got " +
            describeBits(allRooks));
  CHECK(board.getWhiteBitboard() == bit(Square::A8),
        "makeMove B: white occupancy should be exactly A8");
  CHECK(board.getBlackBitboard() == 0,
        "makeMove B: black occupancy should be empty");
}

// C. Quiet promotion for Black.
void testBlackQuietPromotion() {
  Board board = makeBoard({{BP, Square::B2}});
  board.makeMove(makeMove(Square::B2, Square::B1, BB));

  compareSnapshots("makeMove C black quiet promotion",
                   expectedSnapshot({{BB, Square::B1}}), snapshot(board));

  CHECK(board.pieceAt(index(Square::B2)) == Piece::Empty,
        "makeMove C: B2 should be empty");
  CHECK(board.pieceAt(index(Square::B1)) == BB,
        "makeMove C: B1 should hold BlackBishop");
  CHECK(board.getPawnBitboard(Black) == 0,
        "makeMove C: black pawn bitboard should be empty");
  CHECK(board.getBishopBitboard(Black) == bit(Square::B1),
        "makeMove C: black bishop bitboard should be exactly B1");
  CHECK(board.getOccupiedBitboard() == bit(Square::B1),
        "makeMove C: total occupancy should be exactly B1");
}

// D. Capture-promotion for White.
void testWhiteCapturePromotion() {
  Board board = makeBoard({{WP, Square::E7}, {BR, Square::D8}});
  board.makeMove(makeMove(Square::E7, Square::D8, WN));

  compareSnapshots("makeMove D white capture-promotion",
                   expectedSnapshot({{WN, Square::D8}}), snapshot(board));

  CHECK(board.pieceAt(index(Square::E7)) == Piece::Empty,
        "makeMove D: E7 should be empty");
  CHECK(board.pieceAt(index(Square::D8)) == WN,
        "makeMove D: D8 should hold WhiteKnight");
  CHECK(board.getPawnBitboard(White) == 0 && board.getPawnBitboard(Black) == 0,
        "makeMove D: pawn bitboards should be empty");
  CHECK(board.getRookBitboard(White) == 0 && board.getRookBitboard(Black) == 0,
        "makeMove D: rook bitboards should be empty");
  CHECK(board.getKnightBitboard(White) == bit(Square::D8),
        "makeMove D: white knight bitboard should be exactly D8");
  CHECK(board.getBlackBitboard() == 0,
        "makeMove D: black occupancy should be empty");
}

void testEnPassant() {
  Board board = makeBoard({{WP, Square::E5}, {BP, Square::D7}});
  board.makeMove(makeMove(Square::D7, Square::D5));
  CHECK(board.getEnPassantSquare() == index(Square::D6), "black double push target");
  board.makeMove(makeMove(Square::E5, Square::D6));
  compareSnapshots("white en passant", expectedSnapshot({{WP, Square::D6}}), snapshot(board));
  CHECK(!board.hasEnPassantSquare(), "capture expires target");

  board = makeBoard({{BP, Square::E4}, {WP, Square::D2}});
  board.makeMove(makeMove(Square::D2, Square::D4));
  CHECK(board.getEnPassantSquare() == index(Square::D3), "white double push target");
  Board declined = board;
  declined.makeMove(makeMove(Square::E4, Square::E3));
  CHECK(!declined.hasEnPassantSquare(), "declining expires target");
  board.makeMove(makeMove(Square::E4, Square::D3));
  compareSnapshots("black en passant", expectedSnapshot({{BP, Square::D3}}), snapshot(board));
}

void testCastling() {
  Board board = Board::startingPosition();
  for (Color side : {White, Black}) {
    CHECK(board.hasKingsideCastlingRight(side) && board.hasQueensideCastlingRight(side),
          "starting position grants both rights");
  }
  board.makeMove(makeMove(Square::E2, Square::E4));
  board.makeMove(makeMove(Square::D7, Square::D5));
  board.makeMove(makeMove(Square::G1, Square::F3));
  board.makeMove(makeMove(Square::B8, Square::C6));
  board.makeMove(makeMove(Square::F1, Square::E2));
  board.makeMove(makeMove(Square::C8, Square::F5));
  board.makeMove(makeMove(Square::E1, Square::G1));
  CHECK(board.pieceAt(index(Square::G1)) == WK && board.pieceAt(index(Square::F1)) == WR &&
        board.pieceAt(index(Square::H1)) == Piece::Empty, "white kingside castle");
  CHECK(!board.hasKingsideCastlingRight(White) && !board.hasQueensideCastlingRight(White),
        "white king move clears both rights");
  board.makeMove(makeMove(Square::D8, Square::D7));
  board.makeMove(makeMove(Square::A2, Square::A3));
  board.makeMove(makeMove(Square::E8, Square::C8));
  CHECK(board.pieceAt(index(Square::C8)) == BK && board.pieceAt(index(Square::D8)) == BR &&
        board.pieceAt(index(Square::A8)) == Piece::Empty, "black queenside castle");
}

} // namespace

int main() {
  testQuietMove();
  testSameTypeCapture();
  testBlackQuietPromotion();
  testWhiteCapturePromotion();
  testEnPassant();
  testCastling();

  if (failures == 0) {
    std::cout << "All Board::makeMove tests passed.\n";
    return 0;
  }
  std::cerr << failures << " check(s) failed.\n";
  return 1;
}
