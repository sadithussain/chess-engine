#pragma once
#include "game.h"
#include <future>

namespace desktop {
struct Rect {
  float X, Y, Width, Height;
  bool Contains(float x, float y) const {
    return x >= X && x < X + Width && y >= Y && y < Y + Height;
  }
};

struct Ink {
  int a, r, g, b;
  constexpr Ink(int a, int r, int g, int b) : a(a), r(r), g(g), b(b) {}
  constexpr Ink(int r, int g, int b) : Ink(255, r, g, b) {}
};

constexpr int width = 980, height = 640, cell = 72;
const Ink paper(246, 248, 243), mint(137, 229, 187), muted(165, 184, 183),
    night(17, 27, 33), panel(27, 41, 48), slate(44, 62, 69), black(22, 27, 34);
const Rect action(656, 516, 268, 56);
inline Rect difficultyTile(int i) { return {656.f + 92 * i, 274, 84, 44}; }
inline Rect timeTile(int seconds) {
  if (!seconds)
    return {836, 356, 88, 40};
  return {656.f + 36 * (seconds - 1), 356, 32, 40};
}
inline Rect tile(int i) { return {656.f + 92 * i, 435, 84, 62}; }
inline Rect promotion(int i) { return {176.f + 72 * i, 284, 72, 72}; }

struct Window {
  Game game;
  SideChoice choice = SideChoice::White;
  Color player = Color::White;
  bool playing = false;
  int selected = -1, version = 0, difficulty = 0;
  std::optional<std::chrono::seconds> budget = std::chrono::seconds(3);
  std::vector<Move> promotions;
  std::atomic_bool cancel{false};
  std::future<std::optional<Move>> reply;

  ~Window() { stopSearch(); }

  void stopSearch() {
    if (reply.valid()) {
      cancel = true;
      reply.wait();
      reply = {};
    }
  }

  bool timeKey(int key) {
    if (playing)
      return false;
    if (key >= '1' && key <= '5')
      budget = std::chrono::seconds(key - '0');
    else if (key == 'u' || key == 'U')
      budget.reset();
    else
      return false;
    return true;
  }

  bool poll() {
    if (!reply.valid() || reply.wait_for(std::chrono::milliseconds(0)) !=
                              std::future_status::ready)
      return false;
    auto move = reply.get();
    if (move)
      game.play(*move);
    return true;
  }

  void advance() {
    selected = -1;
    promotions.clear();
    if (game.result.empty() && game.turn != player) {
      cancel = false;
      reply = std::async(std::launch::async, engines[version].play, game.board,
                         game.turn, levels[difficulty], budget, &cancel);
    }
  }

  void click(float x, float y) {
    if (action.Contains(x, y)) {
      stopSearch();
      playing = !playing;
      game = Game{};
      selected = -1;
      promotions.clear();
      if (playing) {
        player = chooseColor(choice, std::time(nullptr));
        advance();
      }
      return;
    }
    if (!playing) {
      for (int seconds = 0; seconds <= 5; ++seconds)
        if (timeTile(seconds).Contains(x, y))
          timeKey(seconds ? '0' + seconds : 'u');
      for (int i = 0; i < 3; i++) {
        if (difficultyTile(i).Contains(x, y))
          difficulty = i;
        if (tile(i).Contains(x, y))
          choice = SideChoice(i);
      }
      return;
    }
    if (reply.valid() || !game.result.empty())
      return;
    if (!promotions.empty()) {
      for (int i = 0; i < int(promotions.size()); i++) {
        if (promotion(i).Contains(x, y)) {
          game.play(promotions[i]);
          advance();
          return;
        }
      }
      promotions.clear();
      return;
    }
    if (!Rect{32, 32, 576, 576}.Contains(x, y))
      return;
    int sq = squareAt(int(x - 32) / cell, int(y - 32) / cell, player);
    for (auto m : game.legal) {
      if (m.from != selected || m.to != sq)
        continue;
      if (m.promotion != Piece::Empty)
        promotions.push_back(m);
      else {
        game.play(m);
        advance();
        return;
      }
    }
    if (promotions.empty()) {
      bool movable = std::any_of(game.legal.begin(), game.legal.end(),
                                 [sq](Move m) { return m.from == sq; });
      selected = movable && sq != selected ? sq : -1;
    }
  }
};

struct Canvas {
  virtual ~Canvas() = default;
  virtual void fill(Rect r, Ink color) = 0;
  virtual void label(const std::wstring &text, Rect rect, float size, Ink color,
                     bool bold = false, bool center = false) = 0;
  virtual void piece(Piece p, Rect r) = 0;
  virtual void marker(float x, float y, bool capture) = 0;
};
inline void board(Canvas &g, const Window &ui) {
  auto &game = ui.game;
  Color bottom = ui.playing                       ? ui.player
                 : ui.choice == SideChoice::Black ? Color::Black
                                                  : Color::White;
  bool check = game.board.inCheck(game.turn);
  for (int row = 0; row < 8; row++)
    for (int col = 0; col < 8; col++) {
      int sq = squareAt(col, row, bottom);
      Piece p = game.board.pieceAt(sq);
      float x = 32 + col * cell, y = 32 + row * cell;
      Rect r{x, y, cell, cell};
      bool dark = (row + col) % 2;
      Ink bg = dark ? Ink(98, 143, 133) : Ink(224, 235, 218);
      if (!game.history.empty()) {
        auto last = game.history.back();
        if (last.from == sq || last.to == sq)
          bg = dark ? Ink(165, 190, 106) : Ink(213, 228, 143);
      }
      if (check && typeIndex(p) == 5 && colorIndex(p) == colorIndex(game.turn))
        bg = Ink(239, 131, 114);
      if (sq == ui.selected)
        bg = mint;
      g.fill(r, bg);
      if (!col)
        g.label(std::to_wstring(sq / 8 + 1), {4, y, 24, 72}, 14, muted, true,
                true);
      if (row == 7)
        g.label(std::wstring(1, wchar_t('a' + sq % 8)), {x, 608, 72, 30}, 14,
                muted, true, true);
      g.piece(p, r);
      for (auto m : game.legal)
        if (m.from == ui.selected && m.to == sq) {
          g.marker(x, y, p != Piece::Empty);
          break;
        }
    }
  if (!ui.promotions.empty()) {
    g.fill({32, 32, 576, 576}, Ink(180, 17, 27, 33));
    g.label(L"Promote to", {176, 230, 288, 50}, 22, paper, true, true);
    for (int i = 0; i < int(ui.promotions.size()); i++) {
      g.fill(promotion(i), mint);
      g.piece(ui.promotions[i].promotion, promotion(i));
    }
  }
}

inline std::wstring notation(Move m) {
  auto name = [](int sq) {
    return std::wstring{wchar_t('a' + sq % 8), wchar_t('1' + sq / 8)};
  };
  auto s = name(m.from) + L"\u2013" + name(m.to);
  if (m.promotion != Piece::Empty)
    s += L" PNBRQK"[typeIndex(m.promotion) + 1];
  return s;
}

inline void sidebar(Canvas &g, const Window &ui) {
  g.fill({624, 32, 332, 576}, panel);
  g.label(L"StockSadit", {652, 54, 280, 54}, 36, paper, true);
  g.fill({656, 126, 268, 2}, slate);
  if (!ui.playing) {
    g.label(L"ENGINE VERSION", {654, 142, 268, 32}, 15, mint, true);
    g.label(L"DIFFICULTY", {654, 236, 268, 32}, 15, mint, true);
    for (int i = 0; i < 3; i++) {
      bool active = ui.difficulty == i;
      g.fill(difficultyTile(i), active ? mint : slate);
      g.label(levels[i].name, difficultyTile(i), 16, active ? night : paper,
              true, true);
    }
    g.label(L"MAX SECONDS PER MOVE", {654, 322, 268, 32}, 15, mint, true);
    for (int seconds = 0; seconds <= 5; ++seconds) {
      bool active = ui.budget ? ui.budget->count() == seconds : !seconds;
      auto r = timeTile(seconds);
      g.fill(r, active ? mint : slate);
      g.label(seconds ? std::to_wstring(seconds) : L"Unlimited", r, 15,
              active ? night : paper, true, true);
    }
    g.label(L"PLAY AS", {654, 400, 268, 32}, 15, mint, true);
    const wchar_t *names[] = {L"White", L"Black", L"Random"};
    for (int i = 0; i < 3; i++) {
      auto r = tile(i);
      bool active = int(ui.choice) == i;
      g.fill(r, active ? mint : slate);
      if (i < 2)
        g.piece(i ? Piece::BlackKing : Piece::WhiteKing,
                {r.X, r.Y + 2, 84, 34});
      else
        g.label(L"?", {r.X, r.Y + 2, 84, 34}, 25, active ? night : paper, true,
                true);
      g.label(names[i], {r.X, r.Y + 34, 84, 26}, 16, active ? night : paper,
              true, true);
    }
  } else {
    auto &game = ui.game;
    std::wstring side = ui.player == Color::White ? L"White" : L"Black";
    g.label(std::wstring(engines[ui.version].name) + L"  /  " +
                levels[ui.difficulty].name,
            {654, 130, 292, 26}, 15, muted);
    auto time = ui.budget ? std::to_wstring(ui.budget->count()) + L" s per move"
                          : L"Unlimited";
    g.label(L"You: " + side + L"  /  Engine: " + time, {654, 155, 292, 26}, 15,
            muted);
    std::wstring status = game.result;
    if (status.empty()) {
      status = ui.reply.valid() ? L"Thinking..." : L"Your move";
      if (game.board.inCheck(game.turn))
        status += L"  ·  Check";
    }
    g.label(status, {652, 180, 296, 50}, 24, mint, true);
    for (int sideIndex = 0; sideIndex < 2; sideIndex++) {
      const auto &taken = game.captures[sideIndex];
      float y = 234.f + sideIndex * 55;
      g.label(std::wstring(sideIndex ? L"BLACK TOOK  " : L"WHITE TOOK  ") +
                  std::to_wstring(taken.size()),
              {654, y, 268, 19}, 12, muted, true);
      g.fill({656, y + 21, 268, 29}, Ink(169, 192, 185));
      float spacing =
          taken.size() > 1 ? std::min(28.f, 238.f / (taken.size() - 1)) : 28.f;
      for (size_t i = 0; i < taken.size(); i++)
        g.piece(taken[i], {658 + i * spacing, y + 21, 26, 28});
    }
    g.label(L"WHITE", {704, 345, 100, 32}, 14, muted, true);
    g.label(L"BLACK", {822, 345, 100, 32}, 14, muted, true);
    int count = int(game.history.size());
    int first = std::max(0, (count + 1) / 2 - 4);
    for (int i = first * 2; i < count; i++) {
      float y = 376 + (i / 2 - first) * 32;
      if (i % 2 == 0) {
        if (i % 4 == 0)
          g.fill({656, y, 268, 32}, slate);
        g.label(std::to_wstring(i / 2 + 1), {660, y, 44, 32}, 15, muted);
      }
      g.label(notation(game.history[i]), {704.f + 118 * (i % 2), y, 102, 32},
              17, i == count - 1 ? mint : paper);
    }
  }
  g.fill(action, mint);
  g.label(ui.playing ? L"New game" : L"Start game", action, 20, night, true,
          true);
}

} // namespace desktop
