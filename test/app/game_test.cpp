#include "../../app/game.h"
#include "../test_support.h"

int main() {
  CHECK(chooseColor(SideChoice::White, 1) == Color::White, "White selected");
  CHECK(chooseColor(SideChoice::Black, 0) == Color::Black, "Black selected");
  CHECK(chooseColor(SideChoice::Random, 42) == Color::White, "Even second");
  CHECK(chooseColor(SideChoice::Random, 43) == Color::Black, "Odd second");
  CHECK(squareAt(0, 7, Color::White) == 0, "White sees a1 at bottom left");
  CHECK(squareAt(0, 7, Color::Black) == 63, "Black sees h8 at bottom left");

  for (auto player : {Color::White, Color::Black}) {
    Game game;
    if (player == Color::White)
      CHECK(game.play({12, 28}), "e2-e4");
    auto move = engines[0].play(game.board, game.turn, levels[0]);
    CHECK(move == search::findBestMove(game.board, game.turn, 3),
          "Easy preserves the original move");
    for (int i : {1, 2}) {
      auto level = levels[i];
      level.budget = std::chrono::milliseconds(0);
      CHECK(engines[0].play(game.board, game.turn, level) == move,
            "Expired search keeps the last completed move");
    }
    CHECK(move && game.play(*move), "Engine plays a legal move");
    CHECK(game.turn == player, "Player moves next");
  }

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
