#include "../../app/ui.h"
#include "../test_support.h"
using desktop::Sound;
using desktop::Window;
using namespace testsupport;

static void testSounds() {
  Window ui;
  ui.playing = true;
  std::vector<Sound> heard;
  ui.playSound = [&](Sound s) { heard.push_back(s); };
  auto run = [&](const char *fen, const char *move, std::vector<Sound> expected,
                 bool bot = false) {
    auto p = v2::parseFen(fen).value();
    ui.game = Game{};
    ui.game.board = p.board;
    ui.game.turn = p.side;
    ui.game.legal = movegen::generateLegalMoves(p.board, p.side);
    auto m = v2::parseMove(p, move).value();
    heard.clear();
    if (bot) {
      std::promise<std::optional<Move>> result;
      ui.reply = result.get_future();
      result.set_value(m);
      CHECK(ui.poll(), "apply bot move");
    } else
      ui.commitMove(m);
    CHECK(heard == expected, std::string("move cues ") + move);
    ui.seek(0);
    ui.seek(1);
    CHECK(heard == expected, "review stays silent");
  };
  run("7k/8/8/4p3/8/8/8/K2R4 w - - 0 1", "d1d4", {Sound::Rook});
  run("7k/8/8/4p3/8/8/8/K2Q4 w - - 0 1", "d1d4", {Sound::Queen}, true);
  run("7k/8/8/4p3/8/8/2N5/K7 w - - 0 1", "c2d4", {Sound::Knight});
  run("7k/8/2b5/8/4P3/8/8/K7 b - - 0 1", "c6d5", {Sound::Bishop}, true);
  run("7k/8/8/4p3/8/8/3P4/K7 w - - 0 1", "d2d4", {});
  run("7k/8/8/8/8/8/8/K2R4 w - - 0 1", "d1d4", {});
  run("7k/8/8/8/8/8/8/K2R4 w - - 0 1", "d1d8", {Sound::Check});
  run("7k/8/5KQ1/8/8/8/8/8 w - - 0 1", "g6g7", {Sound::Queen, Sound::Check});
  run("r6k/3P4/8/8/8/8/8/1K6 w - - 0 1", "d7d8r", {Sound::Rook, Sound::Check});
  ui.commitMove({0, 0});
  CHECK(heard.size() == 2, "illegal attempt is silent");
}

static void testTakeback() {
  Window ui;
  ui.playing = true;
  auto click = [&](desktop::Rect r) { ui.press({r.X + 5, r.Y + 5}, false); };
  auto ask = [&] { click(desktop::takebackButton); };
  auto confirm = [&] { click(desktop::newGameButton); };
  ask();
  CHECK(!ui.confirming, "cannot undo before user moves");
  ui.commitMove({12, 28});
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
  ui.commitMove({12, 28});
  ask();
  CHECK(!ui.confirming, "cannot undo bot opener");
  auto before = v2::fen(ui.game.snapshot());
  ui.commitMove({51, 35});
  ui.commitMove({28, 35});
  ask();
  confirm();
  CHECK(ui.game.history.size() == 1 && ui.game.turn == Black &&
            ui.game.captures[0].empty() &&
            v2::fen(ui.game.snapshot()) == before,
        "Black keeps bot opener and restores en passant and capture state");
  ui.game = Game{};
  ui.player = White;
  ui.commitMove({13, 21});
  ui.commitMove({52, 36});
  ui.commitMove({14, 30});
  ui.commitMove({59, 31});
  CHECK(!ui.game.result.empty(), "mate setup");
  ask();
  confirm();
  CHECK(ui.game.result.empty() && ui.game.history.size() == 2 &&
            ui.game.turn == White,
        "undo after mate");
  ui.commitMove({12, 28});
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
  testSounds();
  testTakeback();
  testChoice();
  return failures ? 1 : 0;
}
