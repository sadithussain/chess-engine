#include "../../namespaces/movegen.h"
#include "../../namespaces/v2.h"
#include "../test_support.h"
#include <random>
using namespace v2;
using namespace testsupport;
long long perft2(Board &b, Color c, int d) {
  auto moves = generate(b, c);
  if (d == 1)
    return moves.n;
  long long n = 0;
  for (auto m : moves) {
    auto u = b.makeMove(m);
    n += perft2(b, flip(c), d - 1);
    b.unmakeMove(m, u);
  }
  return n;
}
int main() {
  Position p;
  CHECK(perft2(p.board, p.side, 4) == 197281, "start depth four");
  auto kiwi = parseFen("r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/"
                       "R3K2R w KQkq - 0 1")
                  .value();
  CHECK(perft2(kiwi.board, kiwi.side, 3) == 97862, "Kiwipete depth three");
  CHECK(!parseFen("8/8/8/8/8/8/8/8 w - - 0 1"), "reject missing kings");
  auto ending = parseFen("8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1").value();
  CHECK(perft2(ending.board, ending.side, 4) == 43238, "endgame depth four");
  auto pinned = parseFen("k3r3/8/8/3pP3/8/8/8/4K3 w - d6 0 2").value();
  auto noEP = pinned.board;
  noEP.clearEnPassantSquare();
  CHECK(!parseMove(pinned, "e5d6") &&
            repetitionKey(pinned.board, pinned.side) == noEP.key(pinned.side),
        "pinned en passant");
  auto roundTrip = [](std::string f, std::string move) {
    auto pos = parseFen(f).value();
    auto m = parseMove(pos, move).value();
    auto before = pos.board.key(pos.side);
    auto u = pos.board.makeMove(m);
    pos.board.unmakeMove(m, u);
    CHECK(fen(pos) == f && before == pos.board.key(pos.side),
          "restore " + move);
  };
  roundTrip("k7/8/8/3pP3/8/8/8/4K3 w - d6 0 2", "e5d6");
  roundTrip("k7/8/8/8/8/8/8/4K2R w K - 0 1", "e1g1");
  roundTrip("r3k3/8/8/8/8/8/8/4K3 b q - 0 1", "e8c8");
  roundTrip("k6r/6P1/8/8/8/8/8/4K3 w - - 0 1", "g7h8n");
  std::mt19937 random(34);
  for (int i = 0; i < 1500; i++) {
    auto &b = p.board;
    auto ref = movegen::generateLegalMoves(b, p.side);
    auto moves = generate(b, p.side);
    auto captures = generate(b, p.side, true);
    auto snapshot = fen(p);
    auto rebuilt = parseFen(snapshot).value();
    CHECK(fen(rebuilt) == snapshot &&
              b.key(p.side) == rebuilt.board.key(p.side),
          "FEN/hash");
    CHECK(int(ref.size()) == moves.n, "legal count " + snapshot);
    for (auto m : moves) {
      CHECK(std::find(ref.begin(), ref.end(), m) != ref.end(),
            "legal move " + coord(m));
      auto u = b.makeMove(m);
      bool tactical = u.captured != Piece::Empty || m.promotion != Piece::Empty;
      CHECK((std::find(captures.begin(), captures.end(), m) !=
             captures.end()) == tactical,
            "tactical subset");
      b.unmakeMove(m, u);
      CHECK(b.key(p.side) == rebuilt.board.key(p.side) && fen(p) == snapshot &&
                b.staticScore(true) == rebuilt.board.staticScore(true) &&
                b.staticScore(false) == rebuilt.board.staticScore(false),
            "undo");
    }
    if (!moves.n || p.full > 90)
      p = Position{};
    else
      p.play(moves.m[random() % moves.n]);
  }
  CHECK(book(Position{}).has_value(), "starting book");
  return failures ? 1 : 0;
}
