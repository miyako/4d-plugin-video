// Native checks on the generated fixtures. Each frame carries its number as a 12-bit bar code in the bottom quarter.
#include <mach/mach.h>
#include <sys/stat.h>
#include <sys/sysctl.h>

#include <random>

#include "../src/4d/Commands.gen.h"
#include "../src/core/Engine.h"
#import "../src/mac/Mac.h"
#include "Check.h"

using namespace vid;

static bool virtualMac() { int v = 0; size_t n = sizeof v; return sysctlbyname("kern.hv_vmm_present", &v, &n, nullptr, 0) == 0 && v; }
static std::string fixture(const char* n) { return std::string(FIXTURES "/") + n; }
static Env env() {
    static Env e{createMacBackend(), std::make_shared<WorkPool>(), [] { return std::chrono::duration<double>(SteadyClock::now().time_since_epoch()).count(); }};
    return e;
}
static bool pump(const std::function<bool()>& f, double limit = 8) {
    auto end = after(limit);
    while (!f()) {
        if (SteadyClock::now() > end) return false;
        @autoreleasepool { CFRunLoopRunInMode(kCFRunLoopDefaultMode, 0.002, false); }
    }
    return true;
}
static void wait(double s) { auto e = after(s); pump([&] { return SteadyClock::now() > e; }, s + 1); }

static int code(const Image& i, bool mirrored = false) {
    if (i.pixels.empty()) return -1;
    int n = 0;
    for (int b = 0; b < 12; ++b) {
        int x = int((b + 0.5) * i.width / 12), y = i.height * 7 / 8;
        if (mirrored) x = i.width - 1 - x;
        n = n << 1 | (i.pixels[size_t(y) * i.stride + size_t(x) * 4 + 1] > 127);
    }
    return n;
}

struct Silent {  // an opened offscreen session
    std::shared_ptr<Session> s = std::make_shared<Session>(env(), 1, 1, true, Settings{});
    int32_t error;
    explicit Silent(const char* name) { auto p = fixture(name); error = s->setSource({false, p, p}, {}); }
    ~Silent() { s->close(); }
    Image at(double t, int w = 0, int h = 0, int32_t* e = nullptr) {
        Image i;
        std::vector<uint8_t> art;
        int32_t r = s->frame(t, w, h, i, art);
        if (e) *e = r; else CHECK_EQ(r, 0);
        return i;
    }
    int number(double t) { Image i = at(t); return i.width ? code(i) : -1; }
};

// --- Inspection ---

TEST(read_corpus) {
    struct { const char* name; int error, w, h, rotation; const char *container, *video, *audio, *hdr; double duration; } rows[] = {
        {"numbered.mp4", 0, 640, 360, 0, "mp4", "h264", "aac", "", 10}, {"silent.mp4", 0, 640, 360, 0, "mp4", "h264", "", "", 3},
        {"rotated.mov", 0, 360, 640, 90, "mov", "h264", "", "", 2}, {"mirrored.mov", 0, 640, 360, 0, "mov", "h264", "", "", 2},
        {"anamorphic.mp4", 0, 853, 360, 0, "mp4", "h264", "", "", 2}, {"vfr.mp4", 0, 640, 360, 0, "mp4", "h264", "", "", 2.634},
        {"hevc_hlg.mov", 0, 640, 360, 0, "mov", "hevc", "", "hlg", 1}, {"prores.mov", 0, 640, 360, 0, "mov", "prores", "", "", 0.5},
        {"pcm.wav", 0, 0, 0, 0, "wav", "", "pcm", "", 2}, {"tagged.mp3", 0, 0, 0, 0, "mp3", "", "mp3", "", 3.024}, {"art.flac", 0, 0, 0, 0, "flac", "", "flac", "", 2},
        {"深い階層/ビデオ 🎬/東京 é.mp4", 0, 640, 360, 0, "mp4", "h264", "aac", "", 10},
        {"missing.mp4", 3}, {"empty.mp4", 4}, {"corrupt.mp4", 10}, {"text_named.mp4", 10}, {"vp9_opus.webm", 4}, {"h264.mkv", 4}, {"hls", 4}};
    for (auto& r : rows) {
        Silent s(r.name);
        if (s.error != r.error) std::printf("  %s: %s\n", r.name, toJson(toObject(s.s->lastError())).c_str());
        CHECK_EQ(s.error, r.error);
        auto m = s.s->media();
        if (!m) { CHECK_EQ(s.s->state(), State::Error); continue; }
        CHECK_EQ(m->info.width, r.w); CHECK_EQ(m->info.height, r.h); CHECK_EQ(m->info.rotation, r.rotation);
        CHECK_EQ(m->info.container, std::string(r.container)); CHECK_EQ(m->info.videoCodec, std::string(r.video)); CHECK_EQ(m->info.audioCodec, std::string(r.audio));
        CHECK_EQ(m->info.hdr, std::string(r.hdr)); CHECK(std::fabs(m->info.duration - r.duration) < 0.03);
        CHECK(m->info.seekable);
    }
}

TEST(read_tags_art_chapters) {
    for (auto name : {"tagged.mp3", "tagged.m4a", "art.flac"}) {
        Silent s(name);
        auto m = s.s->media();
        CHECK(m != nullptr);
        if (!m) continue;
        CHECK_EQ(m->tags.title, std::string("東京")); CHECK_EQ(m->tags.artist, std::string("Example 🎬"));
        CHECK_EQ(m->tags.track, 4); CHECK_EQ(m->tags.disc, 1); CHECK_EQ(m->tags.date, std::string("2026-05")); CHECK_EQ(m->tags.composer, std::string("Nobody"));
        CHECK(!m->tags.raw.empty());
        if (std::string(name) == "art.flac") continue;  // AVFoundation does not expose FLAC pictures
        CHECK(!m->artwork.empty());
        CHECK_EQ(s.at(0, 50, 50).width, 50);
    }
    Silent s("multilingual.mov");
    auto m = s.s->media();
    CHECK_EQ(m->chapters.size(), size_t(3)); CHECK_EQ(m->chapters[1].title, std::string("第二章")); CHECK_EQ(m->chapters[1].start, 2.0);
    CHECK_EQ(m->tracks.size(), size_t(4)); CHECK_EQ(m->tracks[1].language, std::string("en")); CHECK_EQ(m->tracks[2].language, std::string("ja"));
    CHECK(m->tracks[2].switchable);
}

TEST(read_denied_and_hfs) {
    std::string p = std::string(NSTemporaryDirectory().UTF8String) + "vid-denied.mp4";
    unlink(p.c_str());
    FILE* f = fopen(p.c_str(), "w"); fputs("x", f); fclose(f);
    chmod(p.c_str(), 0);
    auto s = std::make_shared<Session>(env(), 1, 1, true, Settings{});
    CHECK_EQ(s->setSource({false, p, p}, {}), 13);
    chmod(p.c_str(), 0600); unlink(p.c_str());
    NSURL* u = [NSURL fileURLWithPath:@(fixture("silent.mp4").c_str())];
    std::string hfs = utf8(CFBridgingRelease(CFURLCopyFileSystemPath((__bridge CFURLRef)u, kCFURLHFSPathStyle)));
    SourceDesc d;
    CHECK_EQ(parseSource(hfs, PathStyle::Mac, d), 0);
    CHECK_EQ(s->setSource(d, {}), 0);
    s->close();
}

// --- Frames ---

TEST(frame_exact_times) {
    Silent s("numbered.mp4");
    CHECK_EQ(s.number(0), 0); CHECK_EQ(s.number(1.01), 30); CHECK_EQ(s.number(1.0), 30); CHECK_EQ(s.number(0.9999), 29);
    CHECK_EQ(s.number(31 / 30.0), 31); CHECK_EQ(s.number(0.02), 0); CHECK_EQ(s.number(9.99), 299); CHECK_EQ(s.number(299 / 30.0 - 0.001), 298);
    std::mt19937 rnd(7);
    for (int i = 0; i < 25; ++i) { int n = int(rnd() % 300); CHECK_EQ(s.number(n / 30.0), n); CHECK_EQ(s.number((n + 0.6) / 30), n); }
    CHECK(std::fabs(s.at(1.01).time - 1) < 1e-6);
    int32_t e = 0;
    s.at(10, 0, 0, &e); CHECK_EQ(e, 8);
    s.at(10.5, 0, 0, &e); CHECK_EQ(e, 8);
    Image small = s.at(1.01, 320, 320);
    CHECK_EQ(small.width, 320); CHECK_EQ(small.height, 180); CHECK_EQ(code(small), 30);
}

TEST(frame_variable_rate) {
    Silent s("vfr.mp4");
    auto pts = [](int n) { return ((n / 2) * 400 + (n % 2) * 300) / 3000.0; };
    int count = 0;
    for (int n = 0; n < 39; ++n) {
        Image a = s.at(pts(n)), b = s.at((pts(n) + pts(n + 1)) / 2);
        if (code(a) != n || code(b) != n || std::fabs(a.time - pts(n)) > 1e-3) std::printf("  vfr %d: %d %d at %f, expected %f\n", n, code(a), code(b), a.time, pts(n));
        CHECK_EQ(code(a), n); CHECK_EQ(code(b), n);
        ++count;
    }
    CHECK_EQ(s.s->seek(0, 0), 0);
    for (int n = 1; n <= 10; ++n) { CHECK_EQ(s.s->step(1), 0); CHECK(std::fabs(s.s->time() - pts(n)) < 1e-3); CHECK_EQ(s.number(-1), n); }
    CHECK_EQ(s.s->step(-10), 0); CHECK_EQ(s.number(-1), 0); CHECK_EQ(s.s->step(-1), 8);
}

TEST(frame_step_long_gop) {
    Silent s("numbered.mp4");
    for (int n = 1; n <= 20; ++n) { CHECK_EQ(s.s->step(1), 0); CHECK_EQ(s.number(-1), n); }
    CHECK_EQ(s.s->step(279), 0); CHECK_EQ(s.number(-1), 299); CHECK_EQ(s.s->step(1), 8); CHECK_EQ(s.s->step(-299), 0); CHECK_EQ(s.number(-1), 0);
}

TEST(frame_orientation_and_color) {
    Silent r("rotated.mov");
    Image i = r.at(0.5);
    CHECK_EQ(i.width, 360); CHECK_EQ(i.height, 640);
    Silent m("mirrored.mov");
    Image k = m.at(0.5);
    CHECK(code(k) == 15 || code(k, true) == 15);
    std::printf("  mirrored: direct %d, mirrored %d\n", code(k), code(k, true));
    Silent a("anamorphic.mp4");
    CHECK_EQ(a.at(0.5).width, 853); CHECK_EQ(code(a.at(0.5)), 15);
    for (auto n : {"hevc_hlg.mov", "prores.mov", "av1.mp4", "mjpeg.avi"}) {
        Silent h(n);
        int32_t e = h.error;
        Image x;
        if (!e) x = h.at(0.4, 0, 0, &e);
        if (e) { ErrorInfo d; std::vector<uint8_t> art; h.s->frame(0.4, 0, 0, x, art, &d); std::printf("  %s: %s\n", n, toJson(toObject(d)).c_str()); CHECK(std::string(n) == "av1.mp4" || (virtualMac() && std::string(n) == "mjpeg.avi")); continue; }  // need decoders that not every Mac, or no virtual Mac, has
        int lo = 255, hi = 0;
        for (int b = 0; b < 12; ++b) { int v = x.pixels[size_t(x.height * 7 / 8) * x.stride + size_t((b + 0.5) * x.width / 12) * 4 + 1]; lo = std::min(lo, v); hi = std::max(hi, v); }
        std::printf("  %s: black %d white %d\n", n, lo, hi);
        CHECK_EQ(code(x), 12); CHECK(lo < 24); CHECK(hi > 200);
    }
}

// Against stills of another decoder: geometry exact, colors close. BT.709 and sRGB curves differ a little in the mid-tones.
TEST(frame_references) {
    const struct { const char *png, *media; double time; } all[] = {{"numbered-1.01", "numbered.mp4", 1.01}, {"rotated-0.5", "rotated.mov", 0.5}, {"anamorphic-0.5", "anamorphic.mp4", 0.5}, {"prores-0.4", "prores.mov", 0.4}};
    for (auto& r : all) {
        NSData* d = [NSData dataWithContentsOfFile:[@(FIXTURES "/../../CaptureReference/") stringByAppendingFormat:@"%s.png", r.png]];
        CHECK(d != nil);
        if (!d) continue;
        Image want;
        CHECK(!env().backend->decode({(const uint8_t*)d.bytes, (const uint8_t*)d.bytes + d.length}, 0, 0, want));
        Silent s(r.media);
        Image got = s.at(r.time);
        CHECK_EQ(got.width, want.width); CHECK_EQ(got.height, want.height);
        if (got.width != want.width || got.height != want.height) continue;
        double sum = 0;
        size_t far = 0, n = 0;
        for (int y = 0; y < got.height; ++y) for (int x = 0; x < got.width; ++x) for (int c = 0; c < 3; ++c, ++n) {
            int diff = std::abs(int(got.pixels[y * got.stride + x * 4 + c]) - int(want.pixels[y * want.stride + x * 4 + c]));
            sum += diff; far += diff > 40;
        }
        if (getenv("VID_DIFF")) {  // where the samples differ: one character per 20x20 block
            for (int y = 0; y < got.height; y += 20) { for (int x = 0; x < got.width; x += 20) { int m = 0; for (int j = y; j < std::min(y + 20, got.height); ++j) for (int i = x; i < std::min(x + 20, got.width); ++i) for (int c = 0; c < 3; ++c) m = std::max(m, std::abs(int(got.pixels[j * got.stride + i * 4 + c]) - int(want.pixels[j * want.stride + i * 4 + c]))); std::putchar(m > 40 ? '#' : m > 15 ? '+' : '.'); } std::putchar('\n'); }
            for (int x : {40, 120, 200, 280, 360, 440, 520, 600}) { auto* g = &got.pixels[40 * got.stride + x * 4]; auto* w = &want.pixels[40 * want.stride + x * 4]; std::printf("bar %d: %d %d %d / %d %d %d\n", x, g[2], g[1], g[0], w[2], w[1], w[0]); }
        }
        std::printf("  %s: mean difference %.1f of 255, %.2f%% of samples differ by more than 40\n", r.png, sum / n, 100.0 * far / n);
        CHECK(sum / n < 12); CHECK(100.0 * far / n < 2);
    }
}

TEST(frame_truncated_file) {
    Silent s("truncated.mp4");
    CHECK_EQ(s.number(0), 0);
    int32_t e = 0;
    s.at(9.5, 0, 0, &e);
    CHECK(e != 0);
}

TEST(frame_export) {
    Engine& engine = *new Engine(env());  // never destroyed: shutting it down would stop the pool the other tests share
    Arg token, path, t, f, src;
    token.number = std::get<double>(engine.call(1, cmd::NewOffscreenArea, {}).value.v);
    src.text = fixture("numbered.mp4");
    engine.call(1, cmd::SetSource, {token, src});
    path.text = std::string(NSTemporaryDirectory().UTF8String) + "vid-東京.png";
    t.number = 1.01;
    f.text = "PNG";
    unlink(path.text.c_str());
    auto save = [&] { return int(std::get<double>(engine.call(1, cmd::CaptureToFile, {token, path, t, f}).value.v)); };
    CHECK_EQ(save(), 0); CHECK_EQ(save(), 13);  // never replaces
    Image back;
    NSData* d = [NSData dataWithContentsOfFile:@(path.text.c_str())];
    CHECK(!env().backend->decode({(const uint8_t*)d.bytes, (const uint8_t*)d.bytes + d.length}, 0, 0, back));
    CHECK_EQ(code(back), 30); CHECK_EQ(back.width, 640);
    unlink(path.text.c_str());
    Arg own = path; own.text = src.text; path = own; CHECK_EQ(save(), 2);
    path.text = "/nonexistent-folder/x.png"; CHECK_EQ(save(), 13);
    int left = 0;
    for (NSString* n in [NSFileManager.defaultManager contentsOfDirectoryAtPath:NSTemporaryDirectory() error:nil]) left += [n hasPrefix:@".vid-"];
    CHECK_EQ(left, 0);
    engine.close(int(token.number));
}

TEST(frame_concurrent) {
    std::vector<std::thread> threads;
    std::atomic<int> bad{0};
    auto t0 = SteadyClock::now();
    for (int k = 0; k < 4; ++k) threads.emplace_back([&, k] {
        for (int i = 0; i < 10; ++i) { Silent s("numbered.mp4"); int n = (k * 53 + i * 29) % 300; if (s.number(n / 30.0) != n) ++bad; }
    });
    for (auto& t : threads) t.join();
    CHECK_EQ(bad.load(), 0);
    std::printf("  40 open+extract on 4 threads: %.0f ms\n", std::chrono::duration<double, std::milli>(SteadyClock::now() - t0).count());
}

// --- Playback ---

struct Live {
    std::shared_ptr<Session> s = std::make_shared<Session>(env(), 1, 1, false, Settings{});
    std::string log;
    std::vector<std::pair<std::string, double>> events;
    Live() { s->setEventMethod("m", 0); s->setMuted(true); }
    ~Live() { s->close(); }
    void open(const char* n, SourceOptions o = {}) { auto p = fixture(n); s->setSource({false, p, p}, o); }
    bool ready(const char* n, SourceOptions o = {}) { open(n, o); return pump([&] { drain(); return s->state() != State::Loading; }) && s->state() != State::Error; }
    void drain() { s->drain([&](auto&, const Event& e) { log += (log.empty() ? "" : " ") + e.name; auto t = std::get<double>(find(e.info, "time")->v); events.push_back({e.name, t}); return true; }); }
    bool until(State st, double limit = 8) { return pump([&] { drain(); return s->state() == st; }, limit); }
    bool saw(const char* name, double limit = 8) { return pump([&] { drain(); return log.find(name) != std::string::npos; }, limit); }
    std::string take() { drain(); return std::exchange(log, {}); }
};

TEST(play_baseline) {
    Live a;
    CHECK(a.ready("numbered.mp4"));
    CHECK_EQ(a.take(), std::string("ready"));
    CHECK_EQ(a.s->play(0), 0);
    CHECK(a.until(State::Playing));
    auto t0 = SteadyClock::now(); double m0 = a.s->time();
    wait(1);
    double drift = (a.s->time() - m0) - std::chrono::duration<double>(SteadyClock::now() - t0).count();
    std::printf("  clock drift over 1 s: %.1f ms\n", drift * 1000);
    CHECK(std::fabs(drift) < 0.1);
    a.s->pause(); wait(0.1);
    double held = a.s->time(); wait(0.3); CHECK_EQ(a.s->time(), held);
    CHECK_EQ(a.take(), std::string("play pause"));
    for (int i = 1; i <= 100; ++i) a.s->seek(i * 0.05, 0);
    CHECK(a.saw("seeked")); wait(0.2);
    CHECK_EQ(a.take(), std::string("seeked")); CHECK(std::fabs(a.s->time() - 5) < 1e-3);
    CHECK_EQ(a.s->step(1), 0); CHECK(a.saw("seeked")); CHECK(std::fabs(a.s->time() - 151 / 30.0) < 1e-3);
    Image i; std::vector<uint8_t> art;
    CHECK_EQ(a.s->frame(-1, 0, 0, i, art), 0); CHECK_EQ(code(i), 151);
    a.take();
    a.s->play(2); CHECK(a.until(State::Playing)); CHECK_EQ(a.s->rate(), 2.0);
    a.s->frame(1.01, 0, 0, i, art); CHECK_EQ(code(i), 30); CHECK_EQ(a.s->state(), State::Playing);  // capture leaves transport alone
    a.s->stop(); CHECK(a.until(State::Ready)); CHECK_EQ(a.s->time(), 0.0);
    CHECK_EQ(a.take(), std::string("play pause seeked"));
    a.s->clear(); CHECK_EQ(a.s->state(), State::Empty);
    CHECK(a.ready("silent.mp4")); CHECK_EQ(a.s->duration(), 3.0);
}

// A busy system can drop a play request without an error; pausing AVPlayer behind the session's back looks the same.
TEST(play_dropped_request) {
    Live a;
    CHECK(a.ready("numbered.mp4"));
    CHECK_EQ(a.s->play(1), 0);
    CHECK(a.until(State::Playing));
    AVPlayer* p = avPlayerOf(a.s->player());
    [p pause];
    CHECK(a.until(State::Buffering, 2));
    CHECK(a.until(State::Playing));
    CHECK(p.rate == 1);
    CHECK_EQ(a.s->pause(), 0);  // a wanted pause is never undone
    wait(0.8);
    CHECK_EQ(a.s->state(), State::Paused);
    CHECK(p.rate == 0);
}

TEST(play_start_time_autoplay_end) {
    Live a;
    SourceOptions o; o.autoplay = true; o.startTime = 2.5;
    CHECK(a.ready("silent.mp4", o));
    CHECK(std::fabs(a.s->time() - 2.5) < 0.1);
    CHECK(a.until(State::Ended)); wait(0.2);
    CHECK_EQ(a.take(), std::string("ready play ended")); CHECK_EQ(a.s->time(), 3.0);
    Image i; std::vector<uint8_t> art; a.s->frame(-1, 0, 0, i, art); CHECK_EQ(code(i), 89);
    a.s->play(0); CHECK(a.until(State::Playing)); CHECK(a.s->time() < 1);
}

TEST(play_range_and_reverse) {
    Live a;
    CHECK(a.ready("numbered.mp4"));
    CHECK_EQ(a.s->setRange(2, 2.5), 0);
    a.s->play(0); CHECK(a.until(State::Ended)); CHECK_EQ(a.s->time(), 2.5);
    CHECK_EQ(a.take(), std::string("ready play ended"));
    int32_t e = a.s->play(-1);
    std::printf("  reverse: %d\n", e);
    if (!e) { CHECK(a.until(State::Playing)); CHECK(a.until(State::Ended, 4)); CHECK_EQ(a.s->time(), 2.0); CHECK_EQ(a.take(), std::string("play ended")); }
    a.s->clearRange();
    for (double r : {0.25, 0.5, 1.5, 2.0, 4.0, -2.0, -0.5}) std::printf("  rate %g: %d\n", r, a.s->setRate(r));
    CHECK_EQ(a.s->setRate(0.5), 0); CHECK_EQ(a.s->setRate(2), 0);
}

TEST(play_tracks) {
    Live a;
    CHECK(a.ready("multilingual.mov"));
    a.take();
    a.s->play(0); CHECK(a.until(State::Playing));
    CHECK_EQ(a.s->selectTrack(2, 3), 0); CHECK(a.saw("trackChange"));
    int32_t id = 0; a.s->selectedTrack(2, id); CHECK_EQ(id, 3);
    CHECK_EQ(a.s->setSubtitlesVisible(true), 0); CHECK(pump([&] { return a.s->subtitlesVisible(); }));
    CHECK_EQ(a.s->setSubtitlesVisible(false), 0); CHECK(pump([&] { return !a.s->subtitlesVisible(); }));
    CHECK_EQ(a.s->state(), State::Playing);
    CHECK_EQ(a.s->seekToChapter(3), 0); CHECK(a.saw("seeked")); CHECK(std::fabs(a.s->time() - 4) < 0.2);
}

TEST(play_two_players) {
    Live a, b;
    CHECK(a.ready("numbered.mp4")); CHECK(b.ready("numbered.mp4"));
    a.s->setVolume(0.2); b.s->setVolume(0.9); b.s->seek(5, 0);
    a.s->play(0); b.s->play(0.5);
    CHECK(a.until(State::Playing)); CHECK(b.until(State::Playing));
    wait(0.5);
    CHECK(b.s->time() > 5); CHECK(a.s->time() < 3);
    CHECK_EQ(a.s->settings().volume, 0.2);
    b.s->close(); wait(0.2);
    CHECK_EQ(a.s->state(), State::Playing);
    double t = a.s->time(); wait(0.3); CHECK(a.s->time() > t);
}

TEST(play_audio_and_errors) {
    Live a;
    CHECK(a.ready("tagged.mp3")); a.s->play(0); CHECK(a.until(State::Playing)); CHECK_EQ(a.s->step(1), 11);
    CHECK(a.ready("pcm.wav")); a.s->seek(1.7, 0); a.s->play(0); CHECK(a.until(State::Ended));
    a.take();
    CHECK(!a.ready("vp9_opus.webm")); CHECK_EQ(a.take(), std::string("error")); CHECK_EQ(a.s->lastError().code, 4);
    a.open("numbered.mp4"); a.open("silent.mp4"); CHECK(a.until(State::Ready)); CHECK_EQ(a.s->duration(), 3.0); CHECK_EQ(a.take(), std::string("ready"));
}

// --- Network: run through media_server.py ---

static std::string url(const char* path) { const char* u = getenv("VID_TEST_URL"); return u ? std::string(u) + path : ""; }
struct Net : Live {
    bool load(const std::string& u, double timeout = 10) {
        SourceOptions o; o.timeout = timeout;
        s->setSource({true, u, u}, o);
        return pump([&] { drain(); return s->state() != State::Loading; }, timeout + 2) && s->state() == State::Ready;
    }
    void report(const char* name) { auto m = s->media(); std::printf("  %s: %s\n", name, m ? toJson(toObject(m->info)).c_str() : toJson(toObject(s->lastError())).c_str()); }
};
#define NEEDS_SERVER if (url("").empty()) { std::printf("  skipped: run through media_server.py\n"); return; }

TEST(net_progressive) {
    NEEDS_SERVER
    Net a;
    CHECK(a.load(url("/file/numbered.mp4"))); a.report("progressive");
    CHECK(std::fabs(a.s->duration() - 10) < 0.05); CHECK_EQ(a.s->media()->info.width, 640); CHECK(a.s->media()->info.seekable);
    a.s->seek(6, 0); CHECK(a.saw("seeked")); CHECK(std::fabs(a.s->time() - 6) < 0.05);
    a.s->play(0); CHECK(a.until(State::Playing)); CHECK(a.s->bufferedEnd() > 6);
    Image i; std::vector<uint8_t> art; ErrorInfo e;
    int32_t r = a.s->frame(1.01, 0, 0, i, art, &e); std::printf("  remote frame: %d %s\n", r, r ? toJson(toObject(e)).c_str() : std::to_string(code(i)).c_str());
    CHECK(r != 0 || code(i) == 30);
    Net b; CHECK(b.load(url("/redirect/silent.mp4"))); CHECK_EQ(b.s->duration(), 3.0);
    Net c; bool open = c.load(url("/norange/silent.mp4"), 5); std::printf("  no range support: %s, error %d\n", open ? "opens" : "fails", c.s->lastError().code);
}
TEST(net_failures) {
    NEEDS_SERVER
    Net a; CHECK(!a.load(url("/missing.mp4"))); a.report("404"); CHECK_EQ(a.s->state(), State::Error);
    Net b; CHECK(!b.load("http://127.0.0.1:1/x.mp4")); b.report("refused"); CHECK_EQ(b.s->lastError().code, 13);
    Net c; auto t0 = SteadyClock::now(); bool ok = c.load(url("/stall/numbered.mp4"), 2);
    if (ok) { std::printf("  stalled source opened from its first 60 KB\n"); c.s->play(0); CHECK(c.saw("buffering")); CHECK(c.s->time() < 10); CHECK_EQ(c.s->clear(), 0); }
    else { c.report("stall"); CHECK_EQ(c.s->lastError().code, 12); CHECK(SteadyClock::now() - t0 < std::chrono::seconds(4)); }
}
TEST(net_hls_vod) {
    NEEDS_SERVER
    Net a; CHECK(a.load(url("/hls/" HLS_NAME))); a.report("HLS VOD");
    CHECK(!a.s->media()->info.live); CHECK(a.s->duration() > 1); CHECK_EQ(a.s->media()->info.container, std::string("hls")); CHECK_EQ(a.s->media()->info.width, 640);
    a.s->play(0); CHECK(a.until(State::Playing)); a.s->seek(3, 0.1); CHECK(a.saw("seeked")); CHECK(a.s->time() > 2.5);
}
TEST(net_hls_live) {
    NEEDS_SERVER
    Net a; CHECK(a.load(url("/live/live.m3u8"), 15)); a.report("HLS live");
    if (a.s->state() != State::Ready) return;
    CHECK(a.s->media()->info.live); CHECK_EQ(a.s->duration(), -1.0); CHECK_EQ(a.s->seek(1, 0), 11); CHECK_EQ(a.s->setLoop(true), 11); CHECK_EQ(a.s->step(1), 11);
    a.s->play(0); CHECK(a.until(State::Playing, 15)); wait(1);
    Image i; std::vector<uint8_t> art; ErrorInfo e;
    int32_t r = a.s->frame(-1, 0, 0, i, art, &e); std::printf("  live frame %d, %dx%d, number %d\n", r, i.width, i.height, r ? -1 : code(i)); CHECK_EQ(r, 0);
    a.s->stop(); CHECK_EQ(a.s->state(), State::Paused);
}

// Prints docs/FORMAT-MATRIX.md rows from what really happens: mac_tests matrix_
TEST(matrix_all_fixtures) {
    std::printf("| Fixture | Container | Codecs | Open | Plays | Exact seek and frame | Tracks | Chapters | Title tag | Artwork | Error |\n|---|---|---|---|---|---|---|---|---|---|---|\n");
    for (auto n : {"numbered.mp4", "silent.mp4", "rotated.mov", "mirrored.mov", "anamorphic.mp4", "vfr.mp4", "hevc_hlg.mov", "prores.mov", "av1.mp4", "mjpeg.avi", "multilingual.mov", "tagged.m4a", "tagged.mp3", "art.flac", "pcm.wav",
                   "h264.mkv", "vp9_opus.webm", "mp4_named.txt", "text_named.mp4", "empty.mp4", "corrupt.mp4", "truncated.mp4", "missing.mp4"}) {
        Live a;
        std::string p = fixture(n);
        SourceOptions o; o.muted = true;
        a.s->setSource({false, p, p}, o);
        pump([&] { a.drain(); return a.s->state() != State::Loading; }, 15);
        bool open = a.s->state() == State::Ready, plays = false;
        ErrorInfo failure = a.s->lastError();
        std::string still = "no";
        auto m = a.s->media();
        if (open) {
            double d = a.s->duration(), t = d > 1 ? 0.5 : d / 2;
            a.s->play(0);
            plays = pump([&] { a.drain(); return a.s->time() > 0.1 || a.s->state() == State::Ended; }, 5);
            a.s->pause();
            Image i; std::vector<uint8_t> art; ErrorInfo e;
            a.s->seek(t, 0);
            bool sought = a.saw("seeked") && std::fabs(a.s->time() - t) < 0.001;
            still = !sought ? "no seek" : !m->info.hasVideo ? "seek; no video" : a.s->frame(t, 0, 0, i, art, &e) ? "frame error " + std::to_string(e.code) : "frame " + std::to_string(code(i));
        }
        int audio = 0, text = 0;
        if (m) for (auto& t : m->tracks) { audio += t.type == TrackType::Audio; text += t.type == TrackType::Subtitle; }
        std::printf("| `%s` | %s | %s | %s | %s | %s | %d audio, %d text | %zu | %s | %s | %s |\n", n, open ? m->info.container.c_str() : "", open ? (m->info.videoCodec + (m->info.hasVideo && m->info.hasAudio ? " + " : "") + m->info.audioCodec).c_str() : "",
                    open ? "yes" : "no", plays ? "yes" : "no", still.c_str(), audio, text, open ? m->chapters.size() : 0, open ? m->tags.title.c_str() : "", open && !m->artwork.empty() ? "yes" : "no",
                    open ? "" : (std::to_string(failure.code) + " (" + failure.nativeDomain + " " + failure.nativeCode + " " + failure.nativeMessage + ")").c_str());
    }
}

static size_t footprint() {
    task_vm_info_data_t i; mach_msg_type_number_t n = TASK_VM_INFO_COUNT;
    task_info(mach_task_self(), TASK_VM_INFO, (task_info_t)&i, &n);
    return size_t(i.phys_footprint);
}

TEST(play_open_close_100) {
    __weak AVPlayer* weak[100];
    size_t after20 = 0;
    for (int i = 0; i < 100; ++i) {
        @autoreleasepool {
            Live a;
            if (i % 3) { CHECK(a.ready("silent.mp4")); weak[i] = avPlayerOf(a.s->player()); a.s->play(0); if (i % 3 == 2) CHECK(a.until(State::Playing)); }
            else { a.open("numbered.mp4"); wait(0.002 * (i % 7)); weak[i] = avPlayerOf(a.s->player()); }
        }
        if (i == 19) { wait(0.3); after20 = footprint(); }
    }
    wait(1);
    int alive = 0;
    for (auto& w : weak) alive += w != nil;
    CHECK_EQ(alive, 0);
    double growth = (double(footprint()) - double(after20)) / 1048576;
    std::printf("  footprint growth over 80 cycles: %.1f MB (at 20: %.1f MB)\n", growth, double(after20) / 1048576);
    #if !__has_feature(address_sanitizer)  // it keeps freed memory on purpose
    CHECK(growth < 40);
#endif
   
}

TEST(loop_two_second_range_20_times) {
    Live a;
    a.s->setLoop(true);
    CHECK(a.ready("numbered.mp4"));
    CHECK_EQ(a.s->setRange(2, 4), 0);
    a.s->play(0); CHECK(a.until(State::Playing));
    AVPlayerItem* item = avPlayerOf(a.s->player()).currentItem;
    double last = a.s->time(), over = 0, lastWrap = 0, worst = 0, best = 1e9;
    int loops = 0;
    auto now = [] { return std::chrono::duration<double>(SteadyClock::now().time_since_epoch()).count(); };
    pump([&] {
        double t = seconds(item.currentTime);
        over = std::max(over, t - 4);
        if (t < last - 1) { ++loops; double n = now(); if (lastWrap) { double gap = n - lastWrap - 2; worst = std::max(worst, gap); best = std::min(best, gap); } lastWrap = n; }
        last = t;
        return loops >= 20;
    }, 50);
    CHECK_EQ(loops, 20);
    std::printf("  boundary overrun %.1f ms; gap per loop %.0f..%.0f ms\n", over * 1000, best * 1000, worst * 1000);
    CHECK(over < 0.05); CHECK(worst < 0.5);
    CHECK_EQ(a.take(), std::string("ready play"));
}

int main(int argc, char** argv) { @autoreleasepool { return runTests(argc, argv); } }
