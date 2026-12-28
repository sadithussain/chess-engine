#include "ui.h"
#import <Cocoa/Cocoa.h>

namespace {
namespace ui = desktop;

NSColor *color(ui::Ink c) {
  return [NSColor colorWithSRGBRed:c.r / 255.0
                             green:c.g / 255.0
                              blue:c.b / 255.0
                             alpha:c.a / 255.0];
}

NSString *stringFor(const std::wstring &text) {
  return [[NSString alloc] initWithBytes:text.data()
                                  length:text.size() * sizeof(wchar_t)
                                encoding:NSUTF32LittleEndianStringEncoding];
}

struct MacCanvas : ui::Canvas {
  void fill(ui::Rect r, ui::Ink ink) override {
    [color(ink) setFill];
    [NSBezierPath fillRect:NSMakeRect(r.X, r.Y, r.Width, r.Height)];
  }

  void label(const std::wstring &text, ui::Rect r, float size, ui::Ink ink,
             bool bold, bool center) override {
    NSString *s = stringFor(text);
    NSFont *font = bold ? [NSFont boldSystemFontOfSize:size]
                        : [NSFont systemFontOfSize:size];
    NSDictionary *attrs = @{
      NSFontAttributeName : font,
      NSForegroundColorAttributeName : color(ink)
    };
    NSSize extent = [s sizeWithAttributes:attrs];
    CGFloat x = center ? r.X + (r.Width - extent.width) / 2 : r.X;
    [s drawAtPoint:NSMakePoint(x, r.Y + (r.Height - extent.height) / 2)
        withAttributes:attrs];
  }

  void piece(Piece p, ui::Rect r) override {
    if (p == Piece::Empty)
      return;
    // Use the text presentation of the chess glyphs, including the black pawn.
    wchar_t silhouette = 0x265f - typeIndex(p);
    auto draw = [&](wchar_t glyph, ui::Ink ink) {
      label(std::wstring{glyph, L'\ufe0e'}, r, r.Height * .95f, ink, false,
            true);
    };
    if (colorIndex(p) == 0) {
      draw(silhouette, ui::paper);
      draw(silhouette - 6, ui::black);
    } else
      draw(silhouette, ui::black);
  }

  void marker(float x, float y, bool capture) override {
    CGFloat inset = capture ? 5 : 26;
    NSBezierPath *circle = [NSBezierPath
        bezierPathWithOvalInRect:NSInsetRect(NSMakeRect(x, y, 72, 72), inset,
                                             inset)];
    [color(ui::Ink(160, 20, 61, 57)) set];
    if (capture) {
      circle.lineWidth = 5;
      [circle stroke];
    } else
      [circle fill];
  }
};
} // namespace

@interface ChessView : NSView {
  desktop::Window state;
  NSPopUpButton *versions;
}
@end

@implementation ChessView
- (BOOL)acceptsFirstResponder {
  return YES;
}

- (void)keyDown:(NSEvent *)event {
  NSString *keys = event.charactersIgnoringModifiers;
  if (keys.length == 1 && state.timeKey([keys characterAtIndex:0]))
    self.needsDisplay = YES;
  else
    [super keyDown:event];
}

- (BOOL)isFlipped {
  return YES;
}

- (instancetype)initWithFrame:(NSRect)frame {
  self = [super initWithFrame:frame];
  if (self) {
    versions =
        [[NSPopUpButton alloc] initWithFrame:NSMakeRect(652, 180, 276, 34)
                                   pullsDown:NO];
    for (const auto &engine : engines)
      [versions addItemWithTitle:stringFor(engine.name)];
    [versions selectItemAtIndex:0];
    [self addSubview:versions];
  }
  return self;
}

- (void)drawRect:(NSRect)dirty {
  MacCanvas canvas;
  canvas.fill({0, 0, desktop::width, desktop::height}, desktop::night);
  desktop::board(canvas, state);
  desktop::sidebar(canvas, state);
}

- (void)checkReply {
  if (state.poll())
    self.needsDisplay = YES;
  else if (state.reply.valid())
    [self performSelector:@selector(checkReply) withObject:nil afterDelay:0.05];
}

- (void)mouseDown:(NSEvent *)event {
  [self.window makeFirstResponder:self];
  bool thinking = state.reply.valid();
  NSPoint p = [self convertPoint:event.locationInWindow fromView:nil];
  state.version = int(versions.indexOfSelectedItem);
  state.click(p.x, p.y);
  versions.hidden = state.playing;
  self.needsDisplay = YES;
  if (thinking && !state.reply.valid())
    [NSObject cancelPreviousPerformRequestsWithTarget:self
                                             selector:@selector(checkReply)
                                               object:nil];
  if (!thinking && state.reply.valid())
    [self checkReply];
}
@end

@interface AppDelegate : NSObject <NSApplicationDelegate>
@property(strong) NSWindow *window;
@end

@implementation AppDelegate
- (void)applicationDidFinishLaunching:(NSNotification *)notification {
  NSMenu *menu = [NSMenu new];
  NSMenuItem *appItem = [menu addItemWithTitle:@"StockSadit"
                                        action:nullptr
                                 keyEquivalent:@""];
  appItem.submenu = [NSMenu new];
  [appItem.submenu addItemWithTitle:@"Quit StockSadit"
                             action:@selector(terminate:)
                      keyEquivalent:@"q"];
  NSApp.mainMenu = menu;

  NSRect frame = NSMakeRect(0, 0, desktop::width, desktop::height);
  self.window = [[NSWindow alloc]
      initWithContentRect:frame
                styleMask:NSWindowStyleMaskTitled | NSWindowStyleMaskClosable |
                          NSWindowStyleMaskMiniaturizable
                  backing:NSBackingStoreBuffered
                    defer:NO];
  self.window.releasedWhenClosed = NO;
  self.window.title = @"StockSadit";
  self.window.contentView = [[ChessView alloc] initWithFrame:frame];
  [self.window makeFirstResponder:self.window.contentView];
  [self.window center];
  [self.window makeKeyAndOrderFront:nil];
  [NSApp activateIgnoringOtherApps:YES];
}
- (BOOL)applicationShouldTerminateAfterLastWindowClosed:(NSApplication *)app {
  return YES;
}
@end

int main() {
  @autoreleasepool {
    NSApplication *app = [NSApplication sharedApplication];
    [app setActivationPolicy:NSApplicationActivationPolicyRegular];
    __attribute__((objc_precise_lifetime)) AppDelegate *delegate =
        [AppDelegate new];
    app.delegate = delegate;
    [app run];
  }
  return 0;
}
