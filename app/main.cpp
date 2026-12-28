#define UNICODE
#define NOMINMAX
#include "ui.h"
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
using namespace desktop;
Gdiplus::Color native(Ink c) { return Gdiplus::Color(c.a, c.r, c.g, c.b); }
RectF native(Rect r) { return RectF(r.X, r.Y, r.Width, r.Height); }
struct WindowsUI : Window {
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

} ui;

struct WindowsCanvas : Canvas {
  Graphics &g;
  explicit WindowsCanvas(Graphics &graphics) : g(graphics) {}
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

  void piece(Piece p, Rect r) override {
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

  void marker(float x, float y, bool capture) override {
    SolidBrush dot(Gdiplus::Color(140, 20, 61, 57));
    Pen ring(Gdiplus::Color(160, 20, 61, 57), 5);
    if (!capture)
      g.FillEllipse(&dot, x + 26, y + 26, 20.f, 20.f);
    else
      g.DrawEllipse(&ring, x + 5, y + 5, 62.f, 62.f);
  }
};
void paint(HWND hwnd) {
  PAINTSTRUCT ps;
  HDC dc = BeginPaint(hwnd, &ps);
  RECT r;
  GetClientRect(hwnd, &r);
  if (r.right && r.bottom) {
    Gdiplus::Bitmap buffer(r.right, r.bottom);
    {
      Graphics g(&buffer);
      g.Clear(native(night));
      g.TranslateTransform(ui.left, ui.top);
      g.ScaleTransform(ui.scale, ui.scale);
      g.SetTextRenderingHint(Gdiplus::TextRenderingHintAntiAliasGridFit);
      g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
      WindowsCanvas canvas(g);
      board(canvas, ui);
      sidebar(canvas, ui);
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
    if (!ui.playing)
      ui.version = int(SendMessage(ui.combo, CB_GETCURSEL, 0, 0));
    ui.click((GET_X_LPARAM(l) - ui.left) / ui.scale,
             (GET_Y_LPARAM(l) - ui.top) / ui.scale);
    ShowWindow(ui.combo, ui.playing ? SW_HIDE : SW_SHOW);
    if (ui.reply.valid())
      SetTimer(hwnd, 1, 50, nullptr);
    else
      KillTimer(hwnd, 1);
    InvalidateRect(hwnd, nullptr, FALSE);
    return 0;
  case WM_TIMER:
    if (ui.poll()) {
      KillTimer(hwnd, 1);
      InvalidateRect(hwnd, nullptr, FALSE);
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
      if (msg.message == WM_CHAR && ui.timeKey(int(msg.wParam))) {
        InvalidateRect(hwnd, nullptr, FALSE);
        continue;
      }
      TranslateMessage(&msg);
      DispatchMessage(&msg);
    }
  }
  Gdiplus::GdiplusShutdown(token);
  return hwnd ? 0 : 1;
}
