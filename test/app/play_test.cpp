#include "../../app/ui.h"
#include "../test_support.h"
#include "../../namespaces/search.h"
using desktop::Window;
using namespace testsupport;

static void testTakeback() {
  Window ui;
  ui.playing = true;
  auto click = [&](desktop::Rect r) { ui.press({r.X + 5, r.Y + 5}, false); };
  auto ask = [&] { click(desktop::takebackButton); };
  auto confirm = [&] { click(desktop::newGameButton); };
  ask();
  CHECK(!ui.confirming, "cannot undo before user moves");
  ui.game.play({12, 28});
  ui.advance();
  ask();
  CHECK(ui.confirming && ui.game.history.size() == 1, "ask before undo");
  ask();
  CHECK(!ui.confirming && ui.reply.valid(), "double click cancels");
  ask();
  confirm();
  CHECK(ui.game.history.empty() && !ui.reply.valid() && ui.game.turn == White,
        "pending reply discarded");
  ui.player = Black;
  ui.game.play({12, 28});
  ask();
  CHECK(!ui.confirming, "cannot undo bot opener");
  auto before = v2::fen(ui.game.snapshot());
  ui.game.play({51, 35});
  ui.game.play({28, 35});
  ask();
  confirm();
  CHECK(ui.game.history.size() == 1 && ui.game.turn == Black &&
            ui.game.captures[0].empty() &&
            v2::fen(ui.game.snapshot()) == before,
        "Black keeps bot opener and restores en passant and capture state");
  ui.game = Game{};
  ui.player = White;
  ui.game.play({13, 21});
  ui.game.play({52, 36});
  ui.game.play({14, 30});
  ui.game.play({59, 31});
  CHECK(!ui.game.result.empty(), "mate setup");
  ask();
  confirm();
  CHECK(ui.game.result.empty() && ui.game.history.size() == 2 &&
            ui.game.turn == White,
        "undo after mate");
  ui.game.play({12, 28});
  ui.advance();
  ask();
  confirm();
  CHECK(!ui.reply.valid() && ui.game.history.size() == 2, "cancel live engine");
}
static void testChoice() {
  constexpr int chances[] = {35, 20, 10, 3, 0, 0},
                limits[] = {250, 150, 75, 30, 0, 0};
  for (int i = 0; i < 6; i++) {
    int hits = 0;
    for (int roll = 0; roll < 100; roll++) {
      int cp = levels[i].mistakes.allowance(roll);
      if (cp) {
        ++hits;
        CHECK(cp == limits[i], "loss allowance");
      }
    }
    CHECK(hits == chances[i], "probability per level");
  }
  choice::ScoredMove best{{1, 18}, 100};
  std::vector<choice::ScoredMove> scores = {
      best, {{6, 21}, 100}, {{8, 16}, 69}, {{9, 17}, 70}};
  CHECK(choice::select(best, 30, scores).score == 70,
        "exclude ties and out-of-range moves");
  CHECK(choice::select(best, 29, scores).move == best.move,
        "no eligible alternative");
  CHECK(choice::select(best, 0, scores).move == best.move, "no handicap");
  CHECK(choice::select({best.move, 99999}, 250, {{{8, 16}, 99997}}).score ==
            99999,
        "preserve mate");
  v2::Engine engine(2);
  v2::Position p;
  auto top = engine.think(p, {2, 1, {}, false});
  v2::Options opts{2, 1, {}, false};
  opts.lossLimit = 250;
  auto weaker = engine.think(p, opts);
  CHECK(top.score > weaker.score && top.score - weaker.score <= 250,
        "v2 full root selection");
  CHECK(search::timedMove(p.board, p.side, 2, {}, nullptr, 250) !=
            search::findBestMove(p.board, p.side, 2),
        "v1 full root selection");
}
int main() {
  testTakeback();
  testChoice();
  return failures ? 1 : 0;
}
