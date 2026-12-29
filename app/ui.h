#pragma once
#include "game.h"
#include <cmath>
#include <future>
#include <functional>
#include <tuple>

namespace desktop {
struct Rect {
  float X, Y, Width, Height;
  bool Contains(float x, float y) const {
    return x >= X && x < X + Width && y >= Y && y < Y + Height;
  }
};

struct Ink {
  bool operator==(const Ink &) const = default;
  int a, r, g, b;
  constexpr Ink(int a, int r, int g, int b) : a(a), r(r), g(g), b(b) {}
  constexpr Ink(int r, int g, int b) : Ink(255, r, g, b) {}
};

constexpr int width = 980, height = 640, cell = 72;
const Ink paper(246, 248, 243), mint(137, 229, 187), muted(165, 184, 183),
    night(17, 27, 33), panel(27, 41, 48), slate(44, 62, 69), black(22, 27, 34);
const Rect action(656, 520, 268, 52);
const Rect newGameButton(656, 520, 130, 52), takebackButton(794, 520, 130, 52);
inline Rect navigation(int i) { return {656.f + 68 * i, 464, 64, 36}; }
inline Rect difficultyTile(int i) {
  if (i < 3)
    return {656.f + 92 * i, 104, 84, 34};
  return {656.f + 92 * (i - 3), 144, 84, 34};
}
inline Rect timeTile(int seconds) {
  if (!seconds)
    return {836, 210, 88, 34};
  return {656.f + 36 * (seconds - 1), 210, 32, 34};
}
inline Rect tile(int i) { return {656.f + 92 * i, 276, 84, 50}; }
// Saved preferences store these values, so add new styles at the end.
enum class Style { LittleChess, Classic, Basic };
constexpr Style styles[] = {Style::LittleChess, Style::Classic, Style::Basic};
constexpr const wchar_t *styleNames[] = {L"Little Chess", L"Classic", L"Basic"};
inline Style savedStyle(long long value) {
  return value >= 0 && value < int(std::size(styles)) ? Style(value)
                                                      : Style::LittleChess;
}
inline Rect styleTile(Style style) {
  return {656.f + 92 * int(style), 358, 84, 46};
}
inline Rect openingModeTile(OpeningMode mode) {
  return {mode == OpeningMode::Random ? 656.f : 794.f, 436, 130, 32};
}
const Rect openingBarButton(656, 474, 268, 34);
const Rect openingPrevButton(656, 474, 30, 34);
const Rect openingNameButton(690, 474, 200, 34);
const Rect openingNextButton(894, 474, 30, 34);
const Rect openingCloseButton(498, 48, 86, 28);
inline Rect openingTile(int i) {
  int pos = 0;
  bool gambit = openingOptions[i].gambit;
  for (int j = 0; j < i; ++j)
    if (openingOptions[j].gambit == gambit)
      ++pos;
  return {56.f + (pos % 2) * 270, (gambit ? 380.f : 108.f) + (pos / 2) * 40,
          258, 34};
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
    bool right;
    bool dragging = false;
    bool deselectOnClick = false;
  };
  std::optional<Gesture> gesture;
  std::vector<Arrow> arrows;
  std::array<bool, 64> marked{};
  std::optional<int> review;
  bool confirming = false;

  bool canTakeBack() const {
    return playing && !review && promotions.empty() &&
           game.history.size() >= (player == Color::White ? 1u : 2u);
  }

  void takeBack() {
    if (!canTakeBack())
      return;
    stopSearch();
    // Replay the retained prefix silently to restore repetition counts,
    // captures, castling rights, en passant, and the halfmove clock.
    size_t keep = game.history.size() - (game.turn == player ? 2 : 1);
    Game restored;
    for (size_t i = 0; i < keep; ++i)
      restored.play(game.history[i]);
    game = std::move(restored);
    engine.reset();
    advance();
  }

  int ply() const { return review.value_or(int(game.history.size())); }
  const Position &position() const {
    if (review)
      return game.before[*review];
    return game;
  }
  int firstRow() const {
    int rows = (int(game.history.size()) + 1) / 2;
    return std::clamp((ply() - 1) / 2 - 1, 0, std::max(0, rows - 5));
  }
  Rect moveTile(int i) const {
    return {696.f + 114 * (i % 2), 310.f + (i / 2 - firstRow()) * 29, 114, 29};
  }
  bool seek(int target) {
    if (confirming || !playing || target < 0 ||
        target > int(game.history.size()) || target == ply())
      return false;
    review = target;
    if (target == int(game.history.size()))
      review.reset();
    selected = -1;
    promotions.clear();
    clearMarks();
    gesture.reset();
    return true;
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
    if (gesture)
      return;
    if (confirming) {
      if (!right)
        click(p.x, p.y);
      return;
    }
    int from = hit(p);
    if (!right) {
      if (from >= 0)
        clearMarks();
      if (playing && !review && promotions.empty() && from >= 0 &&
          game.turn == player && movable(from)) {
        gesture = Gesture{p, p, from, false, false, selected == from};
        selected = from;
        return;
      }
      click(p.x, p.y);
    } else if (playing && from >= 0 && promotions.empty()) {
      gesture = Gesture{p, p, from, true};
    }
  }

  // Return true only when motion changes something visible.
  bool motion(Point p) {
    if (!gesture)
      return false;
    auto &drag = *gesture;
    auto previous = drag.cursor;
    drag.cursor = p;
    auto d = p - drag.down;
    if (d.x * d.x + d.y * d.y >= 25)
      drag.dragging = true;
    if (!drag.dragging)
      return false;
    return drag.right ? hit(previous) != hit(p)
                      : previous.x != p.x || previous.y != p.y;
  }

  void release(Point p, bool right) {
    if (!gesture || gesture->right != right)
      return;
    motion(p);
    auto drag = *gesture;
    gesture.reset();
    int to = hit(p);
    if (!right) {
      if (drag.dragging) {
        if (to < 0 || !tryDestination(to))
          selected = -1;
      } else if (drag.deselectOnClick)
        selected = -1;
      return;
    }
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
  OpeningMode openingMode = OpeningMode::Random;
  int selectedOpening = 0;
  bool pickingOpening = false;
  Color player = Color::White;
  bool playing = false;
  int selected = -1, difficulty = 0;
  std::optional<std::chrono::seconds> budget = std::chrono::seconds(3);
  std::vector<Move> promotions;
  std::atomic_bool cancel{false};
  std::future<std::optional<Move>> reply;

  OpeningRotation openings;
  std::optional<v2::Engine> engine;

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

  std::function<void()> onCheck;

  // Only live moves can trigger audio. Review and takeback replay silently.
  void commitMove(Move move) {
    if (game.play(move) && onCheck && game.board.inCheck(game.turn))
      onCheck();
  }

  bool poll() {
    if (review || !reply.valid() ||
        reply.wait_for(std::chrono::milliseconds(0)) !=
            std::future_status::ready)
      return false;
    auto move = reply.get();
    if (move) {
      clearMarks();
      gesture.reset();
      commitMove(*move);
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
      auto position = game.snapshot();
      std::optional<Move> first =
          openingMode == OpeningMode::Selected
              ? pickOpeningMove(openingOptions[selectedOpening], position,
                                game.history)
              : openings.pick(position, game.history);
      if (first) {
        // A ready future follows the same review and cancellation path.
        std::promise<std::optional<Move>> ready;
        reply = ready.get_future();
        ready.set_value(first);
        return;
      }
      if (!engine)
        engine.emplace();
      reply = std::async(std::launch::async,
                         [this, p = std::move(position),
                          level = levels[difficulty], time = budget,
                          mode = openingMode] {
                           return engine
                               ->think(p, desktopOptions(level, time, mode),
                                       &cancel)
                               .move;
                         });
    }
  }

  void click(float x, float y) {
    if (confirming) {
      confirming = false;
      if (newGameButton.Contains(x, y))
        takeBack();
      return;
    }
    if (playing && takebackButton.Contains(x, y)) {
      confirming = canTakeBack();
      return;
    }
    if ((playing ? newGameButton : action).Contains(x, y)) {
      stopSearch();
      clearMarks();
      gesture.reset();
      playing = !playing;
      pickingOpening = false;
      engine.reset();
      game = Game{};
      review.reset();
      selected = -1;
      promotions.clear();
      if (playing) {
        player = chooseColor(choice, std::time(nullptr));
        advance();
      }
      return;
    }
    if (!playing) {
      if (pickingOpening) {
        if (openingCloseButton.Contains(x, y)) {
          pickingOpening = false;
          return;
        }
        for (int i = 0; i < openingOptionCount; ++i)
          if (openingTile(i).Contains(x, y)) {
            openingMode = OpeningMode::Selected;
            selectedOpening = i;
            pickingOpening = false;
            return;
          }
      }
      if (openingModeTile(OpeningMode::Random).Contains(x, y)) {
        openingMode = OpeningMode::Random;
        pickingOpening = false;
        return;
      }
      if (openingModeTile(OpeningMode::Selected).Contains(x, y)) {
        if (openingMode == OpeningMode::Selected)
          pickingOpening = !pickingOpening;
        else {
          openingMode = OpeningMode::Selected;
          pickingOpening = true;
        }
        return;
      }
      if (openingMode == OpeningMode::Random) {
        if (openingBarButton.Contains(x, y)) {
          openingMode = OpeningMode::Selected;
          pickingOpening = true;
          return;
        }
      } else {
        if (openingPrevButton.Contains(x, y)) {
          selectedOpening =
              (selectedOpening + openingOptionCount - 1) % openingOptionCount;
          return;
        }
        if (openingNextButton.Contains(x, y)) {
          selectedOpening = (selectedOpening + 1) % openingOptionCount;
          return;
        }
        if (openingNameButton.Contains(x, y)) {
          pickingOpening = !pickingOpening;
          return;
        }
      }
      for (auto option : styles)
        if (styleTile(option).Contains(x, y)) {
          style = option;
          pickingOpening = false;
        }
      for (int seconds = 0; seconds <= 5; ++seconds)
        if (timeTile(seconds).Contains(x, y))
          timeKey(seconds ? '0' + seconds : 'u');
      for (int i = 0; i < int(std::size(levels)); ++i)
        if (difficultyTile(i).Contains(x, y))
          difficulty = i;
      for (int i = 0; i < 3; i++) {
        if (tile(i).Contains(x, y))
          choice = SideChoice(i);
      }
      return;
    }
    int count = int(game.history.size());
    int targets[] = {0, ply() - 1, ply() + 1, count};
    for (int i = 0; i < 4; ++i)
      if (navigation(i).Contains(x, y)) {
        seek(targets[i]);
        return;
      }
    for (int i = firstRow() * 2; i < std::min(count, firstRow() * 2 + 10); ++i)
      if (moveTile(i).Contains(x, y)) {
        seek(i + 1);
        return;
      }
    if (review || reply.valid() || !game.result.empty())
      return;
    if (!promotions.empty()) {
      for (int i = 0; i < int(promotions.size()); i++) {
        if (promotion(i).Contains(x, y)) {
          commitMove(promotions[i]);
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
        commitMove(m);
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
  virtual bool visible(Rect r) = 0;
  virtual void polygon(const std::vector<Point> &points, Ink color) = 0;
};
// Keep only the visible state. Platform paint requests can coalesce several
// changes before a frame is presented.
struct Frame {
  struct Tile {
    Piece piece;
    Ink background = night;
    bool marked, target;
    bool operator==(const Tile &) const = default;
  };
  std::array<Tile, 64> tiles;
  Color bottom;
  Style style;
  bool promotion, pickingOpening;
  int selectedOpening;
  std::vector<Arrow> arrows;
  std::optional<Arrow> preview;
  Piece lifted = Piece::Empty;
  Rect floating{};

  void movePiece(const Window::Gesture &drag) {
    Point p = center(drag.from, bottom) + (drag.cursor - drag.down);
    floating = {std::clamp(p.x - cell / 2, 32.f, 608.f - cell),
                std::clamp(p.y - cell / 2, 32.f, 608.f - cell), cell, cell};
  }
  std::tuple<bool, SideChoice, int, std::optional<std::chrono::seconds>,
             OpeningMode, int, bool, int, size_t, bool, bool, bool>
      sidebarState;

  explicit Frame(const Window &ui)
      : bottom(ui.playing                       ? ui.player
               : ui.choice == SideChoice::Black ? Color::Black
                                                : Color::White),
        style(ui.style), promotion(!ui.promotions.empty()),
        pickingOpening(ui.pickingOpening), selectedOpening(ui.selectedOpening),
        arrows(ui.arrows),
        sidebarState(ui.playing, ui.choice, ui.difficulty, ui.budget,
                     ui.openingMode, ui.selectedOpening, ui.pickingOpening,
                     ui.ply(), ui.game.history.size(), ui.reply.valid(),
                     ui.confirming, ui.canTakeBack()) {
    const auto &pos = ui.position();
    bool check = pos.board.inCheck(pos.turn);
    for (int sq = 0; sq < 64; ++sq) {
      Piece p = pos.board.pieceAt(sq);
      bool dark = (sq / 8 + sq % 8) % 2 == 0;
      Ink bg = dark ? Ink(98, 143, 133) : Ink(224, 235, 218);
      if (ui.ply()) {
        auto last = ui.game.history[ui.ply() - 1];
        if (last.from == sq || last.to == sq)
          bg = dark ? Ink(165, 190, 106) : Ink(213, 228, 143);
      }
      if (check && typeIndex(p) == 5 && colorIndex(p) == colorIndex(pos.turn))
        bg = Ink(239, 131, 114);
      tiles[sq] = {p, sq == ui.selected ? mint : bg, ui.marked[sq], false};
    }
    if (ui.selected >= 0)
      for (auto move : ui.game.legal)
        if (move.from == ui.selected)
          tiles[move.to].target = true;
    if (ui.gesture && ui.gesture->dragging) {
      if (!ui.gesture->right) {
        auto &source = tiles[ui.gesture->from];
        lifted = source.piece;
        source.piece = Piece::Empty;
        movePiece(*ui.gesture);
        return;
      }
      int to = ui.hit(ui.gesture->cursor);
      if (to >= 0 && to != ui.gesture->from)
        preview = Arrow{ui.gesture->from, to};
    }
  }

  template <class Invalidate, class Overlay>
  void update(const Window &ui, Invalidate invalidate, Overlay overlay) {
    // During a piece drag the board under the cursor stays unchanged.
    if (lifted != Piece::Empty) {
      overlay(floating);
      if (ui.gesture && !ui.gesture->right && ui.gesture->dragging) {
        movePiece(*ui.gesture);
        overlay(floating);
        return;
      }
    }
    Frame next(ui);
    if (next.lifted != Piece::Empty)
      overlay(next.floating);
    if (sidebarState != next.sidebarState || style != next.style)
      invalidate(Rect{624, 32, 332, 576});
    if (bottom != next.bottom)
      invalidate(Rect{0, 30, 612, 610});
    else if (promotion != next.promotion ||
             pickingOpening != next.pickingOpening ||
             (next.pickingOpening && selectedOpening != next.selectedOpening) ||
             style != next.style)
      invalidate(Rect{32, 32, 576, 576});
    else {
      for (int sq = 0; sq < 64; ++sq)
        if (tiles[sq] != next.tiles[sq]) {
          Point c = center(sq, bottom);
          invalidate(Rect{c.x - 36, c.y - 36, cell, cell});
        }
      auto damage = [&](Arrow arrow) {
        Point a = center(arrow.from, bottom), b = center(arrow.to, bottom);
        invalidate(Rect{std::min(a.x, b.x) - 20, std::min(a.y, b.y) - 20,
                        std::abs(a.x - b.x) + 40, std::abs(a.y - b.y) + 40});
      };
      if (preview != next.preview) {
        if (preview)
          damage(*preview);
        if (next.preview)
          damage(*next.preview);
      }
      if (arrows != next.arrows) {
        for (auto a : arrows)
          if (std::find(next.arrows.begin(), next.arrows.end(), a) ==
              next.arrows.end())
            damage(a);
        for (auto a : next.arrows)
          if (std::find(arrows.begin(), arrows.end(), a) == arrows.end())
            damage(a);
      }
    }
    *this = std::move(next);
  }

  template <class Invalidate>
  void update(const Window &ui, Invalidate invalidate) {
    update(ui, invalidate, invalidate);
  }
};

inline void board(Canvas &g, const Window &ui, const Frame &frame) {
  Color bottom = frame.bottom;
  for (int row = 0; row < 8; row++)
    for (int col = 0; col < 8; col++) {
      int sq = squareAt(col, row, bottom);
      float x = 32 + col * cell, y = 32 + row * cell;
      Rect r{x, y, cell, cell};
      if (!col && g.visible({4, y, 24, 72}))
        g.label(std::to_wstring(sq / 8 + 1), {4, y, 24, 72}, 14, muted, true,
                true);
      if (row == 7 && g.visible({x, 608, 72, 30}))
        g.label(std::wstring(1, wchar_t('a' + sq % 8)), {x, 608, 72, 30}, 14,
                muted, true, true);
      if (!g.visible(r))
        continue;
      const auto &tile = frame.tiles[sq];
      g.fill(r, tile.background);
      if (tile.marked)
        g.fill(r, Ink(175, 235, 65, 65));
      g.piece(tile.piece, r, ui.style);
      if (tile.target)
        g.marker(x, y, tile.piece != Piece::Empty);
    }
  for (auto arrow : frame.arrows)
    g.polygon(arrowShape(arrow, bottom), Ink(205, 255, 143, 20));
  if (frame.preview)
    g.polygon(arrowShape(*frame.preview, bottom), Ink(165, 255, 177, 40));
  if (!ui.promotions.empty()) {
    g.fill({32, 32, 576, 576}, Ink(180, 17, 27, 33));
    g.label(L"Promote to", {176, 230, 288, 50}, 22, paper, true, true);
    for (int i = 0; i < int(ui.promotions.size()); i++) {
      g.fill(promotion(i), mint);
      g.piece(ui.promotions[i].promotion, promotion(i), ui.style);
    }
  } else if (ui.pickingOpening && !ui.playing) {
    g.fill({32, 32, 576, 576}, Ink(232, 17, 27, 33));
    g.label(L"Choose opening or gambit", {56, 46, 420, 32}, 22, paper, true);
    g.fill(openingCloseButton, slate);
    g.label(L"Close", openingCloseButton, 13, paper, true, true);
    g.label(L"OPENINGS", {56, 84, 528, 22}, 13, mint, true);
    g.label(L"GAMBITS", {56, 356, 528, 22}, 13, mint, true);
    for (int i = 0; i < openingOptionCount; ++i) {
      auto r = openingTile(i);
      bool active = ui.openingMode == OpeningMode::Selected &&
                    ui.selectedOpening == i;
      g.fill(r, active ? mint : slate);
      g.label(openingOptions[i].name, r, 13, active ? night : paper, true,
              true);
    }
    const auto &chosen = openingOptions[ui.selectedOpening];
    g.fill({56, 514, 528, 70}, panel);
    g.label(std::wstring(chosen.name) +
                (chosen.gambit ? L"  \u00b7  Gambit" : L"  \u00b7  Opening"),
            {70, 522, 500, 22}, 14, mint, true);
    g.label(chosen.display, {70, 548, 500, 24}, 12, paper);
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

inline int capturePoints(const std::vector<Piece> &taken) {
  // Indexed by piece kind, independent of color and engine evaluation.
  constexpr int points[] = {0, 1, 3, 3, 5, 9, 0};
  int total = 0;
  for (Piece piece : taken)
    total += points[typeIndex(piece) + 1];
  return total;
}

inline void sidebar(Canvas &g, const Window &ui) {
  if (!g.visible({624, 32, 332, 576}))
    return;
  g.fill({624, 32, 332, 576}, panel);
  g.label(L"StockSadit", {652, ui.playing ? 36.f : 34.f, 280, ui.playing ? 54.f : 42.f},
          ui.playing ? 34.f : 30.f, paper, true);
  if (!ui.playing) {
    g.label(L"DIFFICULTY", {654, 80, 160, 22}, 13, mint, true);
    g.label(
        std::to_wstring(levels[ui.difficulty].depth(ui.budget.has_value())) +
            L" ply",
        {846, 80, 78, 22}, 13, muted, true, true);
    for (int i = 0; i < int(std::size(levels)); ++i) {
      bool active = ui.difficulty == i;
      g.fill(difficultyTile(i), active ? mint : slate);
      g.label(levels[i].name, difficultyTile(i), 15, active ? night : paper,
              true, true);
    }
    g.label(L"MAX SECONDS PER MOVE", {654, 186, 268, 22}, 13, mint, true);
    for (int seconds = 0; seconds <= 5; ++seconds) {
      bool active = ui.budget ? ui.budget->count() == seconds : !seconds;
      auto r = timeTile(seconds);
      g.fill(r, active ? mint : slate);
      g.label(seconds ? std::to_wstring(seconds) : L"Unlimited", r, 14,
              active ? night : paper, true, true);
    }
    g.label(L"PLAY AS", {654, 252, 268, 22}, 13, mint, true);
    const wchar_t *names[] = {L"White", L"Black", L"Random"};
    for (int i = 0; i < 3; i++) {
      auto r = tile(i);
      bool active = int(ui.choice) == i;
      g.fill(r, active ? mint : slate);
      if (i < 2)
        g.piece(i ? Piece::BlackKing : Piece::WhiteKing, {r.X, r.Y + 2, 84, 28},
                ui.style);
      else
        g.label(L"?", {r.X, r.Y + 2, 84, 28}, 21, active ? night : paper, true,
                true);
      g.label(names[i], {r.X, r.Y + 28, 84, 20}, 14, active ? night : paper,
              true, true);
    }
    g.label(L"PIECE STYLE", {654, 334, 268, 22}, 13, mint, true);
    for (auto style : styles) {
      auto r = styleTile(style);
      bool active = ui.style == style;
      g.fill(r, active ? mint : slate);
      g.piece(active ? Piece::BlackKnight : Piece::WhiteKnight,
              {r.X, r.Y + 2, 84, 25}, style);
      g.label(styleNames[int(style)], {r.X, r.Y + 26, 84, 19}, 12,
              active ? night : paper, true, true);
    }
    g.label(L"OPENING", {654, 412, 268, 22}, 13, mint, true);
    const bool selected = ui.openingMode == OpeningMode::Selected;
    auto randomTile = openingModeTile(OpeningMode::Random);
    auto chooseTile = openingModeTile(OpeningMode::Selected);
    g.fill(randomTile, !selected ? mint : slate);
    g.label(L"Random", randomTile, 14, !selected ? night : paper, true, true);
    g.fill(chooseTile, selected ? mint : slate);
    g.label(L"Choose", chooseTile, 14, selected ? night : paper, true, true);
    if (!selected) {
      g.fill(openingBarButton, night);
      g.label(L"Default rotation & book", openingBarButton, 13, muted, false,
              true);
    } else {
      g.fill(openingPrevButton, slate);
      g.label(L"<", openingPrevButton, 14, paper, true, true);
      g.fill(openingNameButton, ui.pickingOpening ? mint : slate);
      g.label(openingOptions[ui.selectedOpening].name, openingNameButton, 13,
              ui.pickingOpening ? night : paper, true, true);
      g.fill(openingNextButton, slate);
      g.label(L">", openingNextButton, 14, paper, true, true);
    }
  } else {
    const auto &game = ui.position();
    int score = game.result.empty() ? v2::evaluate(game.board, game.turn) *
                                          (game.turn == Color::White ? 1 : -1)
                                    : 0;
    bool mate = !game.result.empty() && ui.game.legal.empty() &&
                game.board.inCheck(game.turn);
    float white = mate ? (game.turn == Color::Black ? 1.f : 0.f)
                       : .5f + .5f * score / (400.f + std::abs(score));
    int tenths = (std::abs(score) + 5) / 10;
    std::wstring value = tenths == 0 ? L"" : score > 0 ? L"+" : L"-";
    value += std::to_wstring(tenths / 10) + L"." + std::to_wstring(tenths % 10);
    g.fill({656, 89, 208, 14}, night);
    g.fill({656, 89, std::round(208 * white), 14}, paper);
    g.fill({759, 86, 2, 20}, muted);
    g.label(mate ? L"Mate" : value, {866, 80, 62, 32}, 15, paper, true, true);

    std::wstring side = ui.player == Color::White ? L"White" : L"Black";
    std::wstring subtitle =
        ui.openingMode == OpeningMode::Selected
            ? std::wstring(levels[ui.difficulty].name) + L"  \u00b7  " +
                  openingOptions[ui.selectedOpening].name
            : std::wstring(L"StockSadit v2  /  ") + levels[ui.difficulty].name;
    g.label(subtitle, {654, 110, 292, 22}, 14, muted);
    auto time = ui.budget ? std::to_wstring(ui.budget->count()) + L" s per move"
                          : L"Unlimited";
    g.label(L"You: " + side + L"  /  Engine: " + time, {654, 132, 292, 22}, 14,
            muted);
    int count = int(ui.game.history.size());
    std::wstring status = game.result;
    if (status.empty()) {
      if (ui.review)
        status = L"Review  " + std::to_wstring(ui.ply()) + L" / " +
                 std::to_wstring(count);
      else
        status = ui.reply.valid() ? L"Thinking..." : L"Your move";
      if (game.board.inCheck(game.turn))
        status += L"  ·  Check";
    }
    g.label(status, {652, 154, 296, 36}, 21, mint, true);
    for (int sideIndex = 0; sideIndex < 2; sideIndex++) {
      const auto &taken = game.captures[sideIndex];
      float y = 190.f + sideIndex * 48;
      const int points = capturePoints(taken);
      g.label(std::wstring(sideIndex ? L"BLACK TOOK  " : L"WHITE TOOK  ") +
                  std::to_wstring(points) + (points == 1 ? L" PT" : L" PTS"),
              {654, y, 268, 18}, 12, muted, true);
      g.fill({656, y + 18, 268, 27}, Ink(169, 192, 185));
      float spacing =
          taken.size() > 1 ? std::min(28.f, 238.f / (taken.size() - 1)) : 28.f;
      for (size_t i = 0; i < taken.size(); i++)
        g.piece(taken[i], {658 + i * spacing, y + 18, 26, 26}, ui.style);
    }
    g.label(L"WHITE", {696, 286, 100, 24}, 13, muted, true);
    g.label(L"BLACK", {810, 286, 100, 24}, 13, muted, true);
    int first = ui.firstRow() * 2;
    for (int i = first; i < std::min(count, first + 10); ++i) {
      auto r = ui.moveTile(i);
      if (i % 2 == 0)
        g.label(std::to_wstring(i / 2 + 1), {656, r.Y, 40, 29}, 14, muted);
      bool active = i + 1 == ui.ply();
      if (active)
        g.fill(r, mint);
      auto move = ui.game.history[i];
      Rect icon{r.X + 3, r.Y + 2, 25, 25};
      if (!active)
        g.fill(icon, Ink(169, 192, 185));
      g.piece(ui.game.before[i].board.pieceAt(move.from), icon, ui.style);
      g.label(notation(move), {r.X + 31, r.Y, 83, 29}, 15,
              active ? night : paper, true);
    }
    const wchar_t *buttons[] = {L"First", L"Back", L"Next", L"Live"};
    for (int i = 0; i < 4; ++i) {
      bool enabled = i < 2 ? ui.ply() > 0 : ui.review.has_value();
      g.fill(navigation(i), enabled ? slate : night);
      g.label(buttons[i], navigation(i), 14, enabled ? paper : muted, true,
              true);
    }
  }
  if (!ui.playing) {
    g.fill(action, mint);
    g.label(L"Start game", action, 20, night, true, true);
    return;
  }
  // Confirm on the opposite side so a double click cannot undo a move.
  bool enabled = ui.canTakeBack();
  g.fill(newGameButton, mint);
  g.fill(takebackButton, enabled ? slate : night);
  g.label(ui.confirming ? L"Yes, undo" : L"New game", newGameButton, 17,
          night, true, true);
  g.label(ui.confirming ? L"Cancel" : L"Takeback", takebackButton, 17,
          enabled ? paper : muted, true, true);
  if (ui.confirming)
    g.label(L"Undo your last move?", {656, 575, 268, 28}, 15, paper, true, true);
}

} // namespace desktop
