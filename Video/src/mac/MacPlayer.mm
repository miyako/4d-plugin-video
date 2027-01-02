#import "Mac.h"

// Lives on the main thread. Every AVPlayer mutation and observation happens there; the clock may be read from any thread.
@interface VIDPlayerCore : NSObject {
@public
    std::weak_ptr<vid::IPlayerSink> sink;
    std::shared_ptr<vid::MacReader> reader;
    uint64_t gen;
    BOOL opened, wanted;
    float wantedRate;
    int refusals;        // times in a row that the system dropped a play request
    uint64_t playing;    // identifies the latest play or pause request
}
@property(nonatomic, strong) AVPlayer* player;
@property(nonatomic, strong) AVPlayerItem* item;
@property(nonatomic, strong) id timebase;  // CMTimebase whose real rate says whether the clock moves
@property(atomic, strong) AVPlayerItemVideoOutput* output;
@property(atomic, strong) id lastPixels;  // CVPixelBuffer of a stream that cannot be read independently
@end

using namespace vid;

static void* kItemStatus = &kItemStatus;
static void* kTimeControl = &kTimeControl;

@implementation VIDPlayerCore

- (instancetype)init {
    if ((self = [super init])) {
        _player = [AVPlayer new];
        _player.actionAtItemEnd = AVPlayerActionAtItemEndPause;
        _player.appliesMediaSelectionCriteriaAutomatically = NO;  // the same defaults on every Mac
        _player.allowsExternalPlayback = NO;
        [_player addObserver:self forKeyPath:@"timeControlStatus" options:0 context:kTimeControl];
    }
    return self;
}

- (void)dealloc {
    [_player removeObserver:self forKeyPath:@"timeControlStatus" context:kTimeControl];
}

- (void)openReader:(std::shared_ptr<MacReader>)r generation:(uint64_t)g {
    [self closeItem];
    reader = r;
    gen = g;
    AVPlayerItem* item = [AVPlayerItem playerItemWithAsset:r->asset];
    item.audioTimePitchAlgorithm = AVAudioTimePitchAlgorithmTimeDomain;  // speech keeps its pitch at other speeds
    self.item = item;
    self.player.automaticallyWaitsToMinimizeStalling = r->remote;
    [item addObserver:self forKeyPath:@"status" options:NSKeyValueObservingOptionInitial context:kItemStatus];
    NSNotificationCenter* c = NSNotificationCenter.defaultCenter;
    [c addObserver:self selector:@selector(reachedEnd:) name:AVPlayerItemDidPlayToEndTimeNotification object:item];
    [c addObserver:self selector:@selector(failedToEnd:) name:AVPlayerItemFailedToPlayToEndTimeNotification object:item];
    [c addObserver:self selector:@selector(stalled:) name:AVPlayerItemPlaybackStalledNotification object:item];
    [self.player replaceCurrentItemWithPlayerItem:item];
}

- (void)closeItem {
    [self.player pause];
    if (AVPlayerItem* old = self.item) {
        [old removeObserver:self forKeyPath:@"status" context:kItemStatus];
        [NSNotificationCenter.defaultCenter removeObserver:self name:nil object:old];
        if (self.timebase) [NSNotificationCenter.defaultCenter removeObserver:self name:nil object:self.timebase];
        [old cancelPendingSeeks];
        if (self.output) [old removeOutput:self.output];
        [self.player replaceCurrentItemWithPlayerItem:nil];
    }
    self.item = nil;
    self.timebase = nil;
    self.output = nil;
    self.lastPixels = nil;
    reader.reset();
    opened = wanted = NO;
    refusals = 0;
    ++playing;
}

- (void)observeValueForKeyPath:(NSString*)path ofObject:(id)object change:(NSDictionary*)change context:(void*)context {
    if (context != kItemStatus && context != kTimeControl) { [super observeValueForKeyPath:path ofObject:object change:change context:context]; return; }
    // Always asynchronous, so that no notification runs inside a call into the player.
    uint64_t g = gen;
    BOOL status = context == kItemStatus;
    dispatch_async(dispatch_get_main_queue(), ^{
        if (g != self->gen || !self.item) return;
        if (status) [self statusChanged]; else [self clockChanged];
    });
}

- (void)statusChanged {
    auto s = sink.lock();
    if (!s) return;
    if (self.item.status == AVPlayerItemStatusFailed) { s->onFailed(gen, fromNSError(self.item.error, opened ? "playback" : "open")); return; }
    if (self.item.status != AVPlayerItemStatusReadyToPlay || opened) return;
    opened = YES;
    AVMediaSelectionGroup* legible = [reader->asset mediaSelectionGroupForMediaCharacteristic:AVMediaCharacteristicLegible];
    if (legible && legible.allowsEmptySelection) [self.item selectMediaOption:nil inMediaSelectionGroup:legible];
    if (!self.item.seekableTimeRanges.count || CMTIME_IS_INDEFINITE(self.item.duration)) {
        self.output = [[AVPlayerItemVideoOutput alloc] initWithPixelBufferAttributes:@{(id)kCVPixelBufferPixelFormatTypeKey: @(kCVPixelFormatType_32BGRA)}];
        [self.item addOutput:self.output];
    }
    self.timebase = (__bridge id)self.item.timebase;
    if (self.timebase)
        [NSNotificationCenter.defaultCenter addObserver:self selector:@selector(timebaseChanged:) name:(__bridge NSString*)kCMTimebaseNotification_EffectiveRateChanged object:self.timebase];
    s->onOpened(gen);
}

- (void)timebaseChanged:(NSNotification*)n {
    uint64_t g = gen;
    dispatch_async(dispatch_get_main_queue(), ^{ if (g == self->gen && self.item) [self clockChanged]; });
}

- (void)clockChanged {
    auto s = sink.lock();
    if (!s || !opened || !wanted) return;
    switch (self.player.timeControlStatus) {
        case AVPlayerTimeControlStatusPlaying:
            // AVPlayer reports "playing" a few hundred milliseconds before its clock starts.
            if (self.timebase && CMTimebaseGetRate((__bridge CMTimebaseRef)self.timebase) != 0) { refusals = 0; s->onAdvancing(gen); }
            break;
        case AVPlayerTimeControlStatusWaitingToPlayAtSpecifiedRate: s->onWaiting(gen); break;
        default: [self playDropped]; break;
    }
}

// On a busy Mac, AVPlayer can go back to "paused" a few seconds after a play request: no error, no reason, and it never
// starts by itself. Ask again with growing delays, then report a failure. The same status is seen for a moment at the
// end of the item; that notification ends "wanted" before the first delay is over.
- (void)playDropped {
    uint64_t g = gen, request = playing;
    float rate = wantedRate;
    int tries = refusals;
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, int64_t(0.25 * (1 << std::min(tries, 5)) * NSEC_PER_SEC)), dispatch_get_main_queue(), ^{
        if (g != self->gen || request != self->playing || !self->wanted || tries != self->refusals) return;
        if (!self.item || self.player.timeControlStatus != AVPlayerTimeControlStatusPaused) return;
        auto s = self->sink.lock();
        if (!s) return;
        if (++self->refusals > 5) {
            self->wanted = NO;
            s->onFailed(g, ErrorInfo(kBackend, "playback"));
            return;
        }
        s->onWaiting(g);
        self.player.rate = rate;
    });
}

- (void)reachedEnd:(NSNotification*)n {
    uint64_t g = gen;
    AVPlayerItem* item = n.object;
    dispatch_async(dispatch_get_main_queue(), ^{
        if (g != self->gen || item != self.item || !self->wanted) return;
        self->wanted = NO;
        if (auto s = self->sink.lock()) s->onEnded(g);
    });
}

- (void)failedToEnd:(NSNotification*)n {
    uint64_t g = gen;
    NSError* error = n.userInfo[AVPlayerItemFailedToPlayToEndTimeErrorKey];
    dispatch_async(dispatch_get_main_queue(), ^{
        if (g != self->gen || !self.item) return;
        if (auto s = self->sink.lock()) s->onFailed(g, fromNSError(error, "playback", self->reader && self->reader->remote ? kIO : kBackend));
    });
}

- (void)stalled:(NSNotification*)n {
    uint64_t g = gen;
    dispatch_async(dispatch_get_main_queue(), ^{
        if (g != self->gen) return;
        if (auto s = self->sink.lock()) s->onStalled(g);
    });
}

- (void)play:(double)rate {
    if (!self.item) return;
    wanted = YES;
    wantedRate = float(rate);
    refusals = 0;
    ++playing;
    self.player.rate = wantedRate;
    dispatch_async(dispatch_get_main_queue(), ^{ if (self.item) [self clockChanged]; });
}

- (void)pausePlayer {
    wanted = NO;
    ++playing;
    [self.player pause];
}

- (void)setBoundsFrom:(double)start to:(double)end {
    if (!self.item || !reader) return;
    self.item.forwardPlaybackEndTime = end >= 0 ? reader->toTime(end) : kCMTimeInvalid;
    self.item.reversePlaybackEndTime = end >= 0 ? reader->toTime(start) : kCMTimeInvalid;
}

- (void)seek:(uint64_t)op to:(double)t tolerance:(double)tolerance {
    uint64_t g = gen;
    if (!self.item || !reader) return;
    CMTime tol = CMTimeMakeWithSeconds(tolerance, 90000);
    AVPlayerItem* item = self.item;
    [item seekToTime:reader->toTime(t) toleranceBefore:tol toleranceAfter:tol completionHandler:^(BOOL finished) {
        dispatch_async(dispatch_get_main_queue(), ^{
            if (g != self->gen || item != self.item) return;
            double at = seconds(item.currentTime);
            if (auto s = self->sink.lock()) s->onSeeked(g, op, finished, at >= 0 ? at : t);
        });
    }];
}

- (void)select:(uint64_t)op type:(TrackType)type track:(int32_t)track {
    AVMediaCharacteristic c = type == TrackType::Audio ? AVMediaCharacteristicAudible : AVMediaCharacteristicLegible;
    AVMediaSelectionGroup* group = reader ? [reader->asset mediaSelectionGroupForMediaCharacteristic:c] : nil;
    bool ok = group && self.item;
    if (ok && track < 0) {
        ok = group.allowsEmptySelection;
        if (ok) [self.item selectMediaOption:nil inMediaSelectionGroup:group];
    } else if (ok) {
        auto it = reader->options.find(track);
        ok = it != reader->options.end();
        if (ok) {
            [self.item selectMediaOption:it->second inMediaSelectionGroup:group];
            ok = [[self.item.currentMediaSelection selectedMediaOptionInMediaSelectionGroup:group] isEqual:it->second];
        }
    }
    uint64_t g = gen;
    dispatch_async(dispatch_get_main_queue(), ^{
        if (g != self->gen) return;
        if (auto s = self->sink.lock()) s->onTrack(g, op, ok);
    });
}

@end

namespace vid {

class MacPlayer : public IPlayer {
public:
    explicit MacPlayer(std::weak_ptr<IPlayerSink> sink) {
        auto b = box;  // blocks never capture the C++ object: it can be gone before they run
        dispatch_async(dispatch_get_main_queue(), ^{
            VIDPlayerCore* c = [VIDPlayerCore new];
            c->sink = sink;
            std::lock_guard<std::mutex> l(b->m);
            b->core = c;
        });
    }
    ~MacPlayer() override {
        auto b = box;
        dispatch_async(dispatch_get_main_queue(), ^{
            VIDPlayerCore* c;
            { std::lock_guard<std::mutex> l(b->m); c = b->core; b->core = nil; }
            ++c->gen;
            [c closeItem];
        });
    }
    AVPlayer* avPlayer() { return core().player; }

    void open(uint64_t gen, std::shared_ptr<IReader> r) override {
        auto reader = std::static_pointer_cast<MacReader>(r);
        with(^(VIDPlayerCore* c) { [c openReader:reader generation:gen]; });
    }
    void close() override {
        with(^(VIDPlayerCore* c) { ++c->gen; [c closeItem]; });
    }
    void describe(Media& m) override {  // on the main thread, from onOpened
        VIDPlayerCore* c = core();
        AVPlayerItem* i = c.item;
        if (!i) return;
        m.canReverse = i.canPlayReverse;
        m.canFastReverse = i.canPlayFastReverse;
        m.canSlowReverse = i.canPlaySlowReverse;
        m.canFast = i.canPlayFastForward;
        m.canSlow = i.canPlaySlowForward;
        if (!c->reader->remote) return;
        MediaInfo& info = m.info;
        double duration = seconds(i.duration);
        info.live = CMTIME_IS_INDEFINITE(i.duration);
        info.duration = info.live || duration < 0 ? -1 : duration;
        CMTimeRange window = i.seekableTimeRanges.lastObject.CMTimeRangeValue;
        // Live streams are treated as nonseekable: their window moves and is not a 0-based finite timeline.
        info.seekable = !info.live && i.seekableTimeRanges.count && seconds(CMTimeRangeGetEnd(window)) > 0;
        if (!info.width && i.presentationSize.width > 0) {
            info.width = info.encodedWidth = int32_t(std::lround(i.presentationSize.width));
            info.height = info.encodedHeight = int32_t(std::lround(i.presentationSize.height));
            info.hasVideo = true;
        }
        if (c->reader->asset.tracks.count == 0)
            for (AVPlayerItemTrack* t in i.tracks) {
                if ([t.assetTrack.mediaType isEqual:AVMediaTypeVideo]) info.hasVideo = true;
                if ([t.assetTrack.mediaType isEqual:AVMediaTypeAudio]) info.hasAudio = true;
            }
    }
    void play(double rate) override { with(^(VIDPlayerCore* c) { [c play:rate]; }); }
    void pause() override { with(^(VIDPlayerCore* c) { [c pausePlayer]; }); }
    void seek(uint64_t op, double t, double tol) override { with(^(VIDPlayerCore* c) { [c seek:op to:t tolerance:tol]; }); }
    void setBounds(double a, double b) override { with(^(VIDPlayerCore* c) { [c setBoundsFrom:a to:b]; }); }
    void setVolume(double v, bool muted) override { with(^(VIDPlayerCore* c) { c.player.volume = float(v); c.player.muted = muted; }); }
    void selectTrack(uint64_t op, TrackType type, int32_t id) override { with(^(VIDPlayerCore* c) { [c select:op type:type track:id]; }); }
    double time() override { AVPlayerItem* i = core().item; return i ? seconds(i.currentTime) : -1; }
    double bufferedEnd() override {
        AVPlayerItem* i = core().item;
        if (!i) return -1;
        CMTime now = i.currentTime;
        for (NSValue* v in i.loadedTimeRanges) {
            CMTimeRange r = v.CMTimeRangeValue;
            if (CMTimeRangeContainsTime(r, now) || CMTimeCompare(CMTimeRangeGetEnd(r), now) == 0) return seconds(CMTimeRangeGetEnd(r));
        }
        return -1;
    }
    ErrorInfo currentFrame(Image& out) override {
        @autoreleasepool {
            VIDPlayerCore* c = core();
            AVPlayerItemVideoOutput* o = c.output;
            AVPlayerItem* item = c.item;
            if (!o || !item) return {kUnsupported, "frame"};
            CMTime shown = kCMTimeInvalid;
            if (CVPixelBufferRef p = [o copyPixelBufferForItemTime:item.currentTime itemTimeForDisplay:&shown]) c.lastPixels = CFBridgingRelease(p);  // kept: it is offered once
            CVPixelBufferRef p = (__bridge CVPixelBufferRef)c.lastPixels;
            if (!p) return {kCaptureFailed, "frame"};
            CGImageRef image = nullptr;
            CIImage* ci = [CIImage imageWithCVPixelBuffer:p];
            image = [[CIContext context] createCGImage:ci fromRect:ci.extent];
            if (!image) return {kCaptureFailed, "frame"};
            ErrorInfo e = drawImage(image, int32_t(CGImageGetWidth(image)), int32_t(CGImageGetHeight(image)), out);
            CGImageRelease(image);
            out.time = seconds(item.currentTime);
            return e;
        }
    }

private:
    struct Box { std::mutex m; VIDPlayerCore* core = nil; };
    std::shared_ptr<Box> box = std::make_shared<Box>();
    VIDPlayerCore* core() { std::lock_guard<std::mutex> l(box->m); return box->core; }
    void with(void (^work)(VIDPlayerCore*)) {
        auto b = box;
        dispatch_async(dispatch_get_main_queue(), ^{
            VIDPlayerCore* c;
            { std::lock_guard<std::mutex> l(b->m); c = b->core; }
            if (c) work(c);
        });
    }
};

std::shared_ptr<IPlayer> createMacPlayer(std::weak_ptr<IPlayerSink> s) { return std::make_shared<MacPlayer>(std::move(s)); }
// Main thread only.
AVPlayer* avPlayerOf(const std::shared_ptr<IPlayer>& p) { return p ? static_cast<MacPlayer*>(p.get())->avPlayer() : nil; }

}  // namespace vid
