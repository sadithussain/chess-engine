#include "../../namespaces/v2.h"
#include "../test_support.h"
using namespace v2;
using namespace testsupport;
using namespace std::chrono;
int main() {
  auto endScore = [](const char *f) {
    auto p = parseFen(f).value();
    return evaluate(p.board, p.side);
  };
  CHECK(endScore("k7/P7/1K6/8/8/8/8/8 w - - 0 1") == 0, "rook pawn in corner");
  CHECK(endScore("8/4P3/3K4/8/8/8/8/k7 w - - 0 1") > 700, "promotion wins");
  CHECK(endScore("8/4P3/3K4/8/8/8/8/k7 b - - 0 1") < -700,
        "winning defender perspective");
  CHECK(endScore("k7/P7/1K6/8/8/8/8/2B5 w - - 0 1") == 0, "wrong bishop");
  CHECK(endScore("8/8/8/8/8/3k4/4p3/K7 b - - 0 1") > 700, "black promotion");
  Engine e(4);
  Options opt{6, 2, 2s, false};
  auto mate = parseFen("7k/8/5KQ1/8/8/8/8/8 w - - 0 1").value();
  auto r = e.think(mate, opt);
  CHECK(r.move && coord(*r.move) == "g6g7" && r.score == 99999, "mate in one");
  auto trap = parseFen("4k3/3r4/8/8/8/8/8/K2Q4 w - - 0 1").value();
  CHECK(exchange(trap.board, *parseMove(trap, "d1d7")) < 0, "losing exchange");
  r = e.think(trap, {1, 1, {}, false});
  CHECK(r.move && coord(*r.move) != "d1d7", "avoid defended rook");
  auto draw = parseFen("4k3/8/8/8/8/8/8/K2R4 w - - 100 64").value();
  CHECK(!e.think(draw, opt).move, "50 moves");
  auto forced = parseFen("8/8/8/8/8/8/2k5/K6r w - - 0 1").value();
  auto only = e.think(forced, opt);
  CHECK(only.move && coord(*only.move) == "a1a2" && only.nodes == 0,
        "immediate forced move");
  auto stalemate = parseFen("7k/5K2/6Q1/8/8/8/8/8 b - - 0 1").value();
  CHECK(!e.think(stalemate, opt).move, "stalemate");
  auto p = Position{};
  for (int i = 0; i < 2; ++i)
    for (auto s : {"g1f3", "g8f6", "f3g1", "f6g8"})
      p.play(*parseMove(p, s));
  CHECK(!e.think(p, opt).move, "repetition");
  p = Position{};
  std::atomic_bool stop{true};
  CHECK(!e.think(p, opt, &stop).move, "cancel");
  opt.time = 0ms;
  CHECK(e.think(p, opt).move, "zero time fallback");
  opt.time = 150ms;
  auto t = steady_clock::now();
  r = e.think(p, opt);
  CHECK(r.move && r.depth > 0 && steady_clock::now() - t < 1s,
        "bounded parallel search");
  auto again = e.think(p, {4, 1, {}, false});
  CHECK(again.hits > 0 && again.move, "table reuse");
  e.reset(4);
  auto cold = e.think(p, {2, 1, {}, false});
  auto warm = e.think(p, {2, 1, {}, false});
  CHECK(warm.hits > cold.hits && warm.move == cold.move,
        "retained entries between searches");
  e.reset(4);
  CHECK(e.think(p, {2, 1, {}, false}).hits == cold.hits,
        "new game clears table");
  std::cout << coord(*r.move) << " depth " << r.depth << " nodes " << r.nodes
            << " hits " << r.hits << std::endl;
  return failures ? 1 : 0;
}
