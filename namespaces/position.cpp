#include "v2.h"
#include <algorithm>
#include <random>
#include <sstream>
using namespace std;
namespace v2 {
static const string symbols = ".PNBRQK..pnbrqk";
static string name(int sq) { return {char('a' + sq % 8), char('1' + sq / 8)}; }
string coord(Move m) {
  string s = name(m.from) + name(m.to);
  if (m.promotion != Piece::Empty)
    s += symbols[9 + typeIndex(m.promotion)];
  return s;
}
optional<Move> parseMove(const Position &p, const string &text) {
  for (auto m : generate(p.board, p.side))
    if (coord(m) == text)
      return m;
  return nullopt;
}
void Position::play(Move m) {
  prior.push_back(repetitionKey(board, side));
  auto u = board.makeMove(m);
  half = (typeIndex(u.mover) == 0 || u.captured != Piece::Empty) ? 0 : half + 1;
  if (!half)
    prior.clear();
  full += int(side);
  side = flip(side);
}
optional<Position> parseFen(const string &s) {
  istringstream in(s);
  Position p;
  string layout, turn, rights, ep, extra;
  if (!(in >> layout >> turn >> rights >> ep >> p.half >> p.full) ||
      in >> extra || p.half < 0 || p.full < 1 || p.half > 1000000 ||
      p.full > 1000000 || (turn != "w" && turn != "b"))
    return nullopt;
  p.side = turn == "w" ? Color::White : Color::Black;
  Board b;
  int r = 7, f = 0;
  for (char ch : layout) {
    if (ch == '/') {
      if (f != 8 || !r)
        return nullopt;
      r--;
      f = 0;
      continue;
    }
    if (ch >= '1' && ch <= '8') {
      f += ch - '0';
      if (f > 8)
        return nullopt;
      continue;
    }
    auto k = symbols.find(ch);
    if (f >= 8 || ch == '.' || k == string::npos ||
        ((r == 0 || r == 7) && typeIndex(Piece(k)) == 0))
      return nullopt;
    b.putPiece(Piece(k), 8 * r + f++);
  }
  if (r || f != 8 ||
      (rights != "-" && rights.find_first_not_of("KQkq") != string::npos))
    return nullopt;
  for (Color c : {Color::White, Color::Black}) {
    if (popcount(b.getKingBitboard(c)) != 1 || popcount(pieces(b, c)) > 16 ||
        popcount(b.getPawnBitboard(c)) > 8)
      return nullopt;
    bool w = c == Color::White;
    bool ks = rights.find(w ? 'K' : 'k') != string::npos,
         qs = rights.find(w ? 'Q' : 'q') != string::npos;
    int home = w ? 4 : 60;
    if (((ks || qs) && !(b.getKingBitboard(c) & bit(home))) ||
        (ks && !(b.getRookBitboard(c) & bit(home + 3))) ||
        (qs && !(b.getRookBitboard(c) & bit(home - 4))))
      return nullopt;
    b.setRights(c, {ks, qs});
  }
  if (b.inCheck(flip(p.side)))
    return nullopt;
  if (ep != "-") {
    bool w = p.side == Color::White;
    if (ep.size() != 2 || ep[0] < 'a' || ep[0] > 'h' ||
        ep[1] != (w ? '6' : '3'))
      return nullopt;
    int sq = (ep[1] - '1') * 8 + ep[0] - 'a';
    if (b.pieceAt(sq) != Piece::Empty ||
        !(b.getPawnBitboard(flip(p.side)) & bit(sq + (w ? -8 : 8))))
      return nullopt;
    b.setEnPassantSquare(sq);
  }
  p.board = b;
  return p;
}
string fen(const Position &p) {
  auto &b = p.board;
  string s, rights;
  for (int r = 7; r >= 0; r--) {
    int empty = 0;
    for (int f = 0; f < 8; f++) {
      auto piece = b.pieceAt(r * 8 + f);
      if (piece == Piece::Empty) {
        ++empty;
        continue;
      }
      if (empty)
        s += char('0' + empty);
      empty = 0;
      s += symbols[int(piece)];
    }
    if (empty)
      s += char('0' + empty);
    if (r)
      s += '/';
  }
  for (auto c : {Color::White, Color::Black}) {
    if (b.hasKingsideCastlingRight(c))
      rights += int(c) ? 'k' : 'K';
    if (b.hasQueensideCastlingRight(c))
      rights += int(c) ? 'q' : 'Q';
  }
  return s + (int(p.side) ? " b " : " w ") + (rights.empty() ? "-" : rights) +
         " " + (b.hasEnPassantSquare() ? name(b.getEnPassantSquare()) : "-") +
         " " + to_string(p.half) + " " + to_string(p.full);
}

// Repeated moves in these hand-written lines give common continuations more
// weight.
optional<Move> book(const Position &p) {
  if (p.full > 7)
    return nullopt;
  static const auto lines = [] {
    vector<pair<uint64_t, Move>> entries;
    for (auto line : {"e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1",
                      "e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 c2c3 g8f6 d2d4",
                      "e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3",
                      "e2e4 e7e6 d2d4 d7d5 b1c3 g8f6 e4e5",
                      "e2e4 c7c6 d2d4 d7d5 b1c3 d5e4 c3e4",
                      "e2e4 d7d5 e4d5 d8d5 b1c3 d5a5 d2d4",
                      "d2d4 d7d5 c2c4 e7e6 b1c3 g8f6 c1g5",
                      "d2d4 d7d5 g1f3 g8f6 c1f4 e7e6 e2e3",
                      "d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6",
                      "c2c4 e7e5 b1c3 g8f6 g2g3 d7d5 c4d5",
                      "g1f3 d7d5 d2d4 g8f6 c2c4 e7e6 b1c3"}) {
      Position pos;
      istringstream moves(line);
      string text;
      while (moves >> text) {
        auto m = parseMove(pos, text).value();
        entries.emplace_back(repetitionKey(pos.board, pos.side), m);
        pos.play(m);
      }
    }
    return entries;
  }();
  static thread_local mt19937 rng(random_device{}());
  optional<Move> chosen;
  int count = 0;
  auto key = repetitionKey(p.board, p.side);
  for (auto [k, m] : lines)
    if (k == key && uniform_int_distribution<int>(1, ++count)(rng) == 1)
      chosen = m;
  return chosen;
}
} // namespace v2
