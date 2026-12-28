// Tests for movegen::generatePseudoLegalMoves and movegen::generateLegalMoves.
//
// Both generators run independently on the same fixture. Every call is
// bracketed by a full board snapshot (all 64 squares plus every exposed
// bitboard) to prove that testing candidate moves does not change the caller's
// board. Move lists are compared as sorted (from, to, promotion) tuples with
// the expected moves written out by hand.
//
// Build and run all tests (from the project root, see the Makefile):
//   mingw32-make test

#include "../../namespaces/movegen.h"
#include "../test_support.h"

using namespace testsupport;

namespace {

using Generator = std::vector<Move> (*)(const Board &, Color);

// Runs one generator on the board and checks the move list and that the board
// is untouched by the call.
std::vector<Move> runGenerator(const std::string &name, Generator generate,
                               const Board &board, Color side,
                               const std::vector<MoveKey> &expected) {
  const Snapshot before = snapshot(board);
  const std::vector<Move> moves = generate(board, side);
  compareSnapshots(name + ": board changed by the call", before,
                   snapshot(board));
  compareMoves(name, moves, expected);
  return moves;
}

struct Result {
  std::vector<Move> pseudo, legal;
};

// Calls each generator independently on the original board.
Result checkFixture(const std::string &fixture, const Board &board, Color side,
                    const std::vector<MoveKey> &pseudo,
                    const std::vector<MoveKey> &legal) {
  Result r;
  r.pseudo = runGenerator(fixture + " pseudo-legal",
                          movegen::generatePseudoLegalMoves, board, side,
                          pseudo);
  r.legal = runGenerator(fixture + " legal", movegen::generateLegalMoves, board,
                         side, legal);
  return r;
}

// A. Starting position: every candidate is legal.
void testStartingPosition() {
  const Board board = Board::startingPosition();
  std::vector<MoveKey> want = fanOut(Square::B1, {Square::A3, Square::C3});
  append(want, fanOut(Square::G1, {Square::F3, Square::H3}));
  for (int file = 0; file < 8; file++) {
    want.push_back({8 + file, 16 + file, 0});
    want.push_back({8 + file, 24 + file, 0});
  }
  const Result r = checkFixture("A start", board, White, want, want);
  CHECK(r.pseudo.size() == 20, "A start: pseudo-legal should be 20 moves");
  CHECK(r.legal.size() == 20, "A start: legal should be 20 moves");

  const long long perftCounts[] = {1, 20, 400, 8902, 197281};
  for (int depth = 0; depth <= 4; ++depth) {
    const long long count = movegen::perft(board, White, depth);
    CHECK(count == perftCounts[depth],
          "starting position perft at depth " + std::to_string(depth) +
              ": expected " + std::to_string(perftCounts[depth]) +
              ", got " + std::to_string(count));
  }
}

// B. Pinned knight: every knight move uncovers the rook on the E file.
void testPinnedKnight() {
  const Board board = makeBoard({{WK, Square::E1},
                                 {WN, Square::E2},
                                 {BR, Square::E8},
                                 {BK, Square::A8}});
  const std::vector<MoveKey> kingMoves =
      fanOut(Square::E1, {Square::D1, Square::F1, Square::D2, Square::F2});
  std::vector<MoveKey> pseudo = kingMoves;
  append(pseudo, fanOut(Square::E2, {Square::C1, Square::C3, Square::D4,
                                     Square::F4, Square::G3, Square::G1}));
  const Result r = checkFixture("B pinned knight", board, White, pseudo,
                                kingMoves);
  CHECK(r.pseudo.size() == 10, "B pinned knight: pseudo-legal should be 10");
  CHECK(r.legal.size() == 4, "B pinned knight: legal should be 4");
}

// C. Already in check: a knight can block on E2, the king cannot step there.
void testCheckBlock() {
  const Board board = makeBoard({{WK, Square::E1},
                                 {WN, Square::G1},
                                 {BR, Square::E8},
                                 {BK, Square::A8}});
  std::vector<MoveKey> pseudo =
      fanOut(Square::E1,
             {Square::D1, Square::F1, Square::D2, Square::E2, Square::F2});
  append(pseudo, fanOut(Square::G1, {Square::E2, Square::F3, Square::H3}));
  std::vector<MoveKey> legal =
      fanOut(Square::E1, {Square::D1, Square::F1, Square::D2, Square::F2});
  legal.push_back(key(Square::G1, Square::E2));

  const Result r = checkFixture("C check block", board, White, pseudo, legal);
  CHECK(r.pseudo.size() == 8, "C check block: pseudo-legal should be 8");
  CHECK(r.legal.size() == 5, "C check block: legal should be 5");

  // The two moves to E2 individually.
  CHECK(contains(r.pseudo, key(Square::G1, Square::E2)) &&
            contains(r.pseudo, key(Square::E1, Square::E2)),
        "C check block: both moves to E2 should be pseudo-legal");
  CHECK(contains(r.legal, key(Square::G1, Square::E2)),
        "C check block: Ng1-e2 should be legal (blocks the check)");
  CHECK(!contains(r.legal, key(Square::E1, Square::E2)),
        "C check block: Ke1-e2 should be illegal (still attacked)");
}

// D. King capture: taking the pawn on B2 exposes the king to the B-file rook.
void testKingCapture() {
  const Board board = makeBoard({{WK, Square::A1},
                                 {BP, Square::B2},
                                 {BR, Square::B8},
                                 {BK, Square::H8}});
  const Result r = checkFixture(
      "D king capture", board, White,
      fanOut(Square::A1, {Square::A2, Square::B1, Square::B2}),
      fanOut(Square::A1, {Square::A2, Square::B1}));
  CHECK(r.pseudo.size() == 3, "D king capture: pseudo-legal should be 3");
  CHECK(r.legal.size() == 2, "D king capture: legal should be 2");
  CHECK(!contains(r.legal, key(Square::A1, Square::B2)),
        "D king capture: Kxb2 should be illegal");
  CHECK(contains(r.legal, key(Square::A1, Square::B1)),
        "D king capture: Kb1 should be legal (pawn blocks the rook)");
}

// E. All four promotion choices survive aggregation and legality filtering,
// including promotions that give check.
void testPromotionChoices() {
  const Board board = makeBoard({{WK, Square::A1},
                                 {WP, Square::E7},
                                 {BR, Square::D8},
                                 {BK, Square::H8}});
  std::vector<MoveKey> want =
      fanOut(Square::A1, {Square::A2, Square::B1, Square::B2});
  append(want, promotions(Square::E7, Square::E8, White));
  append(want, promotions(Square::E7, Square::D8, White));
  const Result r = checkFixture("E promotions", board, White, want, want);
  CHECK(r.pseudo.size() == 11, "E promotions: pseudo-legal should be 11");
  CHECK(r.legal.size() == 11, "E promotions: legal should be 11");
}

// F. Checkmate and stalemate: Black has pseudo-legal moves but no legal move.
void testCheckmateAndStalemate() {
  const std::vector<MoveKey> pseudo =
      fanOut(Square::H8, {Square::G7, Square::G8, Square::H7});

  const Board mate = makeBoard(
      {{BK, Square::H8}, {WQ, Square::G7}, {WK, Square::F6}});
  CHECK(mate.inCheck(Black), "F checkmate fixture: Black should be in check");
  const Result m = checkFixture("F checkmate", mate, Black, pseudo, {});
  CHECK(m.pseudo.size() == 3, "F checkmate: pseudo-legal should be 3");
  CHECK(m.legal.empty(), "F checkmate: legal should be empty");
  CHECK(movegen::perft(mate, Black, 0) == 1,
        "checkmate at the perft cutoff counts as one leaf");
  CHECK(movegen::perft(mate, Black, 1) == 0,
        "checkmate before the perft cutoff has no continuations");

  const Board stale = makeBoard(
      {{BK, Square::H8}, {WQ, Square::F7}, {WK, Square::G6}});
  CHECK(!stale.inCheck(Black),
        "F stalemate fixture: Black should not be in check");
  const Result s = checkFixture("F stalemate", stale, Black, pseudo, {});
  CHECK(s.pseudo.size() == 3, "F stalemate: pseudo-legal should be 3");
  CHECK(s.legal.empty(), "F stalemate: legal should be empty");
  CHECK(movegen::perft(stale, Black, 1) == 0,
        "stalemate before the perft cutoff has no continuations");
}

} // namespace

static void testCheckedMove() {
  Board board = Board::startingPosition();
  const Move e4{index(Square::E2), index(Square::E4)};
  CHECK(movegen::tryMakeLegalMove(board, White, e4), "accept opening double push");
  const auto before = snapshot(board);
  CHECK(!movegen::tryMakeLegalMove(board, Black, {-1, 64}), "reject invalid squares");
  CHECK(!movegen::tryMakeLegalMove(board, Black, {index(Square::G1), index(Square::F3)}),
        "reject opponent's move");
  compareSnapshots("rejected input", before, snapshot(board));
  CHECK(board.getEnPassantSquare() == index(Square::E3), "rejection preserves target");

  Board pinned = makeBoard({{WK, Square::E1}, {WN, Square::E2},
                            {BR, Square::E8}, {BK, Square::A8}});
  CHECK(!movegen::tryMakeLegalMove(pinned, White, {index(Square::E2), index(Square::F4)}),
        "reject a move exposing the king");

  Board promotion = makeBoard({{WK, Square::A1}, {WP, Square::E7}, {BK, Square::H8}});
  const Move advance{index(Square::E7), index(Square::E8)};
  CHECK(!movegen::tryMakeLegalMove(promotion, White, advance), "require promotion choice");
  CHECK(movegen::tryMakeLegalMove(promotion, White, {advance.from, advance.to, WN}),
        "accept underpromotion");
  CHECK(promotion.pieceAt(advance.to) == WN, "apply chosen promotion");
}

int main() {
  testCheckedMove();
  testStartingPosition();
  testPinnedKnight();
  testCheckBlock();
  testKingCapture();
  testPromotionChoices();
  testCheckmateAndStalemate();

  if (failures == 0) {
    std::cout << "All pseudo-legal and legal move generation tests passed.\n";
    return 0;
  }
  std::cerr << failures << " check(s) failed.\n";
  return 1;
}
