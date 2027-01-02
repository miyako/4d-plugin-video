#import <QuartzCore/QuartzCore.h>

#import "Mac.h"

using namespace vid;

// View tree for one area, added on top of the host window's content:
//   VIDRootView   full window content, flipped like 4D's coordinates, never takes a click
//     VIDVideoView  the visible part of the area; clips
//       player layer  the whole picture, placed relative to the full area and never scaled to the visible part
@interface VIDRootView : NSView
@property(nonatomic, copy) void (^onScaleChange)(void);
@end
@implementation VIDRootView
- (BOOL)isFlipped { return YES; }
- (NSView*)hitTest:(NSPoint)p { return nil; }  // 4D keeps all mouse handling
- (BOOL)isOpaque { return NO; }
- (void)viewDidChangeBackingProperties { [super viewDidChangeBackingProperties]; if (self.onScaleChange) self.onScaleChange(); }
- (BOOL)isAccessibilityElement { return NO; }
@end

@interface VIDVideoView : NSView
@end
@implementation VIDVideoView
- (BOOL)isFlipped { return YES; }
- (NSView*)hitTest:(NSPoint)p { return nil; }
@end

@interface VIDFullscreenWindow : NSWindow
@property(nonatomic, copy) void (^onEscape)(void);
@property(nonatomic, copy) void (^onKey)(Key, BOOL);
@end
@implementation VIDFullscreenWindow
- (BOOL)canBecomeKeyWindow { return YES; }
- (BOOL)canBecomeMainWindow { return NO; }
- (void)cancelOperation:(id)sender { if (self.onEscape) self.onEscape(); }
- (void)keyDown:(NSEvent*)e {
    if (e.keyCode == 53) { if (self.onEscape) self.onEscape(); return; }
    if (!self.onKey || (e.modifierFlags & (NSEventModifierFlagCommand | NSEventModifierFlagControl | NSEventModifierFlagOption))) return;
    BOOL shift = (e.modifierFlags & NSEventModifierFlagShift) != 0;
    if (e.keyCode == 123) { self.onKey(Key::Left, shift); return; }
    if (e.keyCode == 124) { self.onKey(Key::Right, shift); return; }
    NSString* c = e.charactersIgnoringModifiers.lowercaseString;
    if ([c isEqual:@" "]) self.onKey(Key::Space, shift);
    else if ([c isEqual:@"f"]) self.onKey(Key::F, shift);
    else if ([c isEqual:@"m"]) self.onKey(Key::M, shift);
}
@end

@interface VIDSurfaceCore : NSObject {
@public
    std::weak_ptr<IPlayerSink> sink;
    std::shared_ptr<IPlayer> owner;
    Layout layout;
    DisplayMode mode;
    SizeI picture;
}
@property(nonatomic, weak) NSWindow* host;
@property(nonatomic, strong) VIDRootView* root;
@property(nonatomic, strong) VIDVideoView* video;
@property(nonatomic, strong) AVPlayerLayer* playerLayer;
@property(nonatomic, strong) VIDFullscreenWindow* full;
@property(nonatomic, strong) NSScreen* fullScreen;
@property(nonatomic) CGColorRef background;
@end

@implementation VIDSurfaceCore

- (void)attach {
    NSView* content = self.host.contentView;
    if (!content) return;
    self.root = [[VIDRootView alloc] initWithFrame:content.bounds];
    self.root.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
    __weak VIDSurfaceCore* weak = self;
    self.root.onScaleChange = ^{ [weak place]; };
    self.video = [[VIDVideoView alloc] initWithFrame:NSZeroRect];
    self.video.wantsLayer = YES;
    self.video.layer.masksToBounds = YES;
    self.video.hidden = YES;
    self.playerLayer = [AVPlayerLayer playerLayerWithPlayer:avPlayerOf(owner)];
    [self.video.layer addSublayer:self.playerLayer];
    [self.root addSubview:self.video];
    [content addSubview:self.root positioned:NSWindowAbove relativeTo:nil];
    [NSNotificationCenter.defaultCenter addObserver:self selector:@selector(screensChanged:) name:NSApplicationDidChangeScreenParametersNotification object:nil];
    [NSNotificationCenter.defaultCenter addObserver:self selector:@selector(hostClosing:) name:NSWindowWillCloseNotification object:self.host];
}

- (void)detach {
    [NSNotificationCenter.defaultCenter removeObserver:self];
    [self leaveFullscreen:NO];
    self.playerLayer.player = nil;
    [self.playerLayer removeFromSuperlayer];
    [self.root removeFromSuperview];
    self.root = nil;
    self.video = nil;
    self.playerLayer = nil;
    owner.reset();
}

- (void)dealloc { CGColorRelease(_background); }

- (void)setBackgroundRGB:(uint32_t)rgb {
    CGColorRelease(_background);
    _background = CGColorCreateSRGB((rgb >> 16 & 255) / 255.0, (rgb >> 8 & 255) / 255.0, (rgb & 255) / 255.0, 1);
}

// Places the picture in a box of w x h points whose origin is (x, y) in the layer's parent. Parents are top-left based.
- (void)placeLayerAtX:(double)x y:(double)y width:(double)w height:(double)h scale:(double)scale {
    AVPlayerLayer* l = self.playerLayer;
    if (picture.w > 0 && picture.h > 0) {
        RectD r = placePicture(mode, w * scale, h * scale, picture.w, picture.h);  // physical pixels
        l.videoGravity = AVLayerVideoGravityResize;
        l.frame = CGRectMake(x + r.x / scale, y + r.y / scale, r.w / scale, r.h / scale);
    } else {  // the size is not known yet
        l.videoGravity = mode == DisplayMode::Fill ? AVLayerVideoGravityResizeAspectFill : mode == DisplayMode::Stretch ? AVLayerVideoGravityResize : AVLayerVideoGravityResizeAspect;
        l.frame = CGRectMake(x, y, w, h);
    }
    l.contentsScale = scale;
}

- (void)place {
    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    const RectD &a = layout.area, &v = layout.visible;
    BOOL shown = layout.shown && v.w > 0 && v.h > 0;
    self.video.hidden = !shown;
    if (shown) {
        self.video.frame = NSMakeRect(v.x, v.y, v.w, v.h);
        self.video.layer.backgroundColor = _background;
    }
    if (self.full) {
        NSView* c = self.full.contentView;
        c.layer.backgroundColor = _background;
        [self placeLayerAtX:0 y:0 width:c.bounds.size.width height:c.bounds.size.height scale:self.full.backingScaleFactor];
    } else if (shown) {
        [self placeLayerAtX:a.x - v.x y:a.y - v.y width:a.w height:a.h scale:self.host.backingScaleFactor ?: 1];
    }
    [CATransaction commit];
}

- (void)enterFullscreen {
    if (self.full || !self.host || !self.playerLayer) return;
    NSScreen* screen = self.host.screen;
    // The monitor that shows the centre of the area.
    NSRect inWindow = [self.root convertRect:NSMakeRect(layout.area.x + layout.area.w / 2, layout.area.y + layout.area.h / 2, 1, 1) toView:nil];
    NSPoint centre = [self.host convertRectToScreen:inWindow].origin;
    for (NSScreen* s in NSScreen.screens) if (NSPointInRect(centre, s.frame)) screen = s;
    if (!screen) return;
    VIDFullscreenWindow* w = [[VIDFullscreenWindow alloc] initWithContentRect:screen.frame styleMask:NSWindowStyleMaskBorderless backing:NSBackingStoreBuffered defer:NO];
    w.releasedWhenClosed = NO;
    w.level = NSMainMenuWindowLevel + 1;
    w.collectionBehavior = NSWindowCollectionBehaviorFullScreenAuxiliary | NSWindowCollectionBehaviorMoveToActiveSpace;
    w.title = @"";
    VIDVideoView* c = [[VIDVideoView alloc] initWithFrame:NSMakeRect(0, 0, screen.frame.size.width, screen.frame.size.height)];
    c.wantsLayer = YES;
    w.contentView = c;
    __weak VIDSurfaceCore* weak = self;
    w.onEscape = ^{ [weak leaveFullscreen:YES]; };
    auto s = sink;
    w.onKey = ^(Key k, BOOL shift) { if (auto p = s.lock()) p->onKey(k, shift); };
    self.full = w;
    self.fullScreen = screen;
    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    [self.playerLayer removeFromSuperlayer];  // the same player and layer: no restart, no second sound
    [c.layer addSublayer:self.playerLayer];
    [CATransaction commit];
    [self place];
    [w setFrame:screen.frame display:YES];
    [w makeKeyAndOrderFront:nil];
    if (auto p = sink.lock()) p->onFullscreen(true);
}

- (void)leaveFullscreen:(BOOL)report {
    if (!self.full) return;
    VIDFullscreenWindow* w = self.full;
    BOOL wasKey = w.keyWindow;
    self.full = nil;
    self.fullScreen = nil;
    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    [self.playerLayer removeFromSuperlayer];
    [self.video.layer addSublayer:self.playerLayer];
    [CATransaction commit];
    [self place];
    w.onEscape = nil;
    w.onKey = nil;
    [w orderOut:nil];
    [w close];
    if (wasKey && self.host.visible) [self.host makeKeyWindow];
    if (report) if (auto p = sink.lock()) p->onFullscreen(false);
}

- (void)screensChanged:(NSNotification*)n {
    if (!self.full) return;
    NSNumber* mine = self.fullScreen.deviceDescription[@"NSScreenNumber"];
    for (NSScreen* s in NSScreen.screens)
        if ([s.deviceDescription[@"NSScreenNumber"] isEqual:mine]) { [self.full setFrame:s.frame display:YES]; [self place]; return; }
    [self leaveFullscreen:YES];  // that monitor is gone
}

- (void)hostClosing:(NSNotification*)n { [self leaveFullscreen:YES]; }

@end

namespace vid {

class MacSurface : public ISurface {
public:
    MacSurface(NSWindow* host, std::weak_ptr<IPlayerSink> sink, std::shared_ptr<IPlayer> player) {
        auto b = box;
        __weak NSWindow* window = host;
        dispatch_async(dispatch_get_main_queue(), ^{
            b->core = [VIDSurfaceCore new];
            b->core->sink = sink;
            b->core->owner = player;
            b->core.host = window;
            [b->core attach];
        });
    }
    ~MacSurface() override { detach(); }
    void setLayout(const Layout& now) override {
        Layout l = now;  // a block would capture the reference itself
        with(^(VIDSurfaceCore* c) { c->layout = l; [c place]; });
    }
    void setDisplay(DisplayMode m, uint32_t rgb, int32_t w, int32_t h) override {
        with(^(VIDSurfaceCore* c) { c->mode = m; c->picture = {w, h}; [c setBackgroundRGB:rgb]; [c place]; });
    }
    void setFullscreen(bool on) override { with(^(VIDSurfaceCore* c) { if (on) [c enterFullscreen]; else [c leaveFullscreen:YES]; }); }
    void detach() override { with(^(VIDSurfaceCore* c) { [c detach]; }, true); }

private:
    struct Box { VIDSurfaceCore* core = nil; };  // touched on the main thread only
    std::shared_ptr<Box> box = std::make_shared<Box>();
    void with(void (^work)(VIDSurfaceCore*), bool last = false) {
        auto b = box;
        dispatch_async(dispatch_get_main_queue(), ^{
            if (!b->core) return;
            work(b->core);
            if (last) b->core = nil;
        });
    }
};

std::shared_ptr<ISurface> createMacSurface(NSWindow* w, std::weak_ptr<IPlayerSink> s, std::shared_ptr<IPlayer> p) { return std::make_shared<MacSurface>(w, std::move(s), std::move(p)); }

}  // namespace vid
