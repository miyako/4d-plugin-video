// A backend whose completions are delivered only when a test asks, in any order.
#pragma once
#include <algorithm>
#include <set>

#include "../src/core/Engine.h"

namespace vid {

struct FakeReader : IReader {
    double duration = 10;
    std::atomic<int> frames{0};
    std::shared_ptr<std::atomic<bool>> hold = std::make_shared<std::atomic<bool>>(false);
    ErrorInfo frame(const FrameRequest& q, const Cancel& c, Image& out) override {
        ++frames;
        while (*hold && !c->cancelled()) std::this_thread::sleep_for(std::chrono::milliseconds(1));
        if (c->cancelled()) return {kCancelled};
        out.width = q.width; out.height = q.height; out.stride = size_t(q.width) * 4;
        out.pixels.assign(out.stride * size_t(q.height), 0);
        out.time = std::floor(q.time * 30 + 1e-6) / 30;
        return {};
    }
    ErrorInfo sampleTime(double from, int32_t steps, const Cancel&, double& out) override {
        double n = std::floor(std::min(from, duration - 1e-3) * 30 + 1e-6) + steps;
        if (n < 0 || n >= duration * 30) return {kOutOfRange};
        out = n / 30;
        return {};
    }
};

struct FakePlayer : IPlayer {
    std::weak_ptr<IPlayerSink> sink;
    std::mutex m;
    std::vector<std::string> log;
    struct S { uint64_t op; double t, tol; };
    std::vector<S> seeks;
    uint64_t gen = 0, trackOp = 0;
    std::atomic<double> now{0}, rate{0};
    double gain = 1, lo = 0, hi = -1;
    bool muted = false, closed = false;
    void add(std::string s) { std::lock_guard<std::mutex> l(m); log.push_back(std::move(s)); }
    void open(uint64_t g, std::shared_ptr<IReader>) override { gen = g; closed = false; rate = 0; now = 0; add("open"); }
    void close() override { add("close"); rate = 0; closed = true; }
    void play(double r) override { add("play"); rate = r; }
    void pause() override { add("pause"); rate = 0; }
    void seek(uint64_t op, double t, double tol) override { add("seek"); std::lock_guard<std::mutex> l(m); seeks.push_back({op, t, tol}); }
    void setBounds(double a, double b) override { lo = a; hi = b; }
    void setVolume(double g, bool on) override { gain = g; muted = on; }
    void selectTrack(uint64_t op, TrackType, int32_t) override { trackOp = op; }
    double time() override { return now; }
    double bufferedEnd() override { return 5; }
    ErrorInfo currentFrame(Image&) override { return {kUnsupported}; }
    // test drivers
    std::shared_ptr<IPlayerSink> s() { return sink.lock(); }
    void opened() { s()->onOpened(gen); }
    bool finishSeek(bool ok = true) {
        S x;
        { std::lock_guard<std::mutex> l(m); if (seeks.empty()) return false; x = seeks.front(); seeks.erase(seeks.begin()); }
        if (ok) now = x.t;
        s()->onSeeked(gen, x.op, ok, now);
        return true;
    }
    void advancing() { s()->onAdvancing(gen); }
    void ended() { s()->onEnded(gen); }
};

struct FakeSurface : ISurface {
    std::weak_ptr<IPlayerSink> sink;
    bool fullscreen = false, detached = false;
    void setLayout(const Layout&) override {}
    void setDisplay(DisplayMode, uint32_t, int32_t, int32_t) override {}
    void setFullscreen(bool on) override { fullscreen = on; }
    void detach() override { detached = true; }
};

struct FakeBackend : IBackend {
    std::mutex m;
    std::set<std::string> held, failing;
    std::vector<std::shared_ptr<FakePlayer>> players;
    std::vector<std::shared_ptr<FakeReader>> readers;
    std::map<std::string, std::vector<uint8_t>> files;
    Media media;
    std::atomic<int> opens{0};
    FakeBackend() {
        media.info.container = "mp4"; media.info.duration = 10; media.info.seekable = true; media.info.width = 1080; media.info.height = 1920;
        media.info.hasVideo = media.info.hasAudio = true;
        media.canReverse = media.canFast = true;
        auto track = [](int id, TrackType t, bool on, bool can) { Track x; x.id = id; x.type = t; x.isEnabled = x.isDefault = on; x.switchable = can; return x; };
        media.tracks = {track(1, TrackType::Video, true, false), track(2, TrackType::Audio, true, true), track(3, TrackType::Audio, false, true), track(4, TrackType::Subtitle, false, true)};
        media.chapters = {{"b", 4, -1}, {"a", 0, -1}};
    }
    void hold(const std::string& p, bool on) { std::lock_guard<std::mutex> l(m); if (on) held.insert(p); else held.erase(p); }
    bool isHeld(const std::string& p) { std::lock_guard<std::mutex> l(m); return held.count(p) > 0; }
    PathStyle pathStyle() const override { return PathStyle::Mac; }
    Capabilities capabilities() override { Capabilities c; c.platform = "fake"; return c; }
    ErrorInfo openReader(const SourceDesc& d, const Cancel& c, std::shared_ptr<IReader>& r, Media& out) override {
        ++opens;
        while (isHeld(d.path)) {  // "/stuck" ignores cancellation, like a native parser can
            if (c->cancelled() && d.path != "/stuck") return {kCancelled};
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
        std::lock_guard<std::mutex> l(m);
        if (failing.count(d.path)) { ErrorInfo e(kFileNotFound, "open"); e.nativeCode = "-2"; return e; }
        auto f = std::make_shared<FakeReader>();
        f->duration = media.info.duration;
        readers.push_back(f);
        r = f;
        out = media;
        return {};
    }
    std::shared_ptr<IPlayer> createPlayer(std::weak_ptr<IPlayerSink> s) override { auto p = std::make_shared<FakePlayer>(); p->sink = s; players.push_back(p); return p; }
    std::shared_ptr<ISurface> createSurface(void*, std::weak_ptr<IPlayerSink> s, std::shared_ptr<IPlayer>) override { auto f = std::make_shared<FakeSurface>(); f->sink = s; return f; }
    ErrorInfo encode(const Image&, bool jpeg, std::vector<uint8_t>& out) override { out = {uint8_t(jpeg ? 'J' : 'P')}; return {}; }
    ErrorInfo decode(const std::vector<uint8_t>&, int32_t w, int32_t h, Image& out) override { SizeI s; if (int e = stillSize({600, 600}, w, h, s)) return {e}; out.width = s.w; out.height = s.h; return {}; }
    ErrorInfo publish(const std::string& p, const std::vector<uint8_t>& b, const std::function<bool()>& commit) override {
        if (!commit()) return {kCancelled};
        std::lock_guard<std::mutex> l(m);
        if (files.count(p)) return {kIO, "capture"};
        files[p] = b;
        return {};
    }
    bool sameFile(const SourceDesc& s, const std::string& p) override { return s.path == p; }
};

struct Rig {
    std::shared_ptr<FakeBackend> be = std::make_shared<FakeBackend>();
    std::shared_ptr<double> clock = std::make_shared<double>(0);
    Engine engine;
    struct Got { std::string name; Object info; };
    std::vector<Got> got;
    explicit Rig(int32_t first = 1) : engine(Env{be, std::make_shared<WorkPool>(), [c = clock] { return *c; }}, first) {}

    std::shared_ptr<Session> area(Settings s = {}) { return engine.open(1, false, s); }
    static bool until(const std::function<bool()>& f, int ms = 3000) {
        for (int i = 0; i < ms; ++i) { if (f()) return true; std::this_thread::sleep_for(std::chrono::milliseconds(1)); }
        return f();
    }
    FakePlayer& player(size_t i = 0) { return *be->players.at(i); }
    // Runs the load until Ready.
    void load(Session& s, const std::string& path = "/a.mp4", SourceOptions o = {}, size_t i = 0) {
        size_t opens = 0;
        if (be->players.size() > i) opens = opensOf(i);
        s.setSource({false, path, path}, o);
        until([&] { return be->players.size() > i && opensOf(i) > opens; });
        player(i).opened();
        while (player(i).finishSeek()) {}
    }
    size_t opensOf(size_t i) { auto& p = player(i); std::lock_guard<std::mutex> l(p.m); return size_t(std::count(p.log.begin(), p.log.end(), "open")); }
    void drain(Session& s) { s.drain([&](const std::string&, const Event& e) { got.push_back({e.name, e.info}); return true; }); }
    std::string names() { std::string r; for (auto& g : got) r += (r.empty() ? "" : " ") + g.name; got.clear(); return r; }
    static double num(const Object& o, const char* k) { auto v = find(o, k); auto d = v ? std::get_if<double>(&v->v) : nullptr; return d ? *d : -999; }
};

}  // namespace vid
