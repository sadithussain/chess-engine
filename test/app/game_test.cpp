#include "../../app/ui.h"
#include "../test_support.h"

static void testGestures() {
  desktop::Window ui;
  ui.playing = true;
  auto point = [&](int sq) { return desktop::center(sq, ui.player); };
  auto gesture = [&](int from, int to, bool right) {
    ui.press(point(from), right);
    ui.motion(point(to));
    ui.release(point(to), right);
  };

  ui.press(point(12), true);
  CHECK(ui.motion(point(28)), "Arrow preview updates on a new square");
  CHECK(!ui.motion(point(28) + desktop::Point{4, 5}),
        "Arrow preview skips redundant redraws within one square");
  ui.release(point(28), true);
  gesture(6, 21, true);
  CHECK(ui.arrows.size() == 2 && ui.game.history.empty(),
        "Multiple arrows without moves");
  CHECK(desktop::arrowShape({6, 21}, ui.player).size() == 9,
        "Knight arrow bends");
  CHECK(desktop::arrowShape({12, 28}, ui.player).size() == 7,
        "Pawn arrow is straight");
  gesture(6, 21, true);
  CHECK(ui.arrows.size() == 1 && ui.arrows.front().from == 12,
        "Toggle one arrow");
  gesture(36, 36, true);
  CHECK(ui.marked[36], "Right click marks a square");
  gesture(12, 12, false);
  CHECK(ui.selected == 12 && ui.arrows.empty() && !ui.marked[36],
        "Click clears annotations and selects");
  gesture(28, 28, false);
  CHECK(ui.game.board.pieceAt(28) == Piece::WhitePawn && ui.reply.valid(),
        "Click-to-move");
  ui.stopSearch();
  ui.player = Color::Black;
  for (int sq = 0; sq < 64; ++sq)
    CHECK(ui.hit(point(sq)) == sq, "Flipped board targets");
  gesture(52, 28, false);
  CHECK(ui.game.history.size() == 1 && ui.selected == -1,
        "Illegal drop does not move");
  ui.press(point(52), false);
  ui.release({-5, 15}, false);
  CHECK(!ui.gesture && ui.game.history.size() == 1,
        "Drop outside cancels even without intermediate motion events");
  desktop::Point grip{12, -8};
  ui.press(point(52) + grip, false);
  CHECK(!ui.motion(point(52) + grip + desktop::Point{2, 1}),
        "Ignore click jitter");
  CHECK(ui.motion(point(36)), "Left drag follows pointer on flipped board");
  desktop::Frame frame(ui);
  CHECK(frame.floating.X + 36 == point(36).x - grip.x &&
            frame.floating.Y + 36 == point(36).y - grip.y,
        "Drag keeps the original grab point under the cursor");
  CHECK(frame.tiles[52].piece == Piece::Empty &&
            frame.lifted == Piece::BlackPawn &&
            ui.game.board.pieceAt(52) == Piece::BlackPawn,
        "Lifting the piece only changes the display");
  CHECK(ui.motion(point(36) + desktop::Point{4, 2}),
        "Drag updates inside a square");
  int repaints = 0, overlays = 0;
  frame.update(
      ui, [&](desktop::Rect) { ++repaints; },
      [&](desktop::Rect) { ++overlays; });
  CHECK(repaints == 0 && overlays == 2,
        "Only old and new overlay bounds change during drag");
  ui.release(point(36), false);
  CHECK(ui.game.board.pieceAt(36) == Piece::BlackPawn && ui.reply.valid(),
        "Dropping moves Black's piece and starts one reply");
  ui.stopSearch();
  ui.player = Color::White;
  ui.game = Game{};
  CHECK(ui.game.play({8, 24}) && ui.game.play({55, 39}) &&
            ui.game.play({24, 32}) && ui.game.play({39, 31}) &&
            ui.game.play({32, 40}) && ui.game.play({31, 23}) &&
            ui.game.play({40, 49}) && ui.game.play({23, 14}),
        "Set up promotion");
  gesture(49, 56, false);
  CHECK(ui.promotions.size() == 4, "Drag capture offers all four promotions");
}

static void testReview() {
  desktop::Window ui;
  auto click = [&](desktop::Rect r) { ui.click(r.X + 2, r.Y + 2); };
  click(desktop::action);
  ui.game.play({12, 28});
  ui.game.play({51, 35});
  ui.game.play({28, 35});
  std::promise<std::optional<Move>> reply;
  ui.reply = reply.get_future();
  reply.set_value(Move{59, 35});
  click(desktop::navigation(1));
  CHECK(ui.ply() == 2 && ui.position().captures[0].empty() &&
            ui.position().board.pieceAt(35) == Piece::BlackPawn,
        "Back restores board and captures");
  CHECK(!ui.poll() && ui.game.history.size() == 3, "Hold reply during review");
  click(desktop::navigation(0));
  CHECK(ui.ply() == 0 && !ui.seek(-1), "First returns to initial position");
  click(desktop::navigation(2));
  CHECK(ui.ply() == 1, "Step forward");
  click(ui.moveTile(1));
  CHECK(ui.ply() == 2, "Jump to a listed move");
  click(desktop::navigation(3));
  CHECK(!ui.review && ui.poll() && ui.ply() == 4, "Resume pending reply");
  CHECK(ui.game.before[3].board.pieceAt(59) == Piece::BlackQueen,
        "Move icon uses the original piece");
  ui.seek(0);
  ui.press(desktop::center(12, ui.player), false);
  CHECK(ui.selected == -1, "Past positions are read only");
  click(desktop::action);
  CHECK(!ui.review, "New game clears review");
}

static void testIncrementalPaint() {
  desktop::Window ui;
  ui.playing = true;
  desktop::Frame frame(ui);
  std::vector<desktop::Rect> dirty;
  auto refresh = [&] {
    dirty.clear();
    frame.update(ui, [&](desktop::Rect r) { dirty.push_back(r); });
  };
  refresh();
  CHECK(dirty.empty(), "Unchanged input needs no paint");
  ui.press(desktop::center(12, ui.player), false);
  refresh();
  CHECK(dirty.size() == 3 && frame.tiles[20].target && frame.tiles[28].target,
        "Selecting e2 repaints only e2, e3 and e4");
  ui.selected = -1;
  ui.game.play({12, 28});
  refresh();
  CHECK(dirty.size() == 4 && dirty.front().X == 624,
        "Move repaints sidebar and three affected tiles");
  ui.seek(0);
  refresh();
  CHECK(dirty.size() == 3 && frame.tiles[12].piece == Piece::WhitePawn,
        "Review restores just two squares and the sidebar");
  ui.press(desktop::center(6, ui.player), true);
  ui.motion(desktop::center(21, ui.player));
  refresh();
  CHECK(dirty.size() == 1 && dirty.front().Width < 150,
        "Knight arrow preview only damages its bounds");
  ui.motion(desktop::center(23, ui.player));
  refresh();
  CHECK(dirty.size() == 2, "Moving preview clears its old bounds");
}

static void testLevelsAndOpenings() {
  using namespace std::chrono;
  desktop::Window ui;
  static_assert(std::size(levels) == 6);
  for (int i = 0; i < 6; ++i) {
    auto rect = desktop::difficultyTile(i);
    ui.click(rect.X + rect.Width / 2, rect.Y + rect.Height / 2);
    CHECK(ui.difficulty == i && ui.choice == SideChoice::White,
          "Each level is selectable without changing the side");
    CHECK(levels[i].maxDepth == (i == 5 ? 64 : 2 * (i + 1)) &&
              desktopOptions(levels[i], 5s).depth == levels[i].maxDepth &&
              desktopOptions(levels[i], std::nullopt).depth ==
                  std::min(10, levels[i].maxDepth),
          "Desktop depths and unlimited safety cap");
    CHECK(desktopOptions(levels[i], 5s).useBook == (i != 0),
          "Easy skips book continuations");
  }

  // Use one window across games, including both colors.
  for (std::string first : {"", "e2e4", "d2d4", "c2c4", "g1f3", "g2g3"}) {
    std::vector<Move> seen;
    std::optional<Move> last;
    for (int i = 0; i < 15; ++i) {
      if (i % 5 == 0)
        seen.clear();
      ui.choice = first.empty() ? SideChoice::Black : SideChoice::White;
      ui.click(desktop::action.X + 1, desktop::action.Y + 1);
      if (!first.empty()) {
        CHECK(ui.game.play(*v2::parseMove(ui.game.snapshot(), first)),
              "White opener");
        ui.advance();
      }
      CHECK(ui.poll(), "Opening reply ready immediately");
      if (ui.game.history.size() != (first.empty() ? 1u : 2u)) {
        CHECK(false, "Opening must be legal");
        return;
      }
      auto m = ui.game.history.back();
      CHECK(last != m && std::find(seen.begin(), seen.end(), m) == seen.end(),
            "Distinct choices and no back-to-back repeats across rounds");
      seen.push_back(m);
      last = m;
      ui.click(desktop::action.X + 1, desktop::action.Y + 1);
    }
  }
  Game unusual;
  CHECK(unusual.play({8, 16}) &&
            !ui.openings.pick(unusual.snapshot(), unusual.history),
        "Unlisted openings fall back to search");
}

int main() {
  testLevelsAndOpenings();
  testIncrementalPaint();
  testReview();
  testGestures();
  CHECK(chooseColor(SideChoice::White, 1) == Color::White, "White selected");
  CHECK(chooseColor(SideChoice::Black, 0) == Color::Black, "Black selected");
  CHECK(chooseColor(SideChoice::Random, 42) == Color::White, "Even second");
  CHECK(chooseColor(SideChoice::Random, 43) == Color::Black, "Odd second");
  CHECK(squareAt(0, 7, Color::White) == 0, "White sees a1 at bottom left");
  CHECK(squareAt(0, 7, Color::Black) == 63, "Black sees h8 at bottom left");

  desktop::Window ui;
  auto click = [&](desktop::Rect r) {
    ui.click(r.X + r.Width / 2, r.Y + r.Height / 2);
  };
  CHECK(ui.style == desktop::Style::LittleChess, "Default to Little Chess");
  for (auto style : desktop::styles) {
    click(desktop::styleTile(style));
    CHECK(ui.style == style && desktop::savedStyle(int(style)) == style,
          "Each piece style is selectable and restorable");
  }
  CHECK(desktop::savedStyle(-1) == desktop::Style::LittleChess &&
            desktop::savedStyle(99) == desktop::Style::LittleChess,
        "Unknown saved styles use the default");
  click(desktop::styleTile(desktop::Style::Classic));
  CHECK(ui.style == desktop::Style::Classic, "Select classic pieces");
  CHECK(desktop::sprite(Piece::WhiteKing).X == 0 &&
            desktop::sprite(Piece::WhiteKing).Y == 0 &&
            desktop::sprite(Piece::BlackPawn).X == 2560 &&
            desktop::sprite(Piece::BlackPawn).Y == 512,
        "Sprite sheet corners");
  auto cached = desktop::sprite(Piece::BlackKnight, 144);
  CHECK(cached.X == 576 && cached.Y == 144 && cached.Width == 144,
        "Cached sprite coordinates use the reduced atlas");
  for (int i = 1; i <= 5; ++i) {
    auto r = desktop::timeTile(i);
    ui.click(r.X + 1, r.Y + 1);
    CHECK(ui.budget == std::chrono::seconds(i), "Select move time");
  }
  CHECK(!ui.timeKey('0') && !ui.timeKey('6') &&
            ui.budget == std::chrono::seconds(5),
        "Reject out-of-range times");
  CHECK(ui.timeKey('u') && !ui.budget, "Unlimited time");
  click(desktop::difficultyTile(2));
  CHECK(ui.difficulty == 2 && !ui.budget, "Difficulty preserves unlimited");
  CHECK(ui.timeKey('1') && ui.difficulty == 2, "Timing preserves difficulty");
  click(desktop::timeTile(0));
  CHECK(!ui.budget, "Click unlimited");
  click(desktop::tile(1));
  ui.click(700, 530);
  CHECK(ui.reply.valid() && !ui.timeKey('5'), "Time locked during play");
  ui.click(700, 530);
  CHECK(!ui.reply.valid() && !ui.playing,
        "New game interrupts unlimited search");
  CHECK(ui.style == desktop::Style::Classic, "Keep style on new game");
  click(desktop::styleTile(desktop::Style::LittleChess));
  CHECK(ui.style == desktop::Style::LittleChess, "Switch back to Little Chess");

  for (auto player : {Color::White, Color::Black}) {
    Game game;
    if (player == Color::White)
      CHECK(game.play({12, 28}), "e2-e4");
    v2::Engine bot(2);
    Difficulty exact{L"Test", 2, {0, 0}};
    auto result =
        bot.think(game.snapshot(), desktopOptions(exact, std::nullopt));
    auto move = result.move;
    CHECK(result.depth == 2, "Easy uses depth two");
    auto timed = bot.think(game.snapshot(),
                           desktopOptions(exact, std::chrono::seconds(5)));
    CHECK(timed.depth == 2 && timed.move == move,
          "Timed search stops at the selected depth");
    auto fallback = bot.think(game.snapshot(),
                              desktopOptions(exact, std::chrono::seconds(0)));
    CHECK(fallback.move && std::find(game.legal.begin(), game.legal.end(),
                                     *fallback.move) != game.legal.end(),
          "An immediate timeout still returns a legal move");
    CHECK(move && game.play(*move), "Engine plays a legal move");
    CHECK(game.turn == player, "Player moves next");
  }

  Game fresh;
  v2::Engine newEngine(2);
  auto reply = newEngine
                   .think(fresh.snapshot(),
                          desktopOptions(levels[2], std::chrono::seconds(1)))
                   .move;
  CHECK(reply && fresh.play(*reply), "v2 book returns a legal move");
  CHECK(fresh.snapshot().prior.size() <= 1,
        "history starts at last irreversible move");

  Game captures;
  CHECK(captures.play({12, 28}) && captures.play({51, 35}) &&
            captures.play({28, 35}) && captures.play({59, 35}),
        "e4 d5 exd5 Qxd5");
  CHECK(captures.captures[0] == std::vector{Piece::BlackPawn} &&
            captures.captures[1] == std::vector{Piece::WhitePawn},
        "Credit each capture to the correct side");
  captures = Game{};
  CHECK(captures.captures[0].empty() && captures.captures[1].empty(),
        "New game clears captures");
  CHECK(captures.play({12, 28}) && captures.play({48, 40}) &&
            captures.play({28, 36}) && captures.play({51, 35}) &&
            captures.play({36, 43}),
        "White takes en passant");
  CHECK(captures.captures[0] == std::vector{Piece::BlackPawn},
        "En passant records the pawn behind the target");

  Game mate;
  CHECK(!mate.play({12, 36}) && mate.history.empty(), "Reject illegal push");
  CHECK(mate.play({13, 21}) && mate.play({52, 36}) && mate.play({14, 30}) &&
            mate.play({59, 31}),
        "Fool's mate");
  CHECK(mate.result == L"Black wins by mate", "Checkmate ends game");

  Game draw;
  for (int i = 0; i < 2; ++i)
    CHECK(draw.play({6, 21}) && draw.play({62, 45}) && draw.play({21, 6}) &&
              draw.play({45, 62}),
          "Return knights to starting squares");
  CHECK(draw.result == L"Draw by repetition" && !draw.play({12, 28}),
        "Third occurrence ends game");
  return testsupport::failures ? 1 : 0;
}
