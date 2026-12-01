// Shared helpers for the test programs under test/. Every *_test.cpp is its own
// program (see the Makefile), so everything here is inline and each program
// gets its own copy of the failure counter.
//
// Move lists are compared as sorted (from, to, promotion) tuples, so move
// order is irrelevant but missing, unexpected, and duplicate moves all fail.

#ifndef TEST_SUPPORT_H
#define TEST_SUPPORT_H

#include "../classes/board.h"
#include "../enums/color.h"
#include "../enums/piece.h"
#include "../enums/square.h"
#include "../structs/move.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <initializer_list>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <tuple>
#include <vector>

namespace testsupport {

inline int failures = 0;

// Records a failed check without stopping, so one run reports every failure.
// This does not use assert() so the tests still run with -DNDEBUG.
#define CHECK(condition, message)                                              \
  do {                                                                         \
    if (!(condition)) {                                                        \
      testsupport::failures++;                                                 \
      std::cerr << "FAIL: " << (message) << "\n";                              \
    }                                                                          \
  } while (0)

using MoveKey = std::tuple<int, int, int>; // (from, to, promotion)

inline int index(Square square) { return static_cast<int>(square); }

inline uint64_t bit(Square square) { return uint64_t(1) << index(square); }

inline MoveKey key(const Move &m) {
  return {m.from, m.to, static_cast<int>(m.promotion)};
}

inline MoveKey key(Square from, Square to, Piece promotion = Piece::Empty) {
  return {index(from), index(to), static_cast<int>(promotion)};
}

inline std::string squareName(int square) {
  if (square < 0 || square > 63)
    return "??";
  std::string name;
  name += static_cast<char>('a' + square % 8);
  name += static_cast<char>('1' + square / 8);
  return name;
}

inline std::string pieceName(Piece piece) {
  switch (piece) {
  case Piece::Empty:
    return ".";
  case Piece::WhitePawn:
    return "P";
  case Piece::WhiteKnight:
    return "N";
  case Piece::WhiteBishop:
    return "B";
  case Piece::WhiteRook:
    return "R";
  case Piece::WhiteQueen:
    return "Q";
  case Piece::WhiteKing:
    return "K";
  case Piece::BlackPawn:
    return "p";
  case Piece::BlackKnight:
    return "n";
  case Piece::BlackBishop:
    return "b";
  case Piece::BlackRook:
    return "r";
  case Piece::BlackQueen:
    return "q";
  case Piece::BlackKing:
    return "k";
  }
  return "?" + std::to_string(static_cast<int>(piece));
}

inline std::string promotionName(int promotion) {
  const Piece piece = static_cast<Piece>(promotion);
  return piece == Piece::Empty ? "" : "=" + pieceName(piece);
}

inline std::string describe(const MoveKey &k) {
  return squareName(std::get<0>(k)) + "->" + squareName(std::get<1>(k)) +
         promotionName(std::get<2>(k));
}

// Lists the set bits of a bitboard as square names, e.g. "{a8 h1}".
inline std::string describeBits(uint64_t bitboard) {
  std::string out = "{";
  bool first = true;
  for (int square : Board::getOccupiedSquares(bitboard)) {
    if (!first)
      out += " ";
    out += squareName(square);
    first = false;
  }
  return out + "}";
}

// ----- Fixtures -----------------------------------------------------------

struct Placement {
  Piece piece;
  Square square;
};

// Builds an empty board and puts the listed pieces on it.
inline Board makeBoard(std::initializer_list<Placement> placements) {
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

// ----- Board snapshots ----------------------------------------------------

// Every value the Board exposes: all 64 squares and every bitboard getter.
struct Snapshot {
  std::array<Piece, 64> squares{};
  uint64_t white = 0, black = 0, occupied = 0;
  // Indexed pawn, knight, bishop, rook, queen, king.
  std::array<uint64_t, 6> whiteTypes{}, blackTypes{};

  bool operator==(const Snapshot &) const = default;
};

inline Snapshot snapshot(const Board &board) {
  Snapshot s;
  for (int square = 0; square < 64; square++)
    s.squares[square] = board.pieceAt(square);
  s.white = board.getWhiteBitboard();
  s.black = board.getBlackBitboard();
  s.occupied = board.getOccupiedBitboard();
  s.whiteTypes = {board.getPawnBitboard(White),   board.getKnightBitboard(White),
                  board.getBishopBitboard(White), board.getRookBitboard(White),
                  board.getQueenBitboard(White),  board.getKingBitboard(White)};
  s.blackTypes = {board.getPawnBitboard(Black),   board.getKnightBitboard(Black),
                  board.getBishopBitboard(Black), board.getRookBitboard(Black),
                  board.getQueenBitboard(Black),  board.getKingBitboard(Black)};
  return s;
}

// Reports every difference between two snapshots. Returns true if equal.
inline bool compareSnapshots(const std::string &name, const Snapshot &expected,
                             const Snapshot &actual) {
  bool ok = true;
  auto fail = [&](const std::string &what, const std::string &want,
                  const std::string &got) {
    ok = false;
    failures++;
    std::cerr << "FAIL: " << name << ": " << what << ": expected " << want
              << ", got " << got << "\n";
  };
  for (int square = 0; square < 64; square++) {
    if (expected.squares[square] != actual.squares[square])
      fail("pieceAt(" + squareName(square) + ")",
           pieceName(expected.squares[square]),
           pieceName(actual.squares[square]));
  }
  auto bitboard = [&](const std::string &what, uint64_t want, uint64_t got) {
    if (want != got)
      fail(what, describeBits(want), describeBits(got));
  };
  bitboard("white occupancy", expected.white, actual.white);
  bitboard("black occupancy", expected.black, actual.black);
  bitboard("total occupancy", expected.occupied, actual.occupied);
  static const char *const kinds[6] = {"pawn",  "knight", "bishop",
                                       "rook",  "queen",  "king"};
  for (int t = 0; t < 6; t++) {
    bitboard(std::string("white ") + kinds[t] + " bitboard",
             expected.whiteTypes[t], actual.whiteTypes[t]);
    bitboard(std::string("black ") + kinds[t] + " bitboard",
             expected.blackTypes[t], actual.blackTypes[t]);
  }
  return ok;
}

// ----- Move comparison ----------------------------------------------------

// Compares the generated moves with the expected moves as multisets of
// (from, to, promotion) and reports every missing, unexpected, and duplicate
// move. Returns true when the lists match exactly.
inline bool compareMoves(const std::string &name,
                         const std::vector<Move> &actual,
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
    if (!gotCount.count(k))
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
inline std::vector<MoveKey> fanOut(Square from,
                                   std::initializer_list<Square> to) {
  std::vector<MoveKey> moves;
  for (Square t : to)
    moves.push_back(key(from, t));
  return moves;
}

// The four promotion moves from -> to for the given color.
inline std::vector<MoveKey> promotions(Square from, Square to, Color side) {
  const bool w = side == White;
  return {key(from, to, w ? WQ : BQ), key(from, to, w ? WR : BR),
          key(from, to, w ? WB : BB), key(from, to, w ? WN : BN)};
}

inline void append(std::vector<MoveKey> &dst, const std::vector<MoveKey> &src) {
  dst.insert(dst.end(), src.begin(), src.end());
}

inline bool contains(const std::vector<Move> &moves, const MoveKey &k) {
  return std::any_of(moves.begin(), moves.end(),
                     [&](const Move &m) { return key(m) == k; });
}

} // namespace testsupport

#endif // TEST_SUPPORT_H
