#include "ui.h"
#import <Cocoa/Cocoa.h>

namespace {
namespace ui = desktop;

// Rasterize once at Retina resolution instead of filtering the original PNGs
// for every piece on every mouse event.
NSImage *cachedImage(NSString *name, NSInteger width, NSInteger height) {
  NSImage *source = [NSImage imageNamed:name];
  if (!source)
    return nil;
  NSBitmapImageRep *pixels =
      [[NSBitmapImageRep alloc] initWithBitmapDataPlanes:nullptr
                                              pixelsWide:width * 2
                                              pixelsHigh:height * 2
                                           bitsPerSample:8
                                         samplesPerPixel:4
                                                hasAlpha:YES
                                                isPlanar:NO
                                          colorSpaceName:NSDeviceRGBColorSpace
                                             bytesPerRow:0
                                            bitsPerPixel:0];
  NSGraphicsContext *context =
      [NSGraphicsContext graphicsContextWithBitmapImageRep:pixels];
  if (!context)
    return nil;
  [NSGraphicsContext saveGraphicsState];
  [NSGraphicsContext setCurrentContext:context];
  context.imageInterpolation = NSImageInterpolationHigh;
  [source drawInRect:NSMakeRect(0, 0, width * 2, height * 2)
            fromRect:NSZeroRect
           operation:NSCompositingOperationCopy
            fraction:1.0];
  [NSGraphicsContext restoreGraphicsState];
  pixels.size = NSMakeSize(width, height);
  NSImage *result = [[NSImage alloc] initWithSize:pixels.size];
  [result addRepresentation:pixels];
  return result;
}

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
  NSImage *sheet;
  NSImage *icon;
  MacCanvas(NSImage *image, NSImage *badgeImage)
      : sheet(image), icon(badgeImage) {}
  void badge(ui::Rect r) override {
    [icon drawInRect:NSMakeRect(r.X, r.Y, r.Width, r.Height)
              fromRect:NSZeroRect
             operation:NSCompositingOperationSourceOver
              fraction:1.0
        respectFlipped:YES
                 hints:nil];
  }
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

  void piece(Piece p, ui::Rect r, ui::Style style) override {
    if (p == Piece::Empty)
      return;
    if (style == ui::Style::LittleChess && sheet) {
      auto dst = ui::squareIn(r);
      auto src = ui::sprite(p, ui::cell);
      // NSImage source coordinates start at the lower left.
      [sheet drawInRect:NSMakeRect(dst.X, dst.Y, dst.Width, dst.Height)
                fromRect:NSMakeRect(src.X,
                                    sheet.size.height - src.Y - src.Height,
                                    src.Width, src.Height)
               operation:NSCompositingOperationSourceOver
                fraction:1.0
          respectFlipped:YES
                   hints:nil];
      return;
    }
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

  void polygon(const std::vector<ui::Point> &points, ui::Ink ink) override {
    NSBezierPath *path = [NSBezierPath bezierPath];
    [path moveToPoint:NSMakePoint(points.front().x, points.front().y)];
    for (size_t i = 1; i < points.size(); ++i)
      [path lineToPoint:NSMakePoint(points[i].x, points[i].y)];
    [path closePath];
    [color(ink) setFill];
    [path fill];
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
  NSImage *sheet;
  NSImage *icon;
  NSSound *sound;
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
    icon = cachedImage(@"brilliant", 29, 29);
    NSURL *url = [[NSBundle mainBundle] URLForResource:@"brilliant"
                                         withExtension:@"mp3"];
    if (url)
      sound = [[NSSound alloc] initWithContentsOfURL:url byReference:NO];
    NSUserDefaults *prefs = [NSUserDefaults standardUserDefaults];
    if ([prefs objectForKey:@"Volume"])
      state.volume = std::clamp(int([prefs integerForKey:@"Volume"]), 0, 100);
    sheet = cachedImage(@"LittleChess", 6 * desktop::cell, 2 * desktop::cell);
    if ([[NSUserDefaults standardUserDefaults] boolForKey:@"ClassicPieces"])
      state.style = desktop::Style::Classic;
    versions =
        [[NSPopUpButton alloc] initWithFrame:NSMakeRect(652, 121, 276, 34)
                                   pullsDown:NO];
    for (const auto &engine : engines)
      [versions addItemWithTitle:stringFor(engine.name)];
    [versions selectItemAtIndex:0];
    [self addSubview:versions];
  }
  return self;
}

- (void)drawRect:(NSRect)dirty {
  MacCanvas canvas(sheet, icon);
  canvas.fill({0, 0, desktop::width, desktop::height}, desktop::night);
  desktop::board(canvas, state);
  desktop::sidebar(canvas, state);
}

- (void)syncSound {
  sound.volume = state.volume / 100.f;
  bool play = state.takeSound();
  if (play || !state.playing || !state.volume)
    [sound stop];
  if (play) {
    sound.currentTime = 0;
    [sound play];
  }
}

- (void)checkReply {
  if (state.poll()) {
    [self syncSound];
    self.needsDisplay = YES;
  } else if (state.reply.valid())
    [self performSelector:@selector(checkReply) withObject:nil afterDelay:0.05];
}

- (void)handleButton:(NSEvent *)event down:(BOOL)down right:(BOOL)right {
  [self.window makeFirstResponder:self];
  bool thinking = state.reply.valid();
  NSPoint p = [self convertPoint:event.locationInWindow fromView:nil];
  state.version = int(versions.indexOfSelectedItem);
  auto previous = state.style;
  bool adjusting = state.sliding;
  desktop::Point point{float(p.x), float(p.y)};
  if (down)
    state.press(point, right);
  else
    state.release(point, right);
  [self syncSound];
  if (adjusting && !state.sliding)
    [[NSUserDefaults standardUserDefaults] setInteger:state.volume
                                               forKey:@"Volume"];
  if (state.style != previous)
    [[NSUserDefaults standardUserDefaults]
        setBool:(state.style == desktop::Style::Classic)
         forKey:@"ClassicPieces"];
  versions.hidden = state.playing;
  self.needsDisplay = YES;
  if (thinking && !state.reply.valid())
    [NSObject cancelPreviousPerformRequestsWithTarget:self
                                             selector:@selector(checkReply)
                                               object:nil];
  if (!thinking && state.reply.valid())
    [self checkReply];
}
- (void)mouseDown:(NSEvent *)event {
  [self handleButton:event down:YES right:NO];
}
- (void)mouseUp:(NSEvent *)event {
  [self handleButton:event down:NO right:NO];
}
- (void)rightMouseDown:(NSEvent *)event {
  [self handleButton:event down:YES right:YES];
}
- (void)rightMouseUp:(NSEvent *)event {
  [self handleButton:event down:NO right:YES];
}
- (void)mouseDragged:(NSEvent *)event {
  if (!state.gesture && !state.sliding)
    return;
  NSPoint p = [self convertPoint:event.locationInWindow fromView:nil];
  if (!state.motion({float(p.x), float(p.y)}))
    return;
  if (state.sliding)
    [self syncSound];
  self.needsDisplay = YES;
}
- (void)rightMouseDragged:(NSEvent *)event {
  [self mouseDragged:event];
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
