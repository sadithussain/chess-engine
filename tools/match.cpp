#include "../namespaces/movegen.h"
#include "../namespaces/search.h"
#include "../namespaces/v2.h"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <sstream>
using namespace std;
using namespace v2;
using namespace chrono;
static string san(const Position &p, Move m) {
  string s;
  int t = typeIndex(p.board.pieceAt(m.from));
  string names = "PNBRQK";
  auto uci = coord(m);
  bool take =
      p.board.pieceAt(m.to) != Piece::Empty || (!t && m.from % 8 != m.to % 8);
  if (t == 5 && abs(m.to - m.from) == 2)
    s = m.to > m.from ? "O-O" : "O-O-O";
  else {
    if (t) {
      s += names[t];
      bool other = false, file = false, rank = false;
      for (auto alt : generate(p.board, p.side))
        if (alt.from != m.from && alt.to == m.to &&
            p.board.pieceAt(alt.from) == p.board.pieceAt(m.from)) {
          other = true;
          file |= alt.from % 8 == m.from % 8;
          rank |= alt.from / 8 == m.from / 8;
        }
      if (other && (!file || rank))
        s += uci[0];
      if (file)
        s += uci[1];
    } else if (take)
      s += uci[0];
    if (take)
      s += 'x';
    s += uci.substr(2, 2);
    if (m.promotion != Piece::Empty) {
      s += '=';
      s += names[typeIndex(m.promotion)];
    }
  }
  auto b = p.board;
  b.makeMove(m);
  if (b.inCheck(flip(p.side)))
    s += generate(b, flip(p.side)).n ? "+" : "#";
  return s;
}
// Replay plain mainline PGN. Reject unsupported notation instead of silently
// splicing analyses, comments or variations into a game.
static int replay() {
  string line;
  Position p;
  int games = 0, plies = 0;
  while (getline(cin, line)) {
    if (line.empty())
      continue;
    if (line[0] == '[') {
      if (line.starts_with("[FEN ")) {
        auto pos = parseFen(line.substr(6, line.size() - 8));
        if (!pos)
          return 1;
        p = *pos;
      }
      continue;
    }
    istringstream in(line);
    string word;
    while (in >> word) {
      if (word == "1-0" || word == "0-1" || word == "1/2-1/2" || word == "*") {
        cout << ++games << " " << word << " " << fen(p) << '\n';
        p = Position{};
        plies = 0;
        continue;
      }
      if (auto dot = word.rfind('.'); dot != string::npos)
        word.erase(0, dot + 1);
      if (word.empty())
        continue;
      bool found = false;
      for (auto m : generate(p.board, p.side)) {
        if (san(p, m) != word)
          continue;
        p.play(m);
        found = true;
        ++plies;
        break;
      }
      if (!found) {
        cerr << "Invalid or unsupported SAN " << word << " at " << fen(p)
             << endl;
        return 1;
      }
    }
  }
  return !games || plies ? 1 : 0;
}
int main(int argc, char **argv) {
  if (argc > 1 && string(argv[1]) == "--replay")
    return replay();
  int pairs = argc > 1 ? clamp(atoi(argv[1]), 1, 10000) : 2;
  int ms = argc > 2 ? clamp(atoi(argv[2]), 1, 60000) : 50;
  int threads = argc > 3 ? clamp(atoi(argv[3]), 1, 8) : 1;
  bool self = argc > 4 && string(argv[4]) == "self";
  const string openings[] = {"e2e4 e7e5", "d2d4 d7d5", "e2e4 c7c5",
                             "c2c4 e7e5", "e2e4 e7e6", "d2d4 g8f6",
                             "e2e4 c7c6", "g1f3 d7d5", "e2e4 d7d5",
                             "d2d4 f7f5", "e2e4 d7d6", "c2c4 c7c5"};
  int wins = 0, draws = 0, losses = 0;
  double sum = 0, squares = 0;
  for (int pair = 0; pair < pairs; pair++) {
    double points = 0;
    for (int color = 0; color < 2; color++) {
      Engine white, black;
      Position p;
      istringstream opening(openings[pair % size(openings)]);
      string token, text, result = "1/2-1/2";
      int winner = -1;
      for (int ply = 0;; ply++) {
        auto legal = movegen::generateLegalMoves(p.board, p.side);
        if (legal.empty()) {
          if (p.board.inCheck(p.side))
            winner = int(flip(p.side));
          break;
        }
        if (p.half >= 100 || p.board.insufficientMaterial() ||
            count(p.prior.begin(), p.prior.end(),
                  repetitionKey(p.board, p.side)) >= 2 ||
            ply >= 300)
          break;
        optional<Move> move;
        if (opening >> token)
          move = parseMove(p, token);
        else if (self || int(p.side) == color)
          move = (int(p.side) ? black : white)
                     .think(p, {64, threads, milliseconds(ms), false})
                     .move;
        else
          move = search::timedMove(p.board, p.side, 10, milliseconds(ms));
        if (!move || find(legal.begin(), legal.end(), *move) == legal.end()) {
          cerr << "Illegal reply " << fen(p) << endl;
          return 1;
        }
        if (p.side == Color::White)
          text += to_string(p.full) + ". ";
        text += san(p, *move) + " ";
        p.play(*move);
      }
      if (winner >= 0)
        result = winner ? "0-1" : "1-0";
      if (winner < 0) {
        draws++;
        points += .5;
      } else if (winner == color) {
        wins++;
        points++;
      } else
        losses++;
      string wrapped;
      istringstream tokens(text);
      string part;
      size_t column = 0;
      while (tokens >> part) {
        if (column + part.size() > 72) {
          wrapped += '\n';
          column = 0;
        }
        wrapped += part + " ";
        column += part.size() + 1;
      }
      cout << "[Event \"Local paired match\"]\n[Site \"Local\"]\n[Date "
              "\"????.??.??\"]\n[Round \""
           << 2 * pair + color + 1 << "\"]\n[White \"StockSadit v"
           << (color && !self ? 1 : 2) << "\"]\n[Black \"StockSadit v"
           << (!color && !self ? 1 : 2) << "\"]\n[Result \"" << result
           << "\"]\n\n"
           << wrapped << result << "\n"
           << endl;
      cerr << "W/D/L " << wins << "/" << draws << "/" << losses << endl;
    }
    sum += points / 2;
    squares += points * points / 4;
  }
  // Normal approximation on paired scores. Repeated openings are correlated.
  double rate = sum / pairs;
  if (!self && pairs >= 10 && rate > 0 && rate < 1) {
    double se = sqrt(max(0., squares / pairs - rate * rate) / (pairs - 1));
    auto elo = [](double p) { return 400 * log10(p / (1 - p)); };
    if (se > 0 && rate > 1.96 * se && rate + 1.96 * se < 1)
      cerr << "Sample Elo difference " << elo(rate)
           << " approximate 95% interval " << elo(rate - 1.96 * se) << " to "
           << elo(rate + 1.96 * se) << endl;
  }
}
