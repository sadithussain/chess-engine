#include "../../app/ui.h"
#include "../test_support.h"
#include "../../namespaces/search.h"
using desktop::Window;
using namespace testsupport;

static void testCheckOnly() {
  Window ui;
  ui.playing = true;
  int sounds = 0;
  ui.onCheck = [&] { ++sounds; };
  ui.commitMove({12, 28}); // e4
  ui.commitMove({51, 35}); // d5
  ui.commitMove({3, 30}); // Qg4 is attacked by the bishop on c8.
  CHECK(ui.game.history.size() == 3 && ui.game.board.isSquareAttacked(30, Black) &&
            sounds == 0, "Attacked queen without check stays silent");
  ui.game = Game{};
  ui.commitMove({12, 28});
  ui.commitMove({51, 35});
  ui.commitMove({5, 33}); // Bb5+
  CHECK(sounds == 1, "White gives check");
  ui.seek(2);
  ui.seek(3);
  ui.takeBack();
  CHECK(sounds == 1, "Review and takeback stay silent");

  ui.game = Game{};
  ui.commitMove({13, 21});
  ui.commitMove({52, 36});
  ui.commitMove({14, 30});
  std::promise<std::optional<Move>> bot;
  ui.reply = bot.get_future();
  bot.set_value(Move{59, 31}); // Qh4#
  CHECK(ui.poll() && !ui.game.result.empty() && sounds == 2,
        "Black bot checkmate plays one sound");
}

static void testCapturePoints() {
  using desktop::capturePoints;
  CHECK(capturePoints({}) == 0, "No captures");
  CHECK(capturePoints({WP, BP}) == 2 && capturePoints({WN, BN}) == 6 &&
            capturePoints({WB, BB}) == 6 && capturePoints({WR, BR}) == 10 &&
            capturePoints({WQ, BQ}) == 18,
        "Both colors use the same capture values");

  Window ui;
  ui.playing = true;
  CHECK(ui.game.play({12, 28}) && ui.game.play({51, 35}) &&
            ui.game.play({28, 35}) && ui.game.play({59, 35}) &&
            ui.game.play({1, 18}) && ui.game.play({35, 11}) &&
            ui.game.play({3, 11}),
        "e4 d5 exd5 Qxd5 Nc3 Qxd2+ Qxd2");
  auto totals = [&](int white, int black) {
    const auto &taken = ui.position().captures;
    return capturePoints(taken[0]) == white && capturePoints(taken[1]) == black;
  };
  CHECK(totals(10, 2), "White took a pawn and queen, Black took two pawns");
  CHECK(ui.seek(3) && totals(1, 0), "Review shows historical points");
  CHECK(ui.seek(7) && totals(10, 2), "Live restores current points");
  ui.takeBack();
  CHECK(totals(1, 2), "Takeback removes the captured queen from the score");
}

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
  testCheckOnly();
  testCapturePoints();
  testTakeback();
  testChoice();
  return failures ? 1 : 0;
}
