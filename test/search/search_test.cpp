// Unit tests for search::findBestMove and both negamax searches.
//
// Positions list every piece on the board; castling is off and there is no
// en passant target (Board defaults). Ordinary moves use Piece::Empty for
// promotion. Material scores assume rook = 500 and queen = 900.
//
// Build and run all tests (from the project root, see the Makefile):
//   mingw32-make test

#include "../../namespaces/movegen.h"
#include "../../namespaces/search.h"
#include "../test_support.h"
#include <limits>
#include <optional>
#include <string>

using namespace testsupport;

namespace {

std::string describeMove(const Move &m) { return describe(key(m)); }

std::string describeOpt(const std::optional<Move> &m) {
  return m ? describeMove(*m) : "nullopt";
}

void checkScore(const std::string &name, int got, int want) {
  CHECK(got == want, name + ": expected " + std::to_string(want) + ", got " +
                         std::to_string(got));
}

void checkMove(const std::string &name, const std::optional<Move> &got,
               Square from, Square to) {
  const MoveKey want = key(from, to);
  CHECK(got.has_value() && key(*got) == want,
        name + ": expected " + describe(want) + ", got " + describeOpt(got));
}

// 1. Depth-zero perspective: static leaf scores flip with side.
void testDepthZeroPerspective() {
  const Board board =
      makeBoard({{WK, Square::A1}, {WR, Square::B1}, {BK, Square::H8}});

  checkScore("1 depth 0 white", search::negamax(board, White, 0, 0), 518);
  checkScore("1 depth 0 black", search::negamax(board, Black, 0, 0), -518);
}

// 2. Black is already checkmated; depth cutoff reports mate distance.
void testCheckmateAtDepthCutoff() {
  const Board board =
      makeBoard({{WK, Square::F6}, {WQ, Square::G7}, {BK, Square::H8}});

  checkScore("2 checkmate negamax", search::negamax(board, Black, 0, 3),
             -MATE_SCORE + 3);
  checkScore("2 checkmate alpha-beta",
             search::negamaxAlphaBeta(board, Black, 0, 3, -MATE_SCORE, MATE_SCORE),
             -MATE_SCORE + 3);

  const auto best = search::findBestMove(board, Black, 1);
  CHECK(!best.has_value(),
        "2 checkmate findBestMove: expected nullopt, got " + describeOpt(best));
}

// 3. Same geometry with the queen on g6: stalemate instead of mate.
void testStalemateAtDepthCutoff() {
  const Board board =
      makeBoard({{WK, Square::F6}, {WQ, Square::G6}, {BK, Square::H8}});

  checkScore("3 stalemate negamax", search::negamax(board, Black, 0, 3), 0);
  checkScore("3 stalemate alpha-beta",
             search::negamaxAlphaBeta(board, Black, 0, 3, -MATE_SCORE, MATE_SCORE),
             0);

  const auto best = search::findBestMove(board, Black, 1);
  CHECK(!best.has_value(),
        "3 stalemate findBestMove: expected nullopt, got " + describeOpt(best));
}

// 4. Mate in one: White finds a move that leaves Black with no legal replies.
void testMateInOne() {
  const Board board =
      makeBoard({{WK, Square::F6}, {WQ, Square::G6}, {BK, Square::H8}});

  const auto best = search::findBestMove(board, White, 1);
  CHECK(best.has_value(), "4 mate in one findBestMove: expected a move, got nullopt");

  if (best) {
    Board child = board;
    child.makeMove(*best);
    const auto replies = movegen::generateLegalMoves(child, Black);
    CHECK(child.inCheck(Black),
          "4 mate in one: after " + describeMove(*best) +
              ", Black should be in check");
    CHECK(replies.empty(),
          "4 mate in one: after " + describeMove(*best) +
              ", Black should have 0 legal moves, got " +
              std::to_string(replies.size()));
  }

  checkScore("4 mate in one negamax", search::negamax(board, White, 1, 0),
             MATE_SCORE - 1);
}

// 5. The playing search extends through recaptures. Plain negamax still
// provides the unextended depth-one comparison.
void testDepth1SeesRookCapture() {
  const Board board = makeBoard({{WK, Square::A1},
                                 {WQ, Square::D1},
                                 {BK, Square::E8},
                                 {BR, Square::D7}});

  const auto best = search::findBestMove(board, White, 1);
  CHECK(best && key(*best) != key(Square::D1, Square::D7),
        "depth one should avoid Qxd7+ Kxd7");
  CHECK(search::negamax(board, White, 1, 0) > 800,
        "plain depth one still sees a queen advantage");
}

// 6. Depth 2 sees ...Kxd7 and prefers any line that keeps the queen.
void testDepth2SeesRecapture() {
  const Board board = makeBoard({{WK, Square::A1},
                                 {WQ, Square::D1},
                                 {BK, Square::E8},
                                 {BR, Square::D7}});

  const auto best = search::findBestMove(board, White, 2);
  CHECK(best.has_value(), "6 depth 2 findBestMove: expected a move, got nullopt");
  CHECK(!(best && key(*best) == key(Square::D1, Square::D7)),
        "6 depth 2 findBestMove: expected a move other than d1->d7, got " +
            describeOpt(best));
  const int score = search::negamax(board, White, 2, 0);
  CHECK(score > 300 && score < 500, "queen vs rook advantage");

  Board child = board;
  child.makeMove(Move{index(Square::D1), index(Square::D7), Piece::Empty});
  checkScore("6 losing branch after Qxd7+",
             search::negamax(child, Black, 1, 1), 0);
}

// 7. Black at depth 1 takes the unprotected queen.
void testBlackChoosesWinningCapture() {
  const Board board = makeBoard({{BK, Square::H8},
                                 {BR, Square::D8},
                                 {WK, Square::A1},
                                 {WQ, Square::D2}});

  checkMove("7 black capture findBestMove",
            search::findBestMove(board, Black, 1), Square::D8, Square::D2);
  CHECK(search::negamax(board, Black, 1, 0) >= 500, "Black wins the queen");
}

void testTimeManagement() {
  using namespace std::chrono;
  const Board mate = makeBoard({{WK, Square::F6}, {WQ, Square::G6}, {BK, Square::H8}});
  auto start = steady_clock::now();
  checkMove("immediate mate", search::timedMove(mate, White, 10, 5s),
            Square::G6, Square::G7);
  CHECK(steady_clock::now() - start < 1s, "mate should not consume the clock");

  const Board forced = makeBoard({{WK, Square::A1}, {BK, Square::C2}, {BR, Square::H1}});
  start = steady_clock::now();
  checkMove("only legal move", search::timedMove(forced, White, 10, 5s),
            Square::A1, Square::A2);
  CHECK(steady_clock::now() - start < 1s, "forced reply is immediate");
  const Board winning = makeBoard({{WK, Square::A1}, {BK, Square::H8},
                                   {WR, Square::D1}, {BQ, Square::D7}});
  start = steady_clock::now();
  checkMove("stable queen capture", search::timedMove(winning, White, 10, 5s),
            Square::D1, Square::D7);
  CHECK(steady_clock::now() - start < 2s, "clear choice finishes early");

  std::atomic_bool cancel{true};
  CHECK(!search::timedMove(forced, White, 10, 5s, &cancel),
        "cancellation overrides a forced reply");
}

void testAlphaBetaWindows() {
  const Board board = makeBoard({{WK, Square::A1},
                                 {WQ, Square::D1},
                                 {BK, Square::E8},
                                 {BR, Square::D7}});
  const int exact = search::negamax(board, White, 2, 0);
  checkScore("alpha-beta full window",
             search::negamaxAlphaBeta(board, White, 2, 0,
                                      std::numeric_limits<int>::min(),
                                      std::numeric_limits<int>::max()),
             exact);
  checkScore("alpha-beta exact inside the window",
             search::negamaxAlphaBeta(board, White, 2, 0, exact - 1, exact + 1),
             exact);

  const int upper =
      search::negamaxAlphaBeta(board, White, 2, 0, exact + 1, exact + 2);
  CHECK(exact <= upper && upper <= exact + 1,
        "alpha-beta fail-low score bounds the exact score from above");

  const int lower =
      search::negamaxAlphaBeta(board, White, 2, 0, exact - 2, exact - 1);
  CHECK(exact - 1 <= lower && lower <= exact,
        "alpha-beta fail-high score bounds the exact score from below");
}

} // namespace

int main() {
  testDepthZeroPerspective();
  testCheckmateAtDepthCutoff();
  testStalemateAtDepthCutoff();
  testMateInOne();
  testDepth1SeesRookCapture();
  testDepth2SeesRecapture();
  testBlackChoosesWinningCapture();
  testTimeManagement();
  testAlphaBetaWindows();

  if (failures == 0) {
    std::cout << "All search tests passed.\n";
    return 0;
  }
  std::cerr << failures << " check(s) failed.\n";
  return 1;
}
