// Native checks on the generated fixtures, on Windows. Each frame carries its number as a 12-bit bar code in the bottom quarter.
#include <random>

#include "../src/4d/Commands.gen.h"
#include "../src/core/Engine.h"
#include "../src/win/Win.h"
#include "Check.h"

#include <psapi.h>

using namespace vid;

#define DEEP "深い階層/\xe3\x83\x92""\xe3\x82\x99""\xe3\x83\x86""\xe3\x82\x99""\xe3\x82\xaa"" \xf0\x9f\x8e\xac""/東京 é.mp4"  // the folder name is stored with separate voicing marks, as macOS writes it

static std::string fixture(const char* n) {
    std::string s = std::string(FIXTURES "/") + n;
    for (char& c : s) if (c == '/') c = '\\';
    return s;
}
static std::string temporary(const char* n) { wchar_t b[MAX_PATH + 1]; GetTempPathW(MAX_PATH + 1, b); return narrow(b) + n; }
static std::vector<uint8_t> contents(const std::string& path) {
    std::vector<uint8_t> v;
    HANDLE f = CreateFileW(wide(path).c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    if (f == INVALID_HANDLE_VALUE) return v;
    v.resize(GetFileSize(f, nullptr));
    DWORD n = 0;
    if (!ReadFile(f, v.data(), DWORD(v.size()), &n, nullptr) || n != v.size()) v.clear();
    CloseHandle(f);
    return v;
}

// The tests' main thread plays the part of 4D's interface thread: it owns the windows and pumps messages.
static DWORD uiThread = 0;
static void onWindowThread(HWND, std::function<void()> fn) { CHECK_EQ(GetCurrentThreadId(), uiThread); fn(); }
static Env env() {
    static Env e{createWinBackend(onWindowThread), std::make_shared<WorkPool>(), [] { return std::chrono::duration<double>(SteadyClock::now().time_since_epoch()).count(); }};
    return e;
}
// A codec of the Microsoft Store that this system does not have. Opening such a file must then give error 6, and nothing else.
static bool lacks(const char* codec) {
    static const std::vector<std::string> missing = env().backend->capabilities().missingExtensions;
    for (auto& m : missing) if (m.find(codec) != std::string::npos) return true;
    return false;
}
// GitHub's virtual machines took 2.3 s to open a clip. Only time limits depend on this; other computers keep the strict ones.
static bool hosted() { return getenv("GITHUB_ACTIONS") != nullptr; }
static bool pump(const std::function<bool()>& f, double limit = 8) {
    auto end = after(limit);
    while (!f()) {
        if (SteadyClock::now() > end) return false;
        MSG m;
        while (PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageW(&m); }
        MsgWaitForMultipleObjects(0, nullptr, FALSE, 2, QS_ALLINPUT);
    }
    return true;
}
static void wait(double s) { auto e = after(s); pump([&] { return SteadyClock::now() > e; }, s + 1); }

static int code(const Image& i, bool mirrored = false) {
    if (!i.width) return -1;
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
    explicit Silent(const std::string& name, bool full = false) { auto p = full ? name : fixture(name.c_str()); error = s->setSource({false, p, p}, {}); }
    ~Silent() { s->close(); }
    Image at(double t, int w = 0, int h = 0, int32_t* e = nullptr) {
        Image i;
        std::vector<uint8_t> art;
        ErrorInfo d;
        int32_t r = s->frame(t, w, h, i, art, &d);
        if (e) *e = r; else { CHECK_EQ(r, 0); if (r) std::printf("  at %g: %s\n", t, toJson(toObject(d)).c_str()); }
        return i;
    }
    int number(double t) { return code(at(t)); }
};

// --- Inspection ---

TEST(read_capabilities) { std::printf("  %s\n", toJson(toObject(env().backend->capabilities())).c_str()); CHECK(env().backend->capabilities().available); }

TEST(read_corpus) {
    struct { const char* name; int error, w, h, rotation; const char *container, *video, *audio, *hdr; double duration; } rows[] = {
        {"numbered.mp4", 0, 640, 360, 0, "mp4", "h264", "aac", "", 10}, {"silent.mp4", 0, 640, 360, 0, "mp4", "h264", "", "", 3},
        {"rotated.mov", 0, 360, 640, 90, "mov", "h264", "", "", 2}, {"mirrored.mov", 0, 640, 360, 0, "mov", "h264", "", "", 2},
        {"anamorphic.mp4", 0, 853, 360, 0, "mp4", "h264", "", "", 2}, {"vfr.mp4", 0, 640, 360, 0, "mp4", "h264", "", "", 2.634},
        {"pcm.wav", 0, 0, 0, 0, "wav", "", "pcm", "", 2}, {"tagged.mp3", 0, 0, 0, 0, "mp3", "", "mp3", "", 3.024}, {"art.flac", 0, 0, 0, 0, "flac", "", "flac", "", 2},
        {DEEP, 0, 640, 360, 0, "mp4", "h264", "aac", "", 10},
        {"missing.mp4", 3}, {"empty.mp4", 4}, {"corrupt.mp4", 4}, {"text_named.mp4", 4}, {"prores.mov", 5}, {"vp9_opus.webm", lacks("VP9") ? 6 : 5}, {"hls", 13}};
    for (auto& r : rows) {
        Silent s(r.name);
        auto m = s.s->media();
        if (s.error != r.error || m) std::printf("  %s: %s\n", r.name, m ? toJson(toObject(m->info)).c_str() : toJson(toObject(s.s->lastError())).c_str());
        CHECK_EQ(s.error, r.error);
        if (!m) { CHECK_EQ(s.s->state(), State::Error); continue; }
        CHECK_EQ(m->info.width, r.w); CHECK_EQ(m->info.height, r.h); CHECK_EQ(m->info.rotation, r.rotation);
        CHECK_EQ(m->info.container, std::string(r.container)); CHECK_EQ(m->info.videoCodec, std::string(r.video)); CHECK_EQ(m->info.audioCodec, std::string(r.audio));
        CHECK_EQ(m->info.hdr, std::string(r.hdr)); CHECK(std::fabs(m->info.duration - r.duration) < 0.05);
        CHECK(m->info.seekable);
    }
}

TEST(read_tags_art_tracks) {
    for (auto name : {"tagged.mp3", "tagged.m4a", "art.flac"}) {
        Silent s(name);
        auto m = s.s->media();
        CHECK(m != nullptr);
        if (!m) continue;
        std::printf("  %s: %s artwork %zu\n", name, toJson(toObject(m->tags)).c_str(), m->artwork.size());
        CHECK_EQ(m->tags.title, std::string("東京")); CHECK_EQ(m->tags.artist, std::string("Example 🎬"));
        CHECK_EQ(m->tags.track, 4); CHECK_EQ(m->tags.composer, std::string("Nobody"));
        CHECK(!m->tags.raw.empty()); CHECK_EQ(m->tags.date.substr(0, 4), std::string("2026"));
        CHECK(!m->artwork.empty());
        if (!m->artwork.empty()) CHECK_EQ(s.at(0, 50, 50).width, 50);
    }
    Silent s("multilingual.mov");
    auto m = s.s->media();
    CHECK(m != nullptr);
    if (!m) return;
    std::printf("  %s\n", toJson(toArray(m->tracks)).c_str());
    CHECK(!m->chaptersKnown); CHECK(m->artwork.empty());  // not the thumbnail that the shell would make
    CHECK_EQ(m->tracks.size(), size_t(3)); std::string languages;
    for (auto& t : m->tracks) { languages += t.language; CHECK_EQ(t.switchable, t.type == TrackType::Audio); }
    CHECK(languages == "jaen" || languages == "enja");  // the order is Media Foundation's
}

// A file that another program holds open exclusively, names that a URL would misread, and a path longer than MAX_PATH.
TEST(read_locked_and_odd_paths) {
    std::string p = temporary("vid 100% #1?.mp4");
    p.erase(std::find(p.begin(), p.end(), '?'));
    CopyFileW(wide(fixture("silent.mp4")).c_str(), wide(p).c_str(), FALSE);
    { Silent s(p, true); CHECK_EQ(s.error, 0); CHECK_EQ(s.number(1.01), 30); }
    std::string slashes = p;
    for (char& c : slashes) if (c == '\\') c = '/';
    { Silent s(slashes, true); CHECK_EQ(s.error, 0); }
    HANDLE h = CreateFileW(wide(p).c_str(), GENERIC_READ, 0, nullptr, OPEN_EXISTING, 0, nullptr);
    { Silent s(p, true); CHECK_EQ(s.error, 13); }
    CloseHandle(h);
    DeleteFileW(wide(p).c_str());

    std::string dir = temporary("vid-deep"), part = "\\" + std::string(100, 'd');
    std::vector<std::string> made = {dir, dir + part, dir + part + part, dir + part + part + part};
    for (auto& d : made) CreateDirectoryW(wide("\\\\?\\" + d).c_str(), nullptr);
    std::string deep = made.back() + "\\東京.mp4";
    CHECK(CopyFileW(wide(fixture("silent.mp4")).c_str(), wide("\\\\?\\" + deep).c_str(), FALSE));
    { Silent s(deep, true); CHECK_EQ(s.error, 0); if (!s.error) CHECK_EQ(s.number(1.01), 30); else std::printf("  deep: %s\n", toJson(toObject(s.s->lastError())).c_str()); }
    { Silent s("\\\\?\\" + deep, true); CHECK_EQ(s.error, 0); }
    DeleteFileW(wide("\\\\?\\" + deep).c_str());
    for (size_t i = made.size(); i--;) RemoveDirectoryW(wide("\\\\?\\" + made[i]).c_str());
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
    Image box = s.at(1.01, 320, 320);
    CHECK_EQ(box.width, 320); CHECK_EQ(box.height, 180); CHECK_EQ(code(box), 30);
}

TEST(frame_variable_rate) {
    Silent s("vfr.mp4");
    auto pts = [](int n) { return ((n / 2) * 400 + (n % 2) * 300) / 3000.0; };
    for (int n = 0; n < 39; ++n) {
        Image a = s.at(pts(n)), b = s.at((pts(n) + pts(n + 1)) / 2);
        if (code(a) != n || code(b) != n || std::fabs(a.time - pts(n)) > 1e-3) std::printf("  vfr %d: %d %d at %f, expected %f\n", n, code(a), code(b), a.time, pts(n));
        CHECK_EQ(code(a), n); CHECK_EQ(code(b), n);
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

// Against stills of another decoder: geometry exact, colors close.
TEST(frame_references) {
    const struct { const char *png, *media; double time; } all[] = {{"numbered-1.01", "numbered.mp4", 1.01}, {"rotated-0.5", "rotated.mov", 0.5}, {"anamorphic-0.5", "anamorphic.mp4", 0.5}};
    for (auto& r : all) {
        Image want;
        CHECK(!env().backend->decode(contents(fixture((std::string("../../CaptureReference/") + r.png + ".png").c_str())), 0, 0, want));
        Silent s(r.media);
        Image got = s.at(r.time);
        CHECK_EQ(got.width, want.width); CHECK_EQ(got.height, want.height);
        if (got.width != want.width || got.height != want.height) continue;
        double sum = 0;
        size_t far_ = 0, n = 0;
        for (int y = 0; y < got.height; ++y) for (int x = 0; x < got.width; ++x) for (int c = 0; c < 3; ++c, ++n) {
            int diff = std::abs(int(got.pixels[y * got.stride + x * 4 + c]) - int(want.pixels[y * want.stride + x * 4 + c]));
            sum += diff; far_ += diff > 40;
        }
        std::printf("  %s: mean difference %.1f of 255, %.2f%% of samples differ by more than 40\n", r.png, sum / double(n), 100.0 * double(far_) / double(n));
        CHECK(sum / double(n) < 12); CHECK(100.0 * double(far_) / double(n) < 2);
    }
    Silent m("mirrored.mov");
    Image k = m.at(0.5);
    std::printf("  mirrored: direct %d, mirrored %d\n", code(k), code(k, true));
}

TEST(frame_truncated_file) {
    Silent s("truncated.mp4");
    if (s.error) { std::printf("  refused: %s\n", toJson(toObject(s.s->lastError())).c_str()); return; }
    CHECK_EQ(s.number(0), 0);
    int32_t e = 0;
    Image i = s.at(9.5, 0, 0, &e);
    CHECK(e != 0);
}

TEST(frame_export) {
    Engine& engine = *new Engine(env());  // never destroyed: shutting it down would stop the pool the other tests share
    Arg token, path, t, f, src;
    token.number = std::get<double>(engine.call(1, cmd::NewOffscreenArea, {}).value.v);
    src.text = fixture("numbered.mp4");
    engine.call(1, cmd::SetSource, {token, src});
    path.text = temporary("vid-東京.png");
    t.number = 1.01;
    f.text = "PNG";
    DeleteFileW(wide(path.text).c_str());
    auto save = [&] { return int(std::get<double>(engine.call(1, cmd::CaptureToFile, {token, path, t, f}).value.v)); };
    CHECK_EQ(save(), 0); CHECK_EQ(save(), 13);  // never replaces
    Image back;
    CHECK(!env().backend->decode(contents(path.text), 0, 0, back));
    CHECK_EQ(code(back), 30); CHECK_EQ(back.width, 640);
    DeleteFileW(wide(path.text).c_str());
    f.text = "jpeg"; path.text = temporary("vid-東京.jpg");
    DeleteFileW(wide(path.text).c_str());
    CHECK_EQ(save(), 0);
    CHECK(!env().backend->decode(contents(path.text), 0, 0, back)); CHECK_EQ(code(back), 30);
    DeleteFileW(wide(path.text).c_str());
    path.text = src.text; CHECK_EQ(save(), 2);
    path.text = "C:\\nonexistent-folder\\x.jpg"; CHECK_EQ(save(), 13);
    WIN32_FIND_DATAW d;
    HANDLE h = FindFirstFileW(wide(temporary(".vid-*")).c_str(), &d);
    CHECK(h == INVALID_HANDLE_VALUE);
    if (h != INVALID_HANDLE_VALUE) FindClose(h);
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
    Live() { s->setEventMethod("m", 0); s->setMuted(true); }
    ~Live() { s->close(); }
    void open(const char* n, SourceOptions o = {}) { auto p = fixture(n); s->setSource({false, p, p}, o); }
    bool ready(const char* n, SourceOptions o = {}) { open(n, o); return pump([&] { drain(); return s->state() != State::Loading; }) && s->state() != State::Error; }
    void drain() { s->drain([&](auto&, const Event& e) { log += (log.empty() ? "" : " ") + e.name; return true; }); }
    bool until(State st, double limit = 8) { return pump([&] { drain(); return s->state() == st; }, limit); }
    bool saw(const char* name, double limit = 8) { return pump([&] { drain(); return log.find(name) != std::string::npos; }, limit); }
    std::string take() { drain(); return std::exchange(log, {}); }
    int current() { Image i; std::vector<uint8_t> art; return s->frame(-1, 0, 0, i, art) ? -1 : code(i); }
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
    CHECK(std::fabs(drift) < 0.2);  // the sound device sets the pace; play_clock_rate is the strict check
    a.s->pause(); wait(0.1);
    double held = a.s->time(); wait(0.3); CHECK_EQ(a.s->time(), held);
    CHECK_EQ(a.take(), std::string("play pause"));
    for (int i = 1; i <= 100; ++i) a.s->seek(i * 0.05, 0);
    CHECK(a.saw("seeked")); wait(0.2);
    CHECK_EQ(a.take(), std::string("seeked")); CHECK(std::fabs(a.s->time() - 5) < 1e-3);
    CHECK_EQ(a.s->step(1), 0); CHECK(a.saw("seeked")); CHECK(std::fabs(a.s->time() - 151 / 30.0) < 1e-3);
    CHECK_EQ(a.current(), 151);
    a.take();
    Image i; std::vector<uint8_t> art;
    a.s->play(2); CHECK(a.until(State::Playing)); CHECK_EQ(a.s->rate(), 2.0);
    a.s->frame(1.01, 0, 0, i, art); CHECK_EQ(code(i), 30); CHECK_EQ(a.s->state(), State::Playing);  // capture leaves transport alone
    a.s->stop(); CHECK(a.until(State::Ready)); CHECK_EQ(a.s->time(), 0.0);
    CHECK_EQ(a.take(), std::string("play pause seeked"));
    a.s->clear(); CHECK_EQ(a.s->state(), State::Empty);
    CHECK(a.ready("silent.mp4")); CHECK(std::fabs(a.s->duration() - 3) < 1e-3);
}

// The engine follows the sound device's clock when there is sound, so the two rows tell a wrong device clock from a wrong player.
TEST(play_clock_rate) {
    for (const char* n : {"silent.mp4", "numbered.mp4"}) {
        Live a;
        a.s->setLoop(false);
        CHECK(a.ready(n)); a.s->play(0); CHECK(a.until(State::Playing)); wait(0.3);
        auto t0 = SteadyClock::now(); double m0 = a.s->time(); wait(2);
        double speed = (a.s->time() - m0) / std::chrono::duration<double>(SteadyClock::now() - t0).count();
        std::printf("  %s: %.3f of real time\n", n, speed);
        if (std::string(n) == "silent.mp4") CHECK(std::fabs(speed - 1) < 0.02);
    }
}

TEST(play_start_time_autoplay_end) {
    Live a;
    SourceOptions o; o.autoplay = true; o.startTime = 2.5;
    CHECK(a.ready("silent.mp4", o));
    CHECK(std::fabs(a.s->time() - 2.5) < 0.1);
    CHECK(a.until(State::Ended)); wait(0.2);
    CHECK_EQ(a.take(), std::string("ready play ended")); CHECK_EQ(a.s->time(), a.s->duration());
    CHECK_EQ(a.current(), 89);
    a.s->play(0); CHECK(a.until(State::Playing)); CHECK(a.s->time() < 1);
}

TEST(play_range_and_rates) {
    Live a;
    CHECK(a.ready("numbered.mp4"));
    CHECK_EQ(a.s->setRange(2, 2.5), 0);
    a.s->play(0); CHECK(a.until(State::Ended)); CHECK_EQ(a.s->time(), 2.5);
    CHECK_EQ(a.take(), std::string("ready play ended"));
    CHECK_EQ(a.current(), 74);
    int32_t e = a.s->play(-1);
    std::printf("  reverse: %d\n", e);
    if (!e) { CHECK(a.until(State::Playing)); CHECK(a.until(State::Ended, 4)); CHECK_EQ(a.s->time(), 2.0); CHECK_EQ(a.take(), std::string("play ended")); }
    a.s->clearRange();
    for (double r : {0.25, 0.5, 1.5, 2.0, 4.0, -2.0, -0.5}) std::printf("  rate %g: %d\n", r, a.s->setRate(r));
    for (double r : {0.5, 2.0}) {
        a.take(); CHECK_EQ(a.s->seek(1, 0), 0); CHECK(a.saw("seeked"));
        CHECK_EQ(a.s->play(r), 0); CHECK(a.until(State::Playing)); wait(0.2);
        auto t0 = SteadyClock::now(); double m0 = a.s->time(); wait(1);
        double speed = (a.s->time() - m0) / std::chrono::duration<double>(SteadyClock::now() - t0).count();
        std::printf("  measured speed at %g: %.3f\n", r, speed); CHECK(std::fabs(speed - r) < 0.2 * r);
        a.s->pause();
    }
}

TEST(play_tracks) {
    Live a;
    CHECK(a.ready("multilingual.mov"));
    a.take();
    a.s->play(0); CHECK(a.until(State::Playing));
    int32_t id = 0, other = 0; a.s->selectedTrack(2, id);
    for (auto& t : a.s->tracks()) if (t.type == TrackType::Audio && t.id != id) other = t.id;
    CHECK_EQ(a.s->selectTrack(2, other), 0);
    if (!a.saw("trackChange", 4)) { CHECK(!"no trackChange"); return; }
    a.s->selectedTrack(2, id); CHECK_EQ(id, other);
    CHECK_EQ(a.s->state(), State::Playing);
    double t = a.s->time(); wait(0.5); CHECK(a.s->time() > t + 0.2);
    int32_t first = 0;
    for (auto& t : a.s->tracks()) if (t.type == TrackType::Audio && t.id != other) first = t.id;
    a.take();
    a.s->selectTrack(2, first); a.s->seek(3, 0); a.s->pause();  // calls made while the engine is switching still count
    CHECK(a.saw("trackChange")); CHECK(a.saw("seeked")); CHECK_EQ(a.s->state(), State::Paused); CHECK(std::fabs(a.s->time() - 3) < 1e-3); CHECK_EQ(a.current(), 90);
    for (int k = 0; k < 10; ++k) {
        auto t0 = SteadyClock::now();
        CHECK_EQ(a.s->selectTrack(2, k % 2 ? first : other), 0);
        bool changed = a.saw("trackChange");
        if (!changed) {  // tell a refused change from a late one, and leave the other tests their time
            std::printf("  change %d: state %d, time %.3f, events '%s', last error %s\n", k, int(a.s->state()), a.s->time(), a.log.c_str(), toJson(toObject(a.s->lastError())).c_str());
            bool late = a.saw("trackChange", 12);
            std::printf("  change %d: %s after %.1f s\n", k, late ? "arrived" : "still missing", std::chrono::duration<double>(SteadyClock::now() - t0).count());
        }
        CHECK(changed);
        if (!changed) return;
        a.take();
        if (k == 4) a.s->play(0);
    }
    CHECK_EQ(a.s->setSubtitlesVisible(true), 11); CHECK_EQ(a.s->seekToChapter(1), 11);
}

struct Faulty { explicit Faulty(int f) { gFaults = f; } ~Faulty() { gFaults = 0; } };

// A computer without a playback device, as servers and remote desktops can be. The engine alone waits two seconds and refuses audio files.
TEST(play_without_sound_device) {
    Faulty none(kFaultNoSound);
    Live a;
    auto t0 = SteadyClock::now();
    CHECK(a.ready("multilingual.mov"));
    double ms = std::chrono::duration<double, std::milli>(SteadyClock::now() - t0).count();
    std::printf("  video ready after %.0f ms\n", ms);
    CHECK(ms < 1800);
    CHECK(a.s->media()->info.hasAudio);
    std::vector<int32_t> ids;
    for (auto& t : a.s->tracks()) if (t.type == TrackType::Audio) ids.push_back(t.id);
    CHECK_EQ(ids.size(), size_t(2));
    a.s->seek(1.01, 0); CHECK(a.saw("seeked")); a.take();
    for (int k = 0; k < 4; ++k) {
        if (k == 2) { a.s->play(0); CHECK(a.until(State::Playing)); }
        int32_t want = ids[size_t((k + 1) % 2)], id = 0;
        CHECK_EQ(a.s->selectTrack(2, want), 0); CHECK(a.saw("trackChange")); a.take();
        a.s->selectedTrack(2, id); CHECK_EQ(id, want);
    }
    double t = a.s->time(); wait(0.5); CHECK(a.s->time() > t + 0.3);
    loseDevice(a.s->player()); wait(1); CHECK_EQ(a.s->state(), State::Playing); CHECK(a.s->time() > t + 0.5);

    CHECK(a.ready("tagged.mp3")); CHECK(a.s->media()->info.hasAudio); CHECK(!a.s->media()->info.hasVideo);
    CHECK_EQ(a.s->time(), 0.0);
    a.s->play(0); CHECK(a.until(State::Playing));
    wait(0.5); t = a.s->time(); CHECK(t > 0.4); CHECK(t < 0.9);
    a.s->pause(); wait(0.1); t = a.s->time(); wait(0.2); CHECK_EQ(a.s->time(), t);
    a.take(); a.s->seek(2, 0); CHECK(a.saw("seeked")); CHECK_EQ(a.s->time(), 2.0); CHECK_EQ(a.s->state(), State::Paused);
    a.s->play(0); CHECK(a.until(State::Ended, 4)); CHECK(std::fabs(a.s->time() - a.s->duration()) < 1e-3);
    a.s->play(0); CHECK(a.until(State::Playing)); CHECK(a.s->time() < 0.5);  // again from the start
    CHECK_EQ(a.s->setRate(2), 0); wait(0.1); t = a.s->time(); wait(0.5); CHECK(std::fabs(a.s->time() - t - 1) < 0.25);
    CHECK_EQ(a.s->setRate(1), 0); CHECK_EQ(a.s->setRange(0.5, 1), 0); a.s->seek(0.5, 0);
    CHECK(a.until(State::Ended, 4)); CHECK(std::fabs(a.s->time() - 1) < 1e-3);
    a.s->setLoop(true); a.s->play(0); wait(1.3); CHECK_EQ(a.s->state(), State::Playing); CHECK(a.s->time() < 1.01);
}

// A restored engine that needs longer than usual: the paused player has to keep asking for frames, or its seek never completes.
TEST(play_slow_restore_while_paused) {
    Faulty slow(kFaultSlowRestore);
    Live a;
    CHECK(a.ready("multilingual.mov"));
    a.s->seek(1.01, 0); CHECK(a.saw("seeked")); wait(0.3); a.take();
    int32_t id = 0, other = 0; a.s->selectedTrack(2, id);
    for (auto& t : a.s->tracks()) if (t.type == TrackType::Audio && t.id != id) other = t.id;
    CHECK_EQ(a.s->selectTrack(2, other), 0);
    CHECK(a.saw("trackChange")); CHECK_EQ(a.s->state(), State::Paused);
    CHECK(pump([&] { return a.current() == 30; }, 3));
    CHECK(a.ready("numbered.mp4")); a.s->seek(3.01, 0); CHECK(a.saw("seeked")); wait(0.3); a.take();
    loseDevice(a.s->player()); wait(0.1); a.s->seek(2.01, 0);
    CHECK(a.saw("seeked")); CHECK_EQ(a.s->state(), State::Paused); CHECK(pump([&] { return a.current() == 60; }, 3));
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
    CHECK(!a.ready("corrupt.mp4")); CHECK_EQ(a.take(), std::string("error")); CHECK_EQ(a.s->lastError().code, 4);
    a.open("numbered.mp4"); a.open("silent.mp4"); CHECK(a.until(State::Ready)); CHECK(std::fabs(a.s->duration() - 3) < 1e-3); CHECK_EQ(a.take(), std::string("ready"));
}

TEST(play_device_loss) {
    Live a;
    CHECK(a.ready("numbered.mp4")); a.s->seek(3, 0); a.s->play(0); CHECK(a.until(State::Playing)); wait(0.3);
    a.take();
    double t = a.s->time();
    loseDevice(a.s->player());
    wait(1.5);
    std::printf("  before %.3f, 1.5 s later %.3f, events \"%s\"\n", t, a.s->time(), a.log.c_str());
    CHECK_EQ(a.s->state(), State::Playing); CHECK(a.s->time() > t + 0.3); CHECK(a.s->time() < t + 1.7);
    a.s->pause(); wait(0.1); CHECK(a.current() > 90);
    a.s->play(0); a.until(State::Playing); a.take();
    loseDevice(a.s->player());  // one recovery per source
    CHECK(a.until(State::Error)); CHECK_EQ(a.take(), std::string("error"));
}

// --- Surface: a real window; the picture is read back from the screen's composition ---

struct Host {
    HWND w;
    Host(int cx = 800, int cy = 600) {
        static const ATOM k = [] { WNDCLASSW c = {}; c.lpfnWndProc = DefWindowProcW; c.hInstance = GetModuleHandleW(nullptr); c.lpszClassName = L"VIDTestHost"; c.hbrBackground = HBRUSH(COLOR_WINDOW + 1); return RegisterClassW(&c); }();
        (void)k;
        w = CreateWindowExW(WS_EX_TOPMOST | WS_EX_NOACTIVATE, L"VIDTestHost", L"Video test", WS_POPUP, 40, 40, cx, cy, nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
        ShowWindow(w, SW_SHOWNOACTIVATE);
    }
    ~Host() { if (IsWindow(w)) DestroyWindow(w); wait(0.05); }
    static Image grab(HWND of) {
        RECT r; GetClientRect(of, &r);
        Image i; i.width = r.right; i.height = r.bottom; i.stride = size_t(i.width) * 4; i.pixels.resize(i.stride * size_t(i.height));
        HDC s = GetDC(nullptr), m = CreateCompatibleDC(s);
        BITMAPINFO b = {}; b.bmiHeader = {sizeof(BITMAPINFOHEADER), r.right, -r.bottom, 1, 32, BI_RGB};
        void* bits = nullptr; HBITMAP h = CreateDIBSection(s, &b, DIB_RGB_COLORS, &bits, nullptr, 0);
        HGDIOBJ old = SelectObject(m, h);
        PrintWindow(of, m, PW_CLIENTONLY | 2 /* PW_RENDERFULLCONTENT: includes swap chains */);
        GdiFlush(); memcpy(i.pixels.data(), bits, i.pixels.size());
        SelectObject(m, old); DeleteObject(h); DeleteDC(m); ReleaseDC(nullptr, s);
        return i;
    }
    Image grab() { return grab(w); }
};
static Image cut(const Image& i, int l, int t, int w, int h) {
    Image o; o.width = w; o.height = h; o.stride = size_t(w) * 4; o.pixels.resize(o.stride * size_t(h));
    for (int y = 0; y < h; ++y) memcpy(&o.pixels[size_t(y) * o.stride], &i.pixels[size_t(t + y) * i.stride + size_t(l) * 4], o.stride);
    return o;
}
static uint32_t pixel(const Image& i, int x, int y) { const uint8_t* p = &i.pixels[size_t(y) * i.stride + size_t(x) * 4]; return uint32_t(p[2]) << 16 | uint32_t(p[1]) << 8 | p[0]; }
struct Shown : Live {
    Host host;
    Shown() { s->attachSurface(env().backend->createSurface(host.w, s, s->player())); }
    void place(RectD a, RectD v, bool on = true) { Layout l; l.area = a; l.visible = v; l.shown = on; s->setLayout(l); }
    void place(RectD a) { place(a, a); }
    HWND child() { return FindWindowExW(host.w, nullptr, L"VIDVideoSurface", nullptr); }
};

TEST(surface_modes_clip_and_hide) {
    Shown a;
    a.s->setBackground(0x203040);
    a.place({20, 30, 640, 400});
    wait(0.3);
    CHECK_EQ(pixel(a.host.grab(), 300, 200), 0x203040u);  // background without media
    CHECK(a.ready("numbered.mp4"));
    a.s->seek(1.01, 0); CHECK(a.saw("seeked")); wait(0.3);
    Image i = a.host.grab();
    CHECK_EQ(code(cut(i, 20, 50, 640, 360)), 30);  // centered: 20 px bars
    CHECK_EQ(pixel(i, 300, 40), 0x203040u); CHECK_EQ(pixel(i, 300, 420), 0x203040u);
    a.s->setDisplayMode(2); wait(0.2); CHECK_EQ(code(cut(a.host.grab(), 20, 30, 640, 400)), 30);
    a.s->setDisplayMode(1); wait(0.2); i = a.host.grab(); CHECK(pixel(i, 300, 32) != 0x203040u);
    a.s->setDisplayMode(3); a.place({20, 30, 700, 500}); wait(0.2); CHECK_EQ(code(cut(a.host.grab(), 50, 100, 640, 360)), 30);
    // Clipped at the left and top: the layout stays, only a part shows. Resized while paused: redrawn from the kept frame.
    a.s->setDisplayMode(0);
    a.place({-300, -100, 640, 360}, {0, 0, 340, 260}); wait(0.2);
    i = a.host.grab();
    for (int b = 6; b < 12; ++b) CHECK_EQ(((pixel(i, int((b + 0.5) * 640 / 12) - 300, 315 - 100) >> 8 & 255) > 127), ((30 >> (11 - b) & 1) != 0));
    CHECK_EQ(pixel(i, 345, 100), 0xFFFFFFu);  // the host's own background beyond the clip
    a.place({20, 30, 640, 360}, {20, 30, 640, 360}, false); wait(0.2);
    CHECK_EQ(pixel(a.host.grab(), 300, 200), 0xFFFFFFu);
    a.s->play(0); CHECK(a.until(State::Playing)); double t = a.s->time(); wait(0.5); CHECK(a.s->time() > t + 0.3);  // the clock goes on
    a.place({20, 30, 640, 360}); wait(0.3);
    int n = code(cut(a.host.grab(), 20, 30, 640, 360)); std::printf("  after reveal: frame %d, clock %.2f\n", n, a.s->time());
    CHECK(std::abs(n - a.s->time() * 30) < 8);
    a.s->clear(); wait(0.2); CHECK_EQ(pixel(a.host.grab(), 300, 200), 0x203040u);
}

TEST(surface_mouse_goes_to_host) {
    Shown a;
    a.place({0, 0, 400, 300}); wait(0.2);
    HWND c = a.child();
    CHECK(c != nullptr);
    CHECK_EQ(SendMessageW(c, WM_NCHITTEST, 0, MAKELPARAM(100, 100)), LRESULT(HTTRANSPARENT));
    CHECK(GetFocus() != c);
}

TEST(surface_fullscreen) {
    Shown a;
    a.place({20, 30, 320, 180});
    CHECK(a.ready("numbered.mp4")); a.s->seek(2, 0); CHECK(a.saw("seeked")); a.take();
    a.s->play(0); CHECK(a.until(State::Playing));
    double t = a.s->time();
    CHECK_EQ(a.s->setFullscreen(true), 0); CHECK(pump([&] { return a.s->fullscreen(); }));
    wait(0.5);
    HWND f = nullptr;
    for (HWND w = nullptr; (w = FindWindowExW(nullptr, w, L"VIDVideoSurface", nullptr));) { DWORD p = 0; GetWindowThreadProcessId(w, &p); if (p == GetCurrentProcessId()) f = w; }
    CHECK(f != nullptr);
    if (!f) return;
    Image i = Host::grab(f);
    RectD r = placePicture(DisplayMode::Fit, i.width, i.height, 640, 360);
    int n = code(cut(i, int(r.x), int(r.y), int(r.w), int(r.h)));
    std::printf("  fullscreen %dx%d, frame %d at %.2f\n", i.width, i.height, n, a.s->time());
    CHECK(std::abs(n - a.s->time() * 30) < 10); CHECK(a.s->time() > t);
    PostMessageW(f, WM_KEYDOWN, VK_ESCAPE, 0);
    CHECK(pump([&] { return !a.s->fullscreen(); })); wait(0.4);
    CHECK(!IsWindow(f)); CHECK_EQ(a.s->state(), State::Playing);
    n = code(cut(a.host.grab(), 20, 30, 320, 180)); std::printf("  back in the form: frame %d at %.2f\n", n, a.s->time());
    CHECK(std::abs(n - a.s->time() * 30) < 10);
    CHECK_EQ(a.take(), std::string("play fullscreenChange fullscreenChange"));
    a.s->setFullscreen(true); CHECK(pump([&] { return a.s->fullscreen(); }));
    a.s->close(); wait(0.3);  // closing while fullscreen leaves no window
    for (HWND w = nullptr; (w = FindWindowExW(nullptr, w, L"VIDVideoSurface", nullptr));) { DWORD p = 0; GetWindowThreadProcessId(w, &p); CHECK(p != GetCurrentProcessId()); }
}

TEST(surface_host_closes_first) {
    for (int k = 0; k < 6; ++k) {
        Shown a;
        a.place({0, 0, 320, 180});
        if (k % 3) { CHECK(a.ready("silent.mp4")); a.s->play(0); if (k % 3 == 2) a.until(State::Playing); } else a.open("numbered.mp4");
        if (k == 5) { a.s->setFullscreen(true); pump([&] { return a.s->fullscreen(); }); }
        DestroyWindow(a.host.w);
        wait(0.1);
    }
    wait(0.2);
    for (HWND w = nullptr; (w = FindWindowExW(nullptr, w, L"VIDVideoSurface", nullptr));) { DWORD p = 0; GetWindowThreadProcessId(w, &p); CHECK(p != GetCurrentProcessId()); }
}

// While paused, the window must show the frame of the position, not the first one that was decoded.
// The number in the window once it is the wanted one, otherwise whatever is there after three seconds.
static int shows(Shown& a, int n) { int c = -1; pump([&] { a.drain(); c = code(cut(a.host.grab(), 0, 0, 640, 360)); return c == n; }, 3); return c; }
TEST(surface_paused_positions) {
    for (int k = 0; k < 4; ++k) {
        Shown a;
        a.place({0, 0, 640, 360});
        SourceOptions o; o.startTime = 2;
        CHECK(a.ready("numbered.mp4", o)); CHECK_EQ(shows(a, 60), 60);
        for (double n : {10.1, 200.1, 200.6, 11.1, 12.1}) { a.take(); a.s->seek(n / 30.0, 0); CHECK(a.saw("seeked")); CHECK_EQ(shows(a, int(n)), int(n)); wait(0.1); CHECK_EQ(shows(a, int(n)), int(n)); CHECK(std::fabs(a.s->time() * 30 - n) < 0.2); }
    }
}

// The last frame stays after the end, also through a redraw, and a new start leaves it.
TEST(surface_after_the_end) {
    for (double start : {0.0, 9.0}) {
        Shown a;
        a.place({0, 0, 640, 360});
        SourceOptions o; o.startTime = start;
        CHECK(a.ready(start > 0 ? "numbered.mp4" : "silent.mp4", o));
        a.s->play(0); CHECK(a.until(State::Ended, 6)); wait(0.5);
        int n = code(cut(a.host.grab(), 0, 0, 640, 360)); std::printf("  after the end: frame %d\n", n);
        CHECK(std::abs(n - (start > 0 ? 299 : 89)) <= 1);
        a.s->setBackground(0x203040); wait(0.3); CHECK_EQ(code(cut(a.host.grab(), 0, 0, 640, 360)), n);
        a.s->play(0); CHECK(a.until(State::Playing)); wait(0.5); CHECK(std::abs(code(cut(a.host.grab(), 0, 0, 640, 360)) - (a.s->time() * 30)) < 10);
    }
}

// Variable rate, and containers whose first picture does not start at 0: the window agrees with extraction.
TEST(surface_paused_like_extraction) {
    for (auto name : {"vfr.mp4", "h264.mkv", "mjpeg.avi"}) {
        Shown a; Silent b(name);
        a.place({0, 0, 640, 360});
        CHECK(a.ready(name)); double d = a.s->duration();
        for (double x : {0.52, 0.1, 0.9, 0.0, 0.33, 0.35, 0.7, 0.62, 0.05}) {
            double t = std::string(name) == "vfr.mp4" ? x * d : (std::floor(x * d * 30) + 0.4) / 30;  // inside a frame, not on a rounded edge
            a.take(); a.s->seek(t, 0); CHECK(a.saw("seeked"));
            int want = b.number(t), got = shows(a, want); CHECK_EQ(got, want); if (got != want) std::printf("  %s at %.4f: extraction %d, window %d\n", name, x * d, want, got);
            CHECK(std::fabs(a.s->time() - t) < 0.001);
        }
    }
}

TEST(surface_seek_to_the_end) {
    Shown a;
    a.place({0, 0, 640, 360});
    CHECK(a.ready("numbered.mp4")); a.take();
    a.s->seek(10, 0); CHECK(a.saw("seeked")); wait(0.4);
    CHECK_EQ(a.s->state(), State::Paused); CHECK(std::fabs(a.s->time() - 10) < 0.001);
    CHECK_EQ(shows(a, 299), 299);
    a.take(); a.s->seek(9.95, 0); CHECK(a.saw("seeked")); CHECK_EQ(shows(a, 298), 298);
    a.take(); a.s->seek(3.01, 0); CHECK(a.saw("seeked")); CHECK_EQ(shows(a, 90), 90);
}

TEST(speed_open_to_playing) {
    const double limit = hosted() ? 4000 : 900;
    for (auto name : {"numbered.mp4", "hevc_hlg.mov"}) for (int k = 0; k < 6; ++k) {
        if (std::string(name) == "hevc_hlg.mov" && lacks("HEVC")) { std::printf("  %s: skipped, no decoder\n", name); break; }
        Shown a;
        a.place({0, 0, 640, 360});
        auto t0 = SteadyClock::now();
        auto ms = [&] { return std::chrono::duration<double, std::milli>(SteadyClock::now() - t0).count(); };
        CHECK(a.ready(name)); double ready = ms();
        CHECK(ready < limit || k == 0);
        if (k % 2) { wait(0.3); CHECK_EQ(code(cut(a.host.grab(), 0, 0, 640, 360)), 0); CHECK(pixel(a.host.grab(), 40, 40) != 0); t0 = SteadyClock::now(); }  // the first picture shows
        a.s->play(0); CHECK(a.until(State::Playing));
        std::printf("  %s: ready %.0f ms, playing %.0f ms\n", name, ready, ms());
    }
}

// A file that was only read can be deleted at once, although the decoder is closed later.
TEST(read_leaves_no_file_open) {
    wchar_t dir[MAX_PATH]; GetTempPathW(MAX_PATH, dir);
    std::wstring copy = std::wstring(dir) + L"vid-copy.mov";
    for (int k = 0; k < 3; ++k) {
        CHECK(CopyFileW(wide(fixture("hevc_hlg.mov")).c_str(), copy.c_str(), FALSE));
        { Silent s(narrow(copy.c_str()), true); CHECK_EQ(s.error, lacks("HEVC") ? 6 : 0); }
        CHECK(DeleteFileW(copy.c_str()));
    }
}

TEST(surface_device_loss) {
    Shown a;
    a.place({0, 0, 640, 360});
    CHECK(a.ready("numbered.mp4")); a.s->seek(1.01, 0); CHECK(a.saw("seeked")); wait(0.2);
    auto t0 = SteadyClock::now();
    loseDevice(a.s->player()); wait(2);
    Image kept;
    if (hosted()) {
        pump([&] { Image i; return !a.s->player()->currentFrame(i) && code(i) == 30; }, 10); wait(0.5);
        std::printf("  picture back after %.1f s at most\n", std::chrono::duration<double>(SteadyClock::now() - t0).count());
    }
    CHECK_EQ(a.s->state(), State::Paused);
    CHECK(!a.s->player()->currentFrame(kept)); CHECK_EQ(code(kept), 30);   // the player's own copy
    CHECK_EQ(code(cut(a.host.grab(), 0, 0, 640, 360)), 30);                // and what the window shows
    a.s->play(0); CHECK(a.until(State::Playing)); wait(0.5);
    int n = code(cut(a.host.grab(), 0, 0, 640, 360));
    std::printf("  playing on: frame %d at %.2f\n", n, a.s->time()); CHECK(std::abs(n - a.s->time() * 30) < 10);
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
    CHECK_EQ(r, 0); CHECK_EQ(code(i), 30);
    Net b; CHECK(b.load(url("/redirect/silent.mp4"))); b.report("redirect");
    Net c; bool open = c.load(url("/norange/silent.mp4"), 5); std::printf("  no range support: %s, error %d\n", open ? "opens" : "fails", c.s->lastError().code);
}
TEST(net_failures) {
    NEEDS_SERVER
    Net a; CHECK(!a.load(url("/missing.mp4"))); a.report("404"); CHECK_EQ(a.s->lastError().code, 3);
    Net b; CHECK(!b.load("http://127.0.0.1:1/x.mp4")); b.report("refused"); CHECK_EQ(b.s->lastError().code, 13);
    Net c; auto t0 = SteadyClock::now(); bool ok = c.load(url("/stall/numbered.mp4"), 2);
    if (ok) { std::printf("  stalled source opened from its first 60 KB\n"); c.s->play(0); bool waits = c.saw("buffering"); CHECK(waits); CHECK(c.s->time() < 10); CHECK_EQ(c.s->clear(), 0); }
    else { c.report("stall"); CHECK_EQ(c.s->lastError().code, 12); CHECK(SteadyClock::now() - t0 < std::chrono::seconds(4)); }
}
TEST(net_hls_vod) {
    NEEDS_SERVER
    Net a; bool ok = a.load(url("/hls/" HLS_NAME)); a.report("HLS VOD");
    if (!ok) { CHECK_EQ(a.s->state(), State::Error); return; }
    a.s->play(0); CHECK(a.until(State::Playing)); a.s->seek(3, 0.1); CHECK(a.saw("seeked")); CHECK(a.s->time() > 2.5);
}
TEST(net_hls_live) {
    NEEDS_SERVER
    Net a; bool ok = a.load(url("/live/live.m3u8"), 15); a.report("HLS live");
    if (!ok) { CHECK_EQ(a.s->state(), State::Error); return; }
    a.s->play(0); CHECK(a.until(State::Playing, 15)); wait(1);
    std::printf("  live %d duration %g frame %d\n", int(a.s->media()->info.live), a.s->duration(), a.current());
}

// Prints docs/FORMAT-MATRIX.md rows from what really happens: win_tests matrix_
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
        std::printf("| `%s` | %s | %s | %s | %s | %s | %d audio, %d text | %s | %s | %s | %s |\n", n, open ? m->info.container.c_str() : "", open ? (m->info.videoCodec + (m->info.hasVideo && m->info.hasAudio ? " + " : "") + m->info.audioCodec).c_str() : "",
                    open ? "yes" : "no", plays ? "yes" : "no", still.c_str(), audio, text, open ? "error 11" : "", open ? m->tags.title.c_str() : "", open && !m->artwork.empty() ? "yes" : "no",
                    open ? "" : (std::to_string(failure.code) + " (" + failure.nativeDomain + " " + failure.nativeCode + ")").c_str());
        std::fflush(stdout);
    }
}

struct Usage { size_t bytes = 0; DWORD handles = 0, gdi = 0, user = 0, threads = 0; };
static Usage usage() {
    Usage u;
    PROCESS_MEMORY_COUNTERS_EX c = {};
    GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&c), sizeof c);
    u.bytes = c.PrivateUsage;
    GetProcessHandleCount(GetCurrentProcess(), &u.handles);
    u.gdi = GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS);
    u.user = GetGuiResources(GetCurrentProcess(), GR_USEROBJECTS);
    return u;
}

TEST(cycle_open_close_100) {
    Usage at20;
    for (int i = 0; i < 100; ++i) {
        {
            Shown a;
            a.place({0, 0, 320, 180});
            if (i % 3) { CHECK(a.ready("silent.mp4")); a.s->play(0); if (i % 3 == 2) CHECK(a.until(State::Playing)); }
            else { a.open("numbered.mp4"); wait(0.002 * (i % 7)); }
        }
        if (i == 19) { wait(1); at20 = usage(); }
    }
    wait(1);
    Usage end = usage();
    double growth = (double(end.bytes) - double(at20.bytes)) / 1048576;
    std::printf("  over 80 cycles: %.1f MB (at 20: %.1f MB), handles %lu -> %lu, GDI %lu -> %lu, USER %lu -> %lu\n", growth, double(at20.bytes) / 1048576, at20.handles, end.handles, at20.gdi, end.gdi, at20.user, end.user);
    CHECK(growth < 40); CHECK(end.handles < at20.handles + 60); CHECK(end.gdi <= at20.gdi + 5); CHECK(end.user <= at20.user + 5);
}

// The longest time this process was not scheduled at all, seen from a thread that does nothing else. Virtual machines pause.
struct Stalls {
    std::atomic<bool> stop{false}; std::atomic<double> worst{0};
    std::thread t{[this] { for (auto l = SteadyClock::now(); !stop;) { Sleep(5); auto n = SteadyClock::now(); worst = std::max(worst.load(), std::chrono::duration<double>(n - l).count()); l = n; } }};
    ~Stalls() { stop = true; t.join(); }
};

TEST(loop_two_second_range_20_times) {
    Live a; Stalls stalls;
    a.s->setLoop(true);
    CHECK(a.ready("numbered.mp4"));
    CHECK_EQ(a.s->setRange(2, 4), 0);
    a.s->play(0); CHECK(a.until(State::Playing));
    auto p = a.s->player();
    double last = a.s->time(), over = 0, lastWrap = 0, worst = 0, best = 1e9;
    int loops = 0;
    auto now = [] { return std::chrono::duration<double>(SteadyClock::now().time_since_epoch()).count(); };
    pump([&] {
        double t = p->time();
        over = std::max(over, t - 4);
        if (t < last - 1) { ++loops; double n = now(); if (lastWrap) { double gap = n - lastWrap - 2; worst = std::max(worst, gap); best = std::min(best, gap); } lastWrap = n; }
        last = t;
        return loops >= 20;
    }, 55);
    CHECK_EQ(loops, 20);
    std::printf("  boundary overrun %.1f ms; gap per loop %.0f..%.0f ms; longest stall of the machine %.0f ms\n", over * 1000, best * 1000, worst * 1000, stalls.worst * 1000);
    CHECK(over < 0.05 + stalls.worst); CHECK(worst < 0.5 + stalls.worst);
    CHECK_EQ(a.take(), std::string("ready play"));
}

int main(int argc, char** argv) {
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);  // a crash ends the run at once instead of waiting for a dialog
    uiThread = GetCurrentThreadId();
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    OleInitialize(nullptr);  // 4D's interface thread is a single-threaded apartment
    int r = runTests(argc, argv);
    std::fflush(stdout);
    _exit(r);  // as in the plug-in, nothing is torn down by static destructors
}
