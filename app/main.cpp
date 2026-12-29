#define UNICODE
#define NOMINMAX
#include "ui.h"
#include <windows.h>
#include <windowsx.h>

// GDI+ needs the Windows property types declared first.
#include <objidl.h>

#include <gdiplus.h>
#include <memory>
#include <shlwapi.h>
#include <wrl/client.h>
#include "audio_windows.h"

namespace {
using Gdiplus::Graphics;
using Gdiplus::Pen;
using Gdiplus::PointF;
using Gdiplus::RectF;
using Gdiplus::SolidBrush;
using namespace desktop;
Gdiplus::Color native(Ink c) { return Gdiplus::Color(c.a, c.r, c.g, c.b); }
RectF native(Rect r) { return RectF(r.X, r.Y, r.Width, r.Height); }
constexpr wchar_t preferences[] = L"Software\\StockSadit";
Microsoft::WRL::ComPtr<IStream> resourceStream(HINSTANCE instance, int id) {
  Microsoft::WRL::ComPtr<IStream> stream;
  auto resource = FindResourceW(instance, MAKEINTRESOURCEW(id), RT_RCDATA);
  if (resource) {
    auto data = static_cast<const BYTE *>(
        LockResource(LoadResource(instance, resource)));
    if (data)
      stream.Attach(
          SHCreateMemStream(data, SizeofResource(instance, resource)));
  }
  return stream;
}
// Downsample once at startup. A 2x atlas also covers high-DPI windows.
constexpr int spritePixels = cell * 2;
std::unique_ptr<Gdiplus::Bitmap> cachedImage(HINSTANCE instance, int id,
                                             int width, int height) {
  auto stream = resourceStream(instance, id);
  if (!stream)
    return {};
  Gdiplus::Bitmap source(stream.Get());
  if (source.GetLastStatus() != Gdiplus::Ok)
    return {};
  auto result =
      std::make_unique<Gdiplus::Bitmap>(width, height, PixelFormat32bppPARGB);
  Graphics g(result.get());
  g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
  g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
  if (g.DrawImage(&source, 0, 0, width, height) != Gdiplus::Ok)
    return {};
  return result;
}

struct WindowsUI : Window {
  std::unique_ptr<Gdiplus::Bitmap> sheet, buffer;
  std::unique_ptr<Gdiplus::Bitmap> composite, dragSprite;
  Frame frame{*this};
  std::vector<RECT> pending;

  RECT pixels(Rect r) const {
    return {LONG(std::floor(left + r.X * scale)),
            LONG(std::floor(top + r.Y * scale)),
            LONG(std::ceil(left + (r.X + r.Width) * scale)),
            LONG(std::ceil(top + (r.Y + r.Height) * scale))};
  }
  void refresh(HWND hwnd) {
    frame.update(
        *this,
        [&](Rect r) {
          RECT area = pixels(r);
          pending.push_back(area);
          InvalidateRect(hwnd, &area, FALSE);
        },
        [&](Rect r) {
          RECT area = pixels(r);
          InvalidateRect(hwnd, &area, FALSE);
        });
    if (frame.lifted == Piece::Empty)
      dragSprite.reset();
  }

  void loadPieces(HINSTANCE instance) {
    DWORD classic = 0, bytes = sizeof(classic);
    RegGetValueW(HKEY_CURRENT_USER, preferences, L"ClassicPieces",
                 RRF_RT_REG_DWORD, nullptr, &classic, &bytes);
    if (classic)
      style = Style::Classic;
    frame = Frame(*this);
    sheet = cachedImage(instance, 101, 6 * spritePixels, 2 * spritePixels);
  }

  HWND combo{};
  HFONT font{};
  float scale = 1, left = 0, top = 0;

  void layout(int w, int h) {
    buffer.reset();
    composite.reset();
    dragSprite.reset();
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
    MoveWindow(combo, int(left + 656 * scale), int(top + 123 * scale),
               int(268 * scale), int(180 * scale), TRUE);
  }

} ui;

struct WindowsCanvas : Canvas {
  Graphics &g;
  explicit WindowsCanvas(Graphics &graphics) : g(graphics) {}
  bool visible(Rect r) override {
    // At fractional scales two adjacent tiles may share an edge pixel.
    RECT area = ui.pixels(r);
    return ui.pending.empty() ||
           std::any_of(ui.pending.begin(), ui.pending.end(), [&](RECT dirty) {
             RECT overlap;
             return IntersectRect(&overlap, &area, &dirty);
           });
  }
  void fill(Rect r, Ink color) override {
    SolidBrush brush(native(color));
    g.FillRectangle(&brush, native(r));
  }

  void label(const std::wstring &text, Rect rect, float size, Ink color,
             bool bold, bool center) override {
    Gdiplus::Font font(L"Segoe UI", size,
                       bold ? Gdiplus::FontStyleBold
                            : Gdiplus::FontStyleRegular,
                       Gdiplus::UnitPixel);
    Gdiplus::StringFormat format;
    format.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    format.SetAlignment(center ? Gdiplus::StringAlignmentCenter
                               : Gdiplus::StringAlignmentNear);
    format.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
    SolidBrush brush(native(color));
    g.DrawString(text.c_str(), -1, &font, native(rect), &format, &brush);
  }

  void piece(Piece p, Rect r, Style style) override {
    if (p == Piece::Empty)
      return;
    if (style == Style::LittleChess && ui.sheet) {
      auto src = sprite(p, spritePixels);
      g.DrawImage(ui.sheet.get(), native(squareIn(r)), src.X, src.Y, src.Width,
                  src.Height, Gdiplus::UnitPixel);
      return;
    }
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
    SolidBrush dark(native(black)), light(native(paper));
    Pen edge(native(black), r.Width < 40 ? .6f : 1.6f);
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

  void polygon(const std::vector<Point> &points, Ink color) override {
    std::vector<PointF> path;
    for (auto p : points)
      path.emplace_back(p.x, p.y);
    SolidBrush brush(native(color));
    g.FillPolygon(&brush, path.data(), int(path.size()));
  }

  void marker(float x, float y, bool capture) override {
    SolidBrush dot(Gdiplus::Color(140, 20, 61, 57));
    Pen ring(Gdiplus::Color(160, 20, 61, 57), 5);
    if (!capture)
      g.FillEllipse(&dot, x + 26, y + 26, 20.f, 20.f);
    else
      g.DrawEllipse(&ring, x + 5, y + 5, 62.f, 62.f);
  }
};
// Keep the stationary board intact. Compose the damaged area in memory so
// the window never receives an intermediate frame with the piece missing.
Gdiplus::Bitmap *compose(const Gdiplus::Rect &area) {
  if (ui.frame.lifted == Piece::Empty)
    return ui.buffer.get();
  if (!ui.composite)
    ui.composite = std::make_unique<Gdiplus::Bitmap>(
        ui.buffer->GetWidth(), ui.buffer->GetHeight(), PixelFormat32bppPARGB);

  // Rasterize once per drag at the current window scale. Integer translations
  // keep the artwork identical as it crosses fractional square boundaries.
  int side = std::max(1, int(std::round(cell * ui.scale)));
  if (!ui.dragSprite) {
    ui.dragSprite =
        std::make_unique<Gdiplus::Bitmap>(side, side, PixelFormat32bppPARGB);
    Graphics sprite(ui.dragSprite.get());
    sprite.Clear(Gdiplus::Color(0, 0, 0, 0));
    sprite.ScaleTransform(float(side) / cell, float(side) / cell);
    sprite.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    sprite.SetInterpolationMode(Gdiplus::InterpolationModeBilinear);
    sprite.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
    WindowsCanvas canvas(sprite);
    canvas.piece(ui.frame.lifted, {0, 0, cell, cell}, ui.style);
  }
  Graphics g(ui.composite.get());
  g.SetClip(area);
  g.SetCompositingMode(Gdiplus::CompositingModeSourceCopy);
  g.DrawImage(ui.buffer.get(), area, area.X, area.Y, area.Width, area.Height,
              Gdiplus::UnitPixel);
  g.SetCompositingMode(Gdiplus::CompositingModeSourceOver);
  int x = int(std::round(ui.left + ui.frame.floating.X * ui.scale));
  int y = int(std::round(ui.top + ui.frame.floating.Y * ui.scale));
  g.DrawImage(ui.dragSprite.get(), Gdiplus::Rect(x, y, side, side), 0, 0, side,
              side, Gdiplus::UnitPixel);
  return ui.composite.get();
}

void paint(HWND hwnd) {
  PAINTSTRUCT ps;
  HDC dc = BeginPaint(hwnd, &ps);
  RECT r;
  GetClientRect(hwnd, &r);
  if (r.right && r.bottom) {
    bool full = !ui.buffer;
    if (full)
      ui.buffer = std::make_unique<Gdiplus::Bitmap>(r.right, r.bottom,
                                                    PixelFormat32bppPARGB);
    if (full || !ui.pending.empty()) {
      Graphics g(ui.buffer.get());
      if (full) {
        ui.pending.clear();
        g.Clear(native(night));
      } else {
        Gdiplus::Region dirty;
        dirty.MakeEmpty();
        for (auto a : ui.pending)
          dirty.Union(
              Gdiplus::Rect(a.left, a.top, a.right - a.left, a.bottom - a.top));
        g.SetClip(&dirty);
        SolidBrush background(native(night));
        g.FillRectangle(&background, 0, 0, int(r.right), int(r.bottom));
      }

      g.TranslateTransform(ui.left, ui.top);
      g.ScaleTransform(ui.scale, ui.scale);
      g.SetTextRenderingHint(Gdiplus::TextRenderingHintAntiAliasGridFit);
      g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
      g.SetInterpolationMode(Gdiplus::InterpolationModeBilinear);
      g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
      WindowsCanvas canvas(g);
      board(canvas, ui, ui.frame);
      sidebar(canvas, ui);
      ui.pending.clear();
    }
    Graphics screen(dc);
    const auto &a = ps.rcPaint;
    Gdiplus::Rect area(a.left, a.top, a.right - a.left, a.bottom - a.top);
    if (!area.IsEmptyArea())
      screen.DrawImage(compose(area), area, area.X, area.Y, area.Width,
                       area.Height, Gdiplus::UnitPixel);
  }
  EndPaint(hwnd, &ps);
}

LRESULT CALLBACK procedure(HWND hwnd, UINT msg, WPARAM w, LPARAM l) {
  auto cursor = [l]() -> Point {
    return {(GET_X_LPARAM(l) - ui.left) / ui.scale,
            (GET_Y_LPARAM(l) - ui.top) / ui.scale};
  };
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
    SendMessage(ui.combo, CB_SETCURSEL, ui.version, 0);
    return 0;
  case WM_SIZE:
    if (w != SIZE_MINIMIZED)
      ui.layout(LOWORD(l), HIWORD(l));
    return 0;
  case WM_PAINT:
    paint(hwnd);
    return 0;
  case WM_ERASEBKGND:
    return 1; // The backing bitmap covers every invalidated pixel.
  case WM_MOUSEMOVE:
    if (ui.motion(cursor())) {
      ui.refresh(hwnd);
    }
    return 0;
  case WM_CAPTURECHANGED:
  case WM_CANCELMODE:
    ui.gesture.reset();
    if (GetCapture() == hwnd)
      ReleaseCapture();
    ui.refresh(hwnd);
    return 0;
  case WM_RBUTTONDOWN:
  case WM_LBUTTONDOWN:
  case WM_RBUTTONUP:
  case WM_LBUTTONUP: {
    if (msg == WM_LBUTTONUP && !ui.gesture)
      return 0;
    bool wasPlaying = ui.playing;
    auto previous = ui.style;
    if (!ui.playing)
      ui.version = int(SendMessage(ui.combo, CB_GETCURSEL, 0, 0));
    if (msg == WM_LBUTTONDOWN || msg == WM_RBUTTONDOWN) {
      ui.press(cursor(), msg == WM_RBUTTONDOWN);
      if (ui.gesture)
        SetCapture(hwnd);
    } else {
      ui.release(cursor(), msg == WM_RBUTTONUP);
      if (!ui.gesture && GetCapture() == hwnd)
        ReleaseCapture();
    }
    if (previous != ui.style) {
      DWORD classic = ui.style == Style::Classic;
      RegSetKeyValueW(HKEY_CURRENT_USER, preferences, L"ClassicPieces",
                      REG_DWORD, &classic, sizeof(classic));
    }
    if (wasPlaying != ui.playing)
      ShowWindow(ui.combo, ui.playing ? SW_HIDE : SW_SHOW);
    if (ui.reply.valid())
      SetTimer(hwnd, 1, 50, nullptr);
    else
      KillTimer(hwnd, 1);
    ui.refresh(hwnd);
    return 0;
  }
  case WM_TIMER:
    if (ui.poll()) {
      if (GetCapture() == hwnd)
        ReleaseCapture();
      KillTimer(hwnd, 1);
      ui.refresh(hwnd);
    }
    return 0;
  case WM_DESTROY:
    ui.stopSearch();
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
  ui.loadPieces(instance);
  audio::Player sounds([instance](int id) { return resourceStream(instance, id); });
  ui.playSound = [&](Sound sound) { sounds.play(sound); };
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
      if (msg.message == WM_KEYDOWN && ui.playing &&
          (msg.wParam == VK_LEFT || msg.wParam == VK_RIGHT)) {
        if (ui.seek(ui.ply() + (msg.wParam == VK_LEFT ? -1 : 1))) {
          if (GetCapture() == hwnd)
            ReleaseCapture();
          ui.refresh(hwnd);
        }
        continue;
      }
      if (msg.message == WM_CHAR && ui.timeKey(int(msg.wParam))) {
        ui.refresh(hwnd);
        continue;
      }
      TranslateMessage(&msg);
      DispatchMessage(&msg);
    }
  }
  ui.playSound = {};
  ui.sheet.reset();
  ui.dragSprite.reset();
  ui.composite.reset();
  ui.buffer.reset();
  Gdiplus::GdiplusShutdown(token);
  return hwnd ? 0 : 1;
}
