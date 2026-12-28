#pragma once
#include "game.h"
#include <cmath>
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
const Rect action(656, 510, 268, 48);
const Rect volumeTrack(731, 581, 136, 5);
inline Rect difficultyTile(int i) { return {656.f + 92 * i, 200, 84, 40}; }
inline Rect timeTile(int seconds) {
  if (!seconds)
    return {836, 274, 88, 40};
  return {656.f + 36 * (seconds - 1), 274, 32, 40};
}
inline Rect tile(int i) { return {656.f + 92 * i, 349, 84, 62}; }
enum class Style { LittleChess, Classic };
inline Rect styleTile(Style style) {
  return {style == Style::LittleChess ? 656.f : 794.f, 448, 130, 48};
}
// The atlas starts with White on top, king through pawn from left to right.
inline Rect sprite(Piece p, float size = 512) {
  return {size * (5 - typeIndex(p)), size * colorIndex(p), size, size};
}
inline Rect squareIn(Rect r) {
  float size = std::min(r.Width, r.Height);
  return {r.X + (r.Width - size) / 2, r.Y + (r.Height - size) / 2, size, size};
}
inline Rect promotion(int i) { return {176.f + 72 * i, 284, 72, 72}; }

struct Point {
  float x, y;
  Point operator+(Point p) const { return {x + p.x, y + p.y}; }
  Point operator-(Point p) const { return {x - p.x, y - p.y}; }
  Point operator*(float n) const { return {x * n, y * n}; }
};

inline Point center(int sq, Color bottom) {
  int index = bottom == Color::White ? sq : 63 - sq;
  return {68.f + cell * (index % 8), 68.f + cell * (7 - index / 8)};
}

struct Arrow {
  int from, to;
  bool operator==(const Arrow &) const = default;
};

// One filled outline keeps the translucent shaft, bend and head equally opaque.
inline std::vector<Point> arrowShape(Arrow arrow, Color bottom) {
  Point a = center(arrow.from, bottom), b = center(arrow.to, bottom);
  if (arrow.from == arrow.to)
    return {};
  Point delta = b - a;
  float dx = std::abs(delta.x), dy = std::abs(delta.y);
  bool knight =
      (dx == cell && dy == 2 * cell) || (dy == cell && dx == 2 * cell);
  Point bend = !knight ? a : dx > dy ? Point{b.x, a.y} : Point{a.x, b.y};
  auto normal = [](Point d) {
    float length = std::hypot(d.x, d.y);
    return Point{-d.y / length, d.x / length};
  };
  Point n = normal(b - bend), start = knight ? normal(bend - a) : n;
  Point base = b - Point{n.y, -n.x} * 24;
  Point corner = (start + n) * 6;
  std::vector<Point> outline{a + start * 6};
  if (knight)
    outline.push_back(bend + corner);
  outline.insert(outline.end(),
                 {base + n * 6, base + n * 17, b, base - n * 17, base - n * 6});
  if (knight)
    outline.push_back(bend - corner);
  outline.push_back(a - start * 6);
  return outline;
}

struct Window {
  struct Gesture {
    Point down, cursor;
    int from;
    bool dragging = false;
  };
  std::optional<Gesture> gesture;
  std::vector<Arrow> arrows;
  std::array<bool, 64> marked{};
  int volume = 25;
  bool sliding = false;
  bool soundPending = false;
  std::chrono::steady_clock::time_point showUntil{};

  bool takeSound() {
    bool play = soundPending && volume > 0;
    soundPending = false;
    return play;
  }

  void applyMove(Move move) {
    if (!game.play(move))
      return;
    soundPending = game.brilliant;
    showUntil = {};
    // Give the player's badge time to appear even against an instant reply.
    if (game.brilliant && game.turn != player)
      showUntil =
          std::chrono::steady_clock::now() + std::chrono::milliseconds(900);
  }

  void clearMarks() {
    arrows.clear();
    marked.fill(false);
  }

  int hit(Point p) const {
    if (!Rect{32, 32, 576, 576}.Contains(p.x, p.y))
      return -1;
    return squareAt(int(p.x - 32) / cell, int(p.y - 32) / cell, player);
  }

  bool movable(int sq) const {
    return !reply.valid() && game.result.empty() &&
           std::any_of(game.legal.begin(), game.legal.end(),
                       [sq](Move m) { return m.from == sq; });
  }

  void press(Point p, bool right) {
    if (gesture || sliding)
      return;
    if (!right && Rect{721, 565, 156, 37}.Contains(p.x, p.y)) {
      sliding = true;
      motion(p);
      return;
    }
    int from = hit(p);
    if (!right) {
      if (from >= 0)
        clearMarks();
      click(p.x, p.y);
    } else if (playing && from >= 0 && promotions.empty()) {
      gesture = Gesture{p, p, from};
    }
  }

  // Return true only when motion changes something visible.
  bool motion(Point p) {
    if (sliding) {
      int previous = volume;
      volume = std::clamp(
          int(std::lround((p.x - volumeTrack.X) * 100 / volumeTrack.Width)), 0,
          100);
      return volume != previous;
    }
    if (!gesture)
      return false;
    auto &drag = *gesture;
    auto previous = drag.cursor;
    drag.cursor = p;
    auto d = p - drag.down;
    if (d.x * d.x + d.y * d.y >= 25)
      drag.dragging = true;
    return drag.dragging && hit(previous) != hit(p);
  }

  void release(Point p, bool right) {
    if (sliding && !right) {
      motion(p);
      sliding = false;
      return;
    }
    if (!gesture || !right)
      return;
    motion(p);
    auto drag = *gesture;
    gesture.reset();
    int to = hit(p);
    if (to < 0)
      return;
    if (to == drag.from) {
      if (!drag.dragging)
        marked[to] = !marked[to];
      return;
    }
    Arrow arrow{drag.from, to};
    if (!std::erase(arrows, arrow))
      arrows.push_back(arrow);
  }

  Game game;
  SideChoice choice = SideChoice::White;
  Style style = Style::LittleChess;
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
    if (!reply.valid() ||
        (game.brilliant && std::chrono::steady_clock::now() < showUntil) ||
        reply.wait_for(std::chrono::milliseconds(0)) !=
            std::future_status::ready)
      return false;
    auto move = reply.get();
    if (move) {
      clearMarks();
      gesture.reset();
      applyMove(*move);
    }
    return true;
  }

  void advance() {
    clearMarks();
    gesture.reset();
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
      clearMarks();
      gesture.reset();
      playing = !playing;
      game = Game{};
      showUntil = {};
      soundPending = false;
      selected = -1;
      promotions.clear();
      if (playing) {
        player = chooseColor(choice, std::time(nullptr));
        advance();
      }
      return;
    }
    if (!playing) {
      for (auto option : {Style::LittleChess, Style::Classic})
        if (styleTile(option).Contains(x, y))
          style = option;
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
          applyMove(promotions[i]);
          advance();
          return;
        }
      }
      promotions.clear();
      return;
    }
    int sq = hit({x, y});
    if (sq >= 0 && !tryDestination(sq))
      selected = movable(sq) && sq != selected ? sq : -1;
  }

  bool tryDestination(int sq) {
    for (auto m : game.legal) {
      if (m.from != selected || m.to != sq)
        continue;
      if (m.promotion != Piece::Empty)
        promotions.push_back(m);
      else {
        applyMove(m);
        advance();
        return true;
      }
    }
    return !promotions.empty();
  }
};

struct Canvas {
  virtual ~Canvas() = default;
  virtual void fill(Rect r, Ink color) = 0;
  virtual void label(const std::wstring &text, Rect rect, float size, Ink color,
                     bool bold = false, bool center = false) = 0;
  virtual void piece(Piece p, Rect r, Style style) = 0;
  virtual void marker(float x, float y, bool capture) = 0;
  virtual void badge(Rect r) = 0;
  virtual void polygon(const std::vector<Point> &points, Ink color) = 0;
};
inline void board(Canvas &g, const Window &ui) {
  auto &game = ui.game;
  Color bottom = ui.playing                       ? ui.player
                 : ui.choice == SideChoice::Black ? Color::Black
                                                  : Color::White;
  bool check = game.board.inCheck(game.turn);
  auto &drag = ui.gesture;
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
      if (ui.marked[sq])
        g.fill(r, Ink(175, 235, 65, 65));
      if (!col)
        g.label(std::to_wstring(sq / 8 + 1), {4, y, 24, 72}, 14, muted, true,
                true);
      if (row == 7)
        g.label(std::wstring(1, wchar_t('a' + sq % 8)), {x, 608, 72, 30}, 14,
                muted, true, true);
      g.piece(p, r, ui.style);
      for (auto m : game.legal)
        if (m.from == ui.selected && m.to == sq) {
          g.marker(x, y, p != Piece::Empty);
          break;
        }
    }
  for (auto arrow : ui.arrows)
    g.polygon(arrowShape(arrow, bottom), Ink(205, 255, 143, 20));
  if (drag && drag->dragging) {
    int to = ui.hit(drag->cursor);
    if (to >= 0 && to != drag->from)
      g.polygon(arrowShape({drag->from, to}, bottom), Ink(165, 255, 177, 40));
  }
  if (game.brilliant) {
    auto at = center(game.history.back().to, bottom);
    g.badge({at.x + 12, at.y - 39, 29, 29});
  }
  if (!ui.promotions.empty()) {
    g.fill({32, 32, 576, 576}, Ink(180, 17, 27, 33));
    g.label(L"Promote to", {176, 230, 288, 50}, 22, paper, true, true);
    for (int i = 0; i < int(ui.promotions.size()); i++) {
      g.fill(promotion(i), mint);
      g.piece(ui.promotions[i].promotion, promotion(i), ui.style);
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
  g.label(L"StockSadit", {652, ui.playing ? 54.f : 36.f, 280, 54}, 34, paper,
          true);
  if (!ui.playing) {
    g.label(L"ENGINE VERSION", {654, 88, 268, 32}, 15, mint, true);
    g.label(L"DIFFICULTY", {654, 166, 268, 32}, 15, mint, true);
    for (int i = 0; i < 3; i++) {
      bool active = ui.difficulty == i;
      g.fill(difficultyTile(i), active ? mint : slate);
      g.label(levels[i].name, difficultyTile(i), 16, active ? night : paper,
              true, true);
    }
    g.label(L"MAX SECONDS PER MOVE", {654, 242, 268, 32}, 15, mint, true);
    for (int seconds = 0; seconds <= 5; ++seconds) {
      bool active = ui.budget ? ui.budget->count() == seconds : !seconds;
      auto r = timeTile(seconds);
      g.fill(r, active ? mint : slate);
      g.label(seconds ? std::to_wstring(seconds) : L"Unlimited", r, 15,
              active ? night : paper, true, true);
    }
    g.label(L"PLAY AS", {654, 316, 268, 32}, 15, mint, true);
    const wchar_t *names[] = {L"White", L"Black", L"Random"};
    for (int i = 0; i < 3; i++) {
      auto r = tile(i);
      bool active = int(ui.choice) == i;
      g.fill(r, active ? mint : slate);
      if (i < 2)
        g.piece(i ? Piece::BlackKing : Piece::WhiteKing, {r.X, r.Y + 2, 84, 34},
                ui.style);
      else
        g.label(L"?", {r.X, r.Y + 2, 84, 34}, 25, active ? night : paper, true,
                true);
      g.label(names[i], {r.X, r.Y + 34, 84, 26}, 16, active ? night : paper,
              true, true);
    }
    g.label(L"PIECE STYLE", {654, 414, 268, 32}, 15, mint, true);
    for (auto style : {Style::LittleChess, Style::Classic}) {
      auto r = styleTile(style);
      bool active = ui.style == style;
      g.fill(r, active ? mint : slate);
      g.piece(active ? Piece::BlackKnight : Piece::WhiteKnight,
              {r.X + 4, r.Y + 7, 34, 34}, style);
      g.label(style == Style::LittleChess ? L"Little Chess" : L"Classic",
              {r.X + 38, r.Y, 92, 48}, 14, active ? night : paper, true, true);
    }
  } else {
    g.fill({656, 126, 268, 2}, slate);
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
        g.piece(taken[i], {658 + i * spacing, y + 21, 26, 28}, ui.style);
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
  g.label(L"Volume", {654, 566, 72, 34}, 15, muted, true);
  g.fill(volumeTrack, slate);
  float distance = volumeTrack.Width * ui.volume / 100;
  g.fill({volumeTrack.X, volumeTrack.Y, distance, volumeTrack.Height}, mint);
  g.fill({volumeTrack.X + distance - 5, 574, 10, 19}, paper);
  g.label(ui.volume ? std::to_wstring(ui.volume) + L"%" : L"Mute",
          {877, 566, 52, 34}, 14, mint, true, true);
}

} // namespace desktop
