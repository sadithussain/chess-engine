// Unit tests for the pseudo-legal move generators in namespaces/movegen.cpp
// (knight, bishop, rook, queen, king, pawn) and for movegen::appendPawnMove.
//
// Move lists are compared as sorted (from, to, promotion) tuples, so move
// order is irrelevant but missing, unexpected, and duplicate moves all fail.
// Expected squares are written out by hand so a bug in an attack function
// cannot also change the expected result.
//
// Build and run all tests (from the project root, see the Makefile):
//   mingw32-make test

#include "../../classes/board.h"
#include "../../enums/color.h"
#include "../../enums/piece.h"
#include "../../enums/square.h"
#include "../../namespaces/movegen.h"
#include "../../structs/move.h"
#include <algorithm>
#include <initializer_list>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <tuple>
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

using MoveKey = std::tuple<int, int, int>; // (from, to, promotion)

int index(Square square) { return static_cast<int>(square); }

MoveKey key(const Move &m) {
  return {m.from, m.to, static_cast<int>(m.promotion)};
}

MoveKey key(Square from, Square to, Piece promotion = Piece::Empty) {
  return {index(from), index(to), static_cast<int>(promotion)};
}

std::string squareName(int square) {
  if (square < 0 || square > 63)
    return "??";
  std::string name;
  name += static_cast<char>('a' + square % 8);
  name += static_cast<char>('1' + square / 8);
  return name;
}

std::string promotionName(int promotion) {
  switch (static_cast<Piece>(promotion)) {
  case Piece::Empty:
    return "";
  case Piece::WhiteQueen:
    return "=Q";
  case Piece::WhiteRook:
    return "=R";
  case Piece::WhiteBishop:
    return "=B";
  case Piece::WhiteKnight:
    return "=N";
  case Piece::BlackQueen:
    return "=q";
  case Piece::BlackRook:
    return "=r";
  case Piece::BlackBishop:
    return "=b";
  case Piece::BlackKnight:
    return "=n";
  default:
    return "=?" + std::to_string(promotion);
  }
}

std::string describe(const MoveKey &k) {
  return squareName(std::get<0>(k)) + "->" + squareName(std::get<1>(k)) +
         promotionName(std::get<2>(k));
}

// ----- Fixtures -----------------------------------------------------------

struct Placement {
  Piece piece;
  Square square;
};

// Builds an empty board and puts the listed pieces on it.
Board makeBoard(std::initializer_list<Placement> placements) {
  Board board;
  for (const Placement &p : placements)
    board.putPiece(p.piece, index(p.square));
  return board;
}

// Shorthand for the pieces used by the fixtures.
constexpr Piece WP = Piece::WhitePawn, WN = Piece::WhiteKnight,
                WB = Piece::WhiteBishop, WR = Piece::WhiteRook,
                WQ = Piece::WhiteQueen, WK = Piece::WhiteKing;
constexpr Piece BP = Piece::BlackPawn, BN = Piece::BlackKnight,
                BB = Piece::BlackBishop, BR = Piece::BlackRook,
                BQ = Piece::BlackQueen, BK = Piece::BlackKing;

constexpr Color White = Color::White;
constexpr Color Black = Color::Black;

// ----- Comparison ---------------------------------------------------------

// Compares the generated moves with the expected moves as multisets of
// (from, to, promotion) and reports every missing, unexpected, and duplicate
// move. Returns true when the lists match exactly.
bool compareMoves(const std::string &name, const std::vector<Move> &actual,
                  const std::vector<MoveKey> &expected) {
  std::vector<MoveKey> got;
  for (const Move &m : actual)
    got.push_back(key(m));
  std::sort(got.begin(), got.end());
  std::vector<MoveKey> want = expected;
  std::sort(want.begin(), want.end());

  std::map<MoveKey, int> gotCount, wantCount;
  for (const MoveKey &k : got)
    gotCount[k]++;
  for (const MoveKey &k : want)
    wantCount[k]++;

  std::vector<std::string> missing, unexpected, duplicate;
  for (const auto &[k, n] : wantCount) {
    const int have = gotCount.count(k) ? gotCount[k] : 0;
    if (have == 0)
      missing.push_back(describe(k));
  }
  for (const auto &[k, n] : gotCount) {
    if (n > 1)
      duplicate.push_back(describe(k) + " x" + std::to_string(n));
    if (!wantCount.count(k))
      unexpected.push_back(describe(k));
  }

  const bool ok = got == want;
  if (!ok) {
    failures++;
    std::ostringstream out;
    out << "FAIL: " << name << ": expected " << want.size() << " move(s), got "
        << got.size() << "\n";
    auto list = [&](const char *label, const std::vector<std::string> &v) {
      if (v.empty())
        return;
      out << "  " << label << ":";
      for (const std::string &s : v)
        out << " " << s;
      out << "\n";
    };
    list("missing", missing);
    list("unexpected", unexpected);
    list("duplicate", duplicate);
    std::cerr << out.str();
  }
  return ok;
}

// "from -> {a, b, c}" as separate ordinary moves.
std::vector<MoveKey> fanOut(Square from, std::initializer_list<Square> to) {
  std::vector<MoveKey> moves;
  for (Square t : to)
    moves.push_back(key(from, t));
  return moves;
}

// The four promotion moves from -> to for the given color.
std::vector<MoveKey> promotions(Square from, Square to, Color side) {
  const bool w = side == White;
  return {key(from, to, w ? WQ : BQ), key(from, to, w ? WR : BR),
          key(from, to, w ? WB : BB), key(from, to, w ? WN : BN)};
}

void append(std::vector<MoveKey> &dst, const std::vector<MoveKey> &src) {
  dst.insert(dst.end(), src.begin(), src.end());
}

// Every generated move that is not a promotion must say so explicitly.
void checkOrdinaryPromotionEmpty(const std::string &name,
                                 const std::vector<Move> &moves) {
  for (const Move &m : moves) {
    if (m.promotion != Piece::Empty) {
      failures++;
      std::cerr << "FAIL: " << name << ": ordinary move "
                << describe(key(m)) << " has a promotion piece\n";
    }
  }
}

// ----- Tests --------------------------------------------------------------

// 1. Standard starting position, all six generators, both colors.
void testStartingPosition() {
  const Board board = Board::startingPosition();

  // Knights.
  {
    std::vector<MoveKey> want = fanOut(Square::B1, {Square::A3, Square::C3});
    append(want, fanOut(Square::G1, {Square::F3, Square::H3}));
    compareMoves("start: white knights",
                 movegen::generateKnightMoves(board, White), want);
  }
  {
    std::vector<MoveKey> want = fanOut(Square::B8, {Square::A6, Square::C6});
    append(want, fanOut(Square::G8, {Square::F6, Square::H6}));
    compareMoves("start: black knights",
                 movegen::generateKnightMoves(board, Black), want);
  }

  // Pawns: 16 moves each, written out file by file.
  {
    std::vector<MoveKey> want;
    for (int file = 0; file < 8; file++) {
      const int from = 8 + file;
      want.push_back({from, 16 + file, 0});
      want.push_back({from, 24 + file, 0});
    }
    const auto moves = movegen::generatePawnMoves(board, White);
    compareMoves("start: white pawns", moves, want);
    CHECK(moves.size() == 16, "start: white pawns should produce 16 moves");
    checkOrdinaryPromotionEmpty("start: white pawns", moves);
  }
  {
    std::vector<MoveKey> want;
    for (int file = 0; file < 8; file++) {
      const int from = 48 + file;
      want.push_back({from, 40 + file, 0});
      want.push_back({from, 32 + file, 0});
    }
    const auto moves = movegen::generatePawnMoves(board, Black);
    compareMoves("start: black pawns", moves, want);
    CHECK(moves.size() == 16, "start: black pawns should produce 16 moves");
    checkOrdinaryPromotionEmpty("start: black pawns", moves);
  }

  // Bishops, rooks, queens, kings: boxed in by their own pieces.
  for (Color side : {White, Black}) {
    const std::string who = side == White ? "white" : "black";
    compareMoves("start: " + who + " bishops",
                 movegen::generateBishopMoves(board, side), {});
    compareMoves("start: " + who + " rooks",
                 movegen::generateRookMoves(board, side), {});
    compareMoves("start: " + who + " queens",
                 movegen::generateQueenMoves(board, side), {});
    compareMoves("start: " + who + " kings",
                 movegen::generateKingMoves(board, side), {});
  }
}

// 2. Knight: pinned piece still moves, captures, and friendly destination.
void testKnightPinnedCaptureFriendly() {
  const Board board = makeBoard({{WK, Square::E1},
                                 {WN, Square::E2},
                                 {WP, Square::C1},
                                 {BK, Square::A8},
                                 {BR, Square::E8},
                                 {BP, Square::G3}});
  const auto moves = movegen::generateKnightMoves(board, White);
  compareMoves(
      "knight: pinned, capture g3, friendly c1", moves,
      fanOut(Square::E2,
             {Square::C3, Square::D4, Square::F4, Square::G1, Square::G3}));
  checkOrdinaryPromotionEmpty("knight: pinned", moves);
}

// 3. Bishop: four diagonals, enemy blockers captured, friendly blockers not.
void testBishopDiagonals() {
  const Board board = makeBoard({{WB, Square::D4},
                                 {WP, Square::B2},
                                 {WP, Square::E5},
                                 {BP, Square::B6},
                                 {BP, Square::F2}});
  const auto moves = movegen::generateBishopMoves(board, White);
  compareMoves("bishop: four diagonals", moves,
               fanOut(Square::D4, {Square::C3, Square::C5, Square::B6,
                                   Square::E3, Square::F2}));
  checkOrdinaryPromotionEmpty("bishop: four diagonals", moves);
}

// 4. Rook: Black to move, all four rays blocked.
void testRookBlackFourRays() {
  const Board board = makeBoard({{BR, Square::D4},
                                 {BP, Square::D6},
                                 {BP, Square::B4},
                                 {WP, Square::D2},
                                 {WP, Square::F4}});
  const auto moves = movegen::generateRookMoves(board, Black);
  compareMoves("rook: black, four blocked rays", moves,
               fanOut(Square::D4, {Square::D5, Square::D3, Square::D2,
                                   Square::C4, Square::E4, Square::F4}));
  checkOrdinaryPromotionEmpty("rook: black", moves);
}

// 5. Queen: corner, straight and diagonal rays.
void testQueenCorner() {
  const Board board = makeBoard({{WQ, Square::A1},
                                 {WP, Square::A3},
                                 {BP, Square::C1},
                                 {BP, Square::C3}});
  const auto moves = movegen::generateQueenMoves(board, White);
  compareMoves(
      "queen: corner a1", moves,
      fanOut(Square::A1, {Square::A2, Square::B1, Square::C1, Square::B2,
                          Square::C3}));
  checkOrdinaryPromotionEmpty("queen: corner", moves);
}

// 6. King: friendly square, capture, and attacked destination.
void testKingFriendlyCaptureAttacked() {
  const Board board = makeBoard({{WK, Square::A1},
                                 {WP, Square::A2},
                                 {BK, Square::H8},
                                 {BR, Square::B8},
                                 {BP, Square::B2}});
  const auto moves = movegen::generateKingMoves(board, White);
  compareMoves("king: pseudo-legal capture on b2", moves,
               fanOut(Square::A1, {Square::B1, Square::B2}));
  checkOrdinaryPromotionEmpty("king", moves);
}

// 7. Pawn pushes and ordinary captures. Each case is a separate board.
void testPawnPushesAndCaptures() {
  {
    const Board board = makeBoard(
        {{WP, Square::E2}, {WN, Square::E3}, {BP, Square::D3}});
    const auto moves = movegen::generatePawnMoves(board, White);
    compareMoves("pawn: e2 blocked at e3, captures d3", moves,
                 fanOut(Square::E2, {Square::D3}));
    checkOrdinaryPromotionEmpty("pawn: e2 blocked", moves);
  }
  {
    const Board board = makeBoard({{WP, Square::E2}, {BN, Square::E4}});
    const auto moves = movegen::generatePawnMoves(board, White);
    compareMoves("pawn: e2 with e4 blocked", moves,
                 fanOut(Square::E2, {Square::E3}));
    checkOrdinaryPromotionEmpty("pawn: e2 e4 blocked", moves);
  }
  {
    const Board board = makeBoard(
        {{BP, Square::E7}, {WN, Square::E6}, {WP, Square::F6}});
    const auto moves = movegen::generatePawnMoves(board, Black);
    compareMoves("pawn: black e7 blocked, captures f6", moves,
                 fanOut(Square::E7, {Square::F6}));
    checkOrdinaryPromotionEmpty("pawn: black e7", moves);
  }
  {
    const Board board = makeBoard(
        {{WP, Square::E4}, {BP, Square::D5}, {WN, Square::F5}});
    const auto moves = movegen::generatePawnMoves(board, White);
    compareMoves("pawn: e4 single push and capture d5", moves,
                 fanOut(Square::E4, {Square::E5, Square::D5}));
    checkOrdinaryPromotionEmpty("pawn: e4", moves);
  }
  {
    const Board board = makeBoard({{BP, Square::A4},
                                   {WP, Square::B3},
                                   {WP, Square::H4}});
    const auto moves = movegen::generatePawnMoves(board, Black);
    compareMoves("pawn: black a4, no file wrap to h", moves,
                 fanOut(Square::A4, {Square::A3, Square::B3}));
    checkOrdinaryPromotionEmpty("pawn: black a4", moves);
  }
}

// 8. Pawn promotions for both colors.
void testPawnPromotions() {
  {
    const Board board = makeBoard({{WP, Square::E7}, {BR, Square::D8}});
    const auto moves = movegen::generatePawnMoves(board, White);
    std::vector<MoveKey> want = promotions(Square::E7, Square::E8, White);
    append(want, promotions(Square::E7, Square::D8, White));
    compareMoves("promotion: white e7 push and capture d8", moves, want);
    CHECK(moves.size() == 8, "promotion: white should produce 8 moves");
  }
  {
    const Board board = makeBoard({{BP, Square::B2}, {WR, Square::C1}});
    const auto moves = movegen::generatePawnMoves(board, Black);
    std::vector<MoveKey> want = promotions(Square::B2, Square::B1, Black);
    append(want, promotions(Square::B2, Square::C1, Black));
    compareMoves("promotion: black b2 push and capture c1", moves, want);
    CHECK(moves.size() == 8, "promotion: black should produce 8 moves");
  }
  {
    const Board board = makeBoard({{WP, Square::A7}, {WR, Square::A8}});
    compareMoves("promotion: a7 blocked by own rook a8",
                 movegen::generatePawnMoves(board, White), {});
  }
}

// 9. appendPawnMove keeps existing moves and adds ordinary or promotion moves.
void testAppendPawnMove() {
  {
    std::vector<Move> moves = {Move{index(Square::G1), index(Square::F3)}};
    movegen::appendPawnMove(moves, index(Square::E2), index(Square::E3), White);
    movegen::appendPawnMove(moves, index(Square::B2), index(Square::B1), Black);

    std::vector<MoveKey> want = {key(Square::G1, Square::F3),
                                 key(Square::E2, Square::E3)};
    append(want, promotions(Square::B2, Square::B1, Black));
    compareMoves("appendPawnMove: preserves existing moves", moves, want);
    CHECK(moves.size() == 6, "appendPawnMove: expected exactly 6 entries");
    // The first entry must still be the original knight move.
    CHECK(!moves.empty() && key(moves[0]) == key(Square::G1, Square::F3),
          "appendPawnMove: original move was not preserved at the front");
  }

  // The same append behavior seen through generatePawnMoves.
  {
    const Board board = makeBoard({{WP, Square::A3}, {WP, Square::E7}});
    std::vector<MoveKey> want = {key(Square::A3, Square::A4)};
    append(want, promotions(Square::E7, Square::E8, White));
    const auto moves = movegen::generatePawnMoves(board, White);
    compareMoves("generatePawnMoves: ordinary plus promotions", moves, want);
    CHECK(moves.size() == 5, "generatePawnMoves: expected exactly 5 moves");
  }
}

} // namespace

int main() {
  testStartingPosition();
  testKnightPinnedCaptureFriendly();
  testBishopDiagonals();
  testRookBlackFourRays();
  testQueenCorner();
  testKingFriendlyCaptureAttacked();
  testPawnPushesAndCaptures();
  testPawnPromotions();
  testAppendPawnMove();

  if (failures == 0) {
    std::cout << "All movegen tests passed.\n";
    return 0;
  }
  std::cerr << failures << " check(s) failed.\n";
  return 1;
}
