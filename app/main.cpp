#define UNICODE
#define NOMINMAX
#include "game.h"
#include <future>
#include <windows.h>
#include <windowsx.h>

// GDI+ needs the Windows property types declared first.
#include <objidl.h>

#include <gdiplus.h>

namespace {
using Gdiplus::Graphics;
using Gdiplus::Pen;
using Gdiplus::PointF;
using Gdiplus::RectF;
using Gdiplus::SolidBrush;
using Ink = Gdiplus::Color;

constexpr int width = 980, height = 640, cell = 72;
const Ink paper(246, 248, 243), mint(137, 229, 187), muted(165, 184, 183),
    night(17, 27, 33), panel(27, 41, 48), slate(44, 62, 69), black(22, 27, 34);
const RectF action(656, 516, 268, 56);
RectF difficultyTile(int i) { return {656.f + 92 * i, 274, 84, 44}; }
RectF tile(int i) { return {656.f + 92 * i, 366, 84, 94}; }
RectF promotion(int i) { return {176.f + 72 * i, 284, 72, 72}; }

struct Window {
  Game game;
  SideChoice choice = SideChoice::White;
  Color player = Color::White;
  bool playing = false;
  int selected = -1, version = 0, difficulty = 0;
  std::vector<Move> promotions;
  std::future<std::optional<Move>> reply;
  HWND combo{};
  HFONT font{};
  float scale = 1, left = 0, top = 0;

  void layout(int w, int h) {
    scale = std::min(w / float(width), h / float(height));
    left = (w - width * scale) / 2;
    top = (h - height * scale) / 2;
    auto next =
        CreateFontW(-int(19 * scale), 0, 0, 0, FW_MEDIUM, FALSE, FALSE, FALSE,
                    DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
    SendMessage(combo, WM_SETFONT, WPARAM(next), TRUE);
    if (font)
      DeleteObject(font);
    font = next;
    MoveWindow(combo, int(left + 656 * scale), int(top + 182 * scale),
               int(268 * scale), int(180 * scale), TRUE);
  }

  void advance(HWND hwnd) {
    selected = -1;
    promotions.clear();
    if (game.result.empty() && game.turn != player) {
      reply = std::async(std::launch::async, engines[version].play, game.board,
                         game.turn, levels[difficulty]);
      SetTimer(hwnd, 1, 50, nullptr);
    }
  }

  void click(HWND hwnd, float x, float y) {
    if (reply.valid())
      return;
    if (action.Contains(x, y)) {
      playing = !playing;
      ShowWindow(combo, playing ? SW_HIDE : SW_SHOW);
      game = Game{};
      selected = -1;
      promotions.clear();
      if (playing) {
        version = int(SendMessage(combo, CB_GETCURSEL, 0, 0));
        player = chooseColor(choice, std::time(nullptr));
        advance(hwnd);
      }
      return;
    }
    if (!playing) {
      for (int i = 0; i < 3; i++) {
        if (difficultyTile(i).Contains(x, y))
          difficulty = i;
        if (tile(i).Contains(x, y))
          choice = SideChoice(i);
      }
      return;
    }
    if (!game.result.empty())
      return;
    if (!promotions.empty()) {
      for (int i = 0; i < int(promotions.size()); i++) {
        if (promotion(i).Contains(x, y)) {
          game.play(promotions[i]);
          advance(hwnd);
          return;
        }
      }
      promotions.clear();
      return;
    }
    if (!RectF(32, 32, 576, 576).Contains(x, y))
      return;
    int sq = squareAt(int(x - 32) / cell, int(y - 32) / cell, player);
    for (auto m : game.legal) {
      if (m.from != selected || m.to != sq)
        continue;
      if (m.promotion != Piece::Empty)
        promotions.push_back(m);
      else {
        game.play(m);
        advance(hwnd);
        return;
      }
    }
    if (promotions.empty()) {
      bool movable = std::any_of(game.legal.begin(), game.legal.end(),
                                 [sq](Move m) { return m.from == sq; });
      selected = movable && sq != selected ? sq : -1;
    }
  }
} ui;

void fill(Graphics &g, RectF r, Ink color) {
  SolidBrush brush(color);
  g.FillRectangle(&brush, r);
}

void label(Graphics &g, const std::wstring &text, RectF rect, float size,
           Ink color, bool bold = false, bool center = false) {
  Gdiplus::Font font(L"Segoe UI", size,
                     bold ? Gdiplus::FontStyleBold : Gdiplus::FontStyleRegular,
                     Gdiplus::UnitPixel);
  Gdiplus::StringFormat format;
  format.SetLineAlignment(Gdiplus::StringAlignmentCenter);
  format.SetAlignment(center ? Gdiplus::StringAlignmentCenter
                             : Gdiplus::StringAlignmentNear);
  format.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
  SolidBrush brush(color);
  g.DrawString(text.c_str(), -1, &font, rect, &format, &brush);
}

void piece(Graphics &g, Piece p, RectF r) {
  if (p == Piece::Empty)
    return;
  // Fill the solid silhouette before adding the white piece's interior lines.
  Gdiplus::FontFamily family(L"Segoe UI Symbol");
  wchar_t symbol = wchar_t(0x265f - typeIndex(p));
  Gdiplus::GraphicsPath path;
  path.AddString(&symbol, 1, &family, 0, r.Height * .91f, PointF(0, 0),
                 nullptr);
  RectF bounds;
  path.GetBounds(&bounds);
  Gdiplus::Matrix offset;
  offset.Translate(r.X + (r.Width - bounds.Width) / 2 - bounds.X,
                   r.Y + (r.Height - bounds.Height) / 2 - bounds.Y);
  path.Transform(&offset);
  SolidBrush dark(black), light(paper);
  Pen edge(black, 1.6f);
  edge.SetLineJoin(Gdiplus::LineJoinRound);
  if (colorIndex(p) == 0) {
    g.DrawPath(&edge, &path);
    g.FillPath(&light, &path);
    symbol -= 6;
    path.Reset();
    path.AddString(&symbol, 1, &family, 0, r.Height * .91f, PointF(0, 0),
                   nullptr);
    path.Transform(&offset);
  }
  g.FillPath(&dark, &path);
}

void board(Graphics &g) {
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
      RectF r(x, y, cell, cell);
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
      fill(g, r, bg);
      if (!col)
        label(g, std::to_wstring(sq / 8 + 1), {4, y, 24, 72}, 14, muted, true,
              true);
      if (row == 7)
        label(g, std::wstring(1, wchar_t('a' + sq % 8)), {x, 608, 72, 30}, 14,
              muted, true, true);
      piece(g, p, r);
      for (auto m : game.legal)
        if (m.from == ui.selected && m.to == sq) {
          SolidBrush dot(Ink(140, 20, 61, 57));
          Pen ring(Ink(160, 20, 61, 57), 5);
          if (p == Piece::Empty)
            g.FillEllipse(&dot, x + 26, y + 26, 20.f, 20.f);
          else
            g.DrawEllipse(&ring, x + 5, y + 5, 62.f, 62.f);
          break;
        }
    }
  if (!ui.promotions.empty()) {
    fill(g, {32, 32, 576, 576}, Ink(180, 17, 27, 33));
    label(g, L"Promote to", {176, 230, 288, 50}, 22, paper, true, true);
    for (int i = 0; i < int(ui.promotions.size()); i++) {
      fill(g, promotion(i), mint);
      piece(g, ui.promotions[i].promotion, promotion(i));
    }
  }
}

std::wstring notation(Move m) {
  auto name = [](int sq) {
    return std::wstring{wchar_t('a' + sq % 8), wchar_t('1' + sq / 8)};
  };
  auto s = name(m.from) + L"\u2013" + name(m.to);
  if (m.promotion != Piece::Empty)
    s += L" PNBRQK"[typeIndex(m.promotion) + 1];
  return s;
}

void sidebar(Graphics &g) {
  fill(g, {624, 32, 332, 576}, panel);
  label(g, L"StockSadit", {652, 54, 280, 54}, 36, paper, true);
  fill(g, {656, 126, 268, 2}, slate);
  if (!ui.playing) {
    label(g, L"ENGINE VERSION", {654, 142, 268, 32}, 15, mint, true);
    label(g, L"DIFFICULTY", {654, 236, 268, 32}, 15, mint, true);
    for (int i = 0; i < 3; i++) {
      bool active = ui.difficulty == i;
      fill(g, difficultyTile(i), active ? mint : slate);
      label(g, levels[i].name, difficultyTile(i), 16, active ? night : paper,
            true, true);
    }
    label(g, L"PLAY AS", {654, 330, 268, 32}, 15, mint, true);
    const wchar_t *names[] = {L"White", L"Black", L"Random"};
    for (int i = 0; i < 3; i++) {
      auto r = tile(i);
      bool active = int(ui.choice) == i;
      fill(g, r, active ? mint : slate);
      if (i < 2)
        piece(g, i ? Piece::BlackKing : Piece::WhiteKing,
              {r.X, r.Y + 6, 84, 50});
      else
        label(g, L"?", {r.X, r.Y + 6, 84, 50}, 32, active ? night : paper, true,
              true);
      label(g, names[i], {r.X, r.Y + 53, 84, 32}, 16, active ? night : paper,
            true, true);
    }
    label(g, L"Click a piece, then its destination.", {653, 462, 280, 48}, 16,
          muted);
  } else {
    auto &game = ui.game;
    std::wstring side = ui.player == Color::White ? L"White" : L"Black";
    label(g,
          std::wstring(engines[ui.version].name) + L"  /  " +
              levels[ui.difficulty].name + L"  /  You: " + side,
          {654, 138, 292, 38}, 15, muted);
    std::wstring status = game.result;
    if (status.empty()) {
      status = ui.reply.valid() ? L"Thinking..." : L"Your move";
      if (game.board.inCheck(game.turn))
        status += L"  ·  Check";
    }
    label(g, status, {652, 180, 296, 50}, 24, mint, true);
    label(g, L"WHITE", {704, 251, 100, 32}, 14, muted, true);
    label(g, L"BLACK", {822, 251, 100, 32}, 14, muted, true);
    int count = int(game.history.size());
    int first = std::max(0, (count + 1) / 2 - 6);
    for (int i = first * 2; i < count; i++) {
      float y = 286 + (i / 2 - first) * 34;
      if (i % 2 == 0) {
        if (i % 4 == 0)
          fill(g, {656, y, 268, 34}, slate);
        label(g, std::to_wstring(i / 2 + 1), {660, y, 44, 34}, 15, muted);
      }
      label(g, notation(game.history[i]), {704.f + 118 * (i % 2), y, 102, 34},
            17, i == count - 1 ? mint : paper);
    }
  }
  fill(g, action, ui.reply.valid() ? slate : mint);
  label(g, ui.playing ? L"New game" : L"Start game", action, 20,
        ui.reply.valid() ? muted : night, true, true);
}

void paint(HWND hwnd) {
  PAINTSTRUCT ps;
  HDC dc = BeginPaint(hwnd, &ps);
  RECT r;
  GetClientRect(hwnd, &r);
  if (r.right && r.bottom) {
    Gdiplus::Bitmap buffer(r.right, r.bottom);
    {
      Graphics g(&buffer);
      g.Clear(night);
      g.TranslateTransform(ui.left, ui.top);
      g.ScaleTransform(ui.scale, ui.scale);
      g.SetTextRenderingHint(Gdiplus::TextRenderingHintAntiAliasGridFit);
      g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
      board(g);
      sidebar(g);
    }
    Graphics screen(dc);
    screen.DrawImage(&buffer, 0, 0, r.right, r.bottom);
  }
  EndPaint(hwnd, &ps);
}

LRESULT CALLBACK procedure(HWND hwnd, UINT msg, WPARAM w, LPARAM l) {
  switch (msg) {
  case WM_CREATE:
    ui.combo = CreateWindowW(
        L"COMBOBOX", nullptr,
        WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_VSCROLL, 0, 0, 0, 0, hwnd,
        nullptr, GetModuleHandle(nullptr), nullptr);
    if (!ui.combo)
      return -1;
    for (auto &engine : engines)
      SendMessage(ui.combo, CB_ADDSTRING, 0, LPARAM(engine.name));
    SendMessage(ui.combo, CB_SETCURSEL, 0, 0);
    return 0;
  case WM_SIZE:
    if (w != SIZE_MINIMIZED)
      ui.layout(LOWORD(l), HIWORD(l));
    return 0;
  case WM_PAINT:
    paint(hwnd);
    return 0;
  case WM_LBUTTONDOWN:
    ui.click(hwnd, (GET_X_LPARAM(l) - ui.left) / ui.scale,
             (GET_Y_LPARAM(l) - ui.top) / ui.scale);
    InvalidateRect(hwnd, nullptr, FALSE);
    return 0;
  case WM_TIMER:
    if (ui.reply.valid() && ui.reply.wait_for(std::chrono::milliseconds(0)) ==
                                std::future_status::ready) {
      KillTimer(hwnd, 1);
      auto move = ui.reply.get();
      if (move)
        ui.game.play(*move);
      InvalidateRect(hwnd, nullptr, FALSE);
    }
    return 0;
  case WM_DESTROY:
    if (ui.font)
      DeleteObject(ui.font);
    PostQuitMessage(0);
    return 0;
  }
  return DefWindowProc(hwnd, msg, w, l);
}
} // namespace

int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPSTR, int show) {
  SetProcessDPIAware();
  ULONG_PTR token;
  Gdiplus::GdiplusStartupInput input;
  if (Gdiplus::GdiplusStartup(&token, &input, nullptr) != Gdiplus::Ok)
    return 1;
  WNDCLASSW wc{};
  wc.style = CS_HREDRAW | CS_VREDRAW;
  wc.lpfnWndProc = procedure;
  wc.hInstance = instance;
  wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
  wc.lpszClassName = L"StockSadit";
  RegisterClassW(&wc);
  RECT work{};
  SystemParametersInfo(SPI_GETWORKAREA, 0, &work, 0);
  int w = std::min(width + 16, int(work.right - work.left));
  int h = std::min(height + 40, int(work.bottom - work.top));
  HWND hwnd = CreateWindowW(
      wc.lpszClassName, L"StockSadit", WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
      (work.left + work.right - w) / 2, (work.top + work.bottom - h) / 2, w, h,
      nullptr, nullptr, instance, nullptr);
  if (hwnd) {
    ShowWindow(hwnd, show);
    MSG msg;
    while (GetMessage(&msg, nullptr, 0, 0) > 0) {
      TranslateMessage(&msg);
      DispatchMessage(&msg);
    }
  }
  Gdiplus::GdiplusShutdown(token);
  return hwnd ? 0 : 1;
}
