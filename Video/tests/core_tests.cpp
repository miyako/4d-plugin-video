#include "Check.h"
#include "Fake.h"
#include "../src/4d/Commands.gen.h"

#include <fstream>

using namespace vid;

static int32_t status(const Result& r) { auto d = std::get_if<double>(&r.value.v); return d ? int32_t(*d) : -999; }
static Arg A(double n) { Arg a; a.number = n; a.flag = n != 0; return a; }
static Arg A(const char* t) { Arg a; a.text = t; return a; }
static Arg A(Object o) { Arg a; a.object = std::move(o); return a; }
static int32_t lastCode(Engine& e, int p, int token) { return int32_t(Rig::num(*std::get<std::shared_ptr<Object>>(e.call(p, cmd::GetLastError, {A(token)}).value.v), "code")); }

// --- Pure functions ---

TEST(source_syntax) {
    SourceDesc d;
    auto mac = [&](const std::string& s) { return parseSource(s, PathStyle::Mac, d); };
    auto win = [&](const std::string& s) { return parseSource(s, PathStyle::Windows, d); };
    CHECK_EQ(mac("/Users/x/東京 🎬.mp4"), 0);
    CHECK_EQ(mac("Macintosh HD:Users:x:a.mp4"), 0);
    CHECK_EQ(mac(":relative:a.mp4"), 2);
    CHECK_EQ(mac("a.mp4"), 2);
    CHECK_EQ(mac(""), 2);
    CHECK_EQ(mac(std::string("/a\0b", 4)), 2);
    CHECK_EQ(mac("file:///a.mp4"), 2);
    CHECK_EQ(mac("rtsp://h/a"), 2);
    CHECK_EQ(mac("HTTPS://example.com/a.m3u8?x=@"), 0);
    CHECK(d.remote);
    CHECK_EQ(mac("https://user:pw@example.com/a"), 2);
    CHECK_EQ(mac("http:///a"), 2);
    CHECK_EQ(win("C:\\a\\b.mp4"), 0);
    CHECK(!d.remote);
    CHECK_EQ(win("c:/a.mp4"), 0);
    CHECK_EQ(win("C:a.mp4"), 2);
    CHECK_EQ(win("\\\\server\\share\\a.mp4"), 0);
    CHECK_EQ(win("\\\\?\\C:\\very\\long.mp4"), 0);
    CHECK_EQ(win("\\a.mp4"), 2);
    CHECK_EQ(win("/a.mp4"), 2);
    CHECK_EQ(win("http://h/a"), 0);
    CHECK_EQ(mac("/" + std::string(600, 'a') + ".mp4"), 0);
}

TEST(geometry) {
    SizeI s;
    CHECK_EQ(stillSize({1080, 1920}, 320, 180, s), 0); CHECK_EQ(s.w, 101); CHECK_EQ(s.h, 180);
    CHECK_EQ(stillSize({1920, 1080}, 320, 0, s), 0); CHECK_EQ(s.h, 180);
    CHECK_EQ(stillSize({1920, 1080}, 0, 0, s), 0); CHECK_EQ(s.w, 1920);
    CHECK_EQ(stillSize({1920, 2}, 1, 1, s), 0); CHECK_EQ(s.h, 1);
    CHECK_EQ(stillSize({1920, 1080}, -1, 0, s), 2);
    CHECK_EQ(stillSize({20000, 10}, 10, 10, s), 14);
    CHECK_EQ(stillSize({9000, 9000}, 10, 10, s), 14);
    CHECK_EQ(stillSize({100, 100}, 16385, 0, s), 14);
    RectD r = placePicture(DisplayMode::Fit, 400, 200, 100, 100);
    CHECK_EQ(r.x, 100.0); CHECK_EQ(r.w, 200.0); CHECK_EQ(r.h, 200.0);
    r = placePicture(DisplayMode::Fill, 400, 200, 100, 100);
    CHECK_EQ(r.y, -100.0); CHECK_EQ(r.h, 400.0);
    r = placePicture(DisplayMode::ActualSize, 401, 200, 100, 100);
    CHECK_EQ(r.w, 100.0);
    r = placePicture(DisplayMode::Stretch, 400, 200, 10, 100);
    CHECK_EQ(r.w, 400.0); CHECK_EQ(r.h, 200.0);
}

TEST(tags_and_chapters) {
    CHECK_EQ(positiveNumerator("4/12"), 4); CHECK_EQ(positiveNumerator("-4"), 0); CHECK_EQ(positiveNumerator("x"), 0); CHECK_EQ(positiveNumerator(" 07"), 7);
    std::vector<Chapter> c{{"b", 4, -1}, {"a", 0, -1}};
    finishChapters(c, 10);
    CHECK_EQ(c[0].title, std::string("a")); CHECK_EQ(c[0].end, 4.0); CHECK_EQ(c[1].end, 10.0);
    finishChapters(c = {{"x", 1, -1}}, -1); CHECK_EQ(c[0].end, -1.0);
    CHECK_EQ(describeError(77), std::string("Unknown error 77"));
}

TEST(form_properties) {
    Value v;
    CHECK(parseJson(R"( {"autoplay":true,"volume":0.25,"displayMode":2,"backgroundColor":255,"loop":1,"x":[1,{"a":null}],"t":"a\n\"b"} )", v));
    Settings s = Engine::settingsFromProperties(*std::get<std::shared_ptr<Object>>(v.v));
    CHECK(s.autoplay); CHECK_EQ(s.volume, 0.25); CHECK_EQ(s.mode, DisplayMode::Stretch); CHECK_EQ(s.background, 255u);
    CHECK(!s.loop);  // a wrong type keeps the default
    for (auto bad : {"", "{", "{\"a\":}", "[1,]", "{\"a\":1} x", "nan", "{a:1}", "\"x"}) CHECK(!parseJson(bad, v));
    CHECK(!parseJson(std::string(100, '['), v));
}

// --- Registry and dispatch ---

TEST(every_command_is_dispatched) {
    Rig r;
    auto s = r.area();
    r.load(*s);
    for (int sel = 2; sel < 2 + int(std::size(cmd::kCommands)); ++sel) {
        if (sel == cmd::NewOffscreenArea || sel == cmd::DeleteOffscreenArea || cmd::kCommands[sel - 2].scope == cmd::Scope::None) continue;
        r.engine.call(1, sel, {A(s->id), A(0.0), A(0.0), A(0.0)});
        // A token that never existed: error 1 everywhere except the diagnostic.
        r.engine.call(1, sel, {A(999)});
        if (sel != cmd::GetLastError) CHECK_EQ(lastCode(r.engine, 1, 0), 1);
    }
}

TEST(tokens) {
    Rig r(std::numeric_limits<int32_t>::max() - 1);
    int a = status(r.engine.call(1, cmd::NewOffscreenArea, {}));
    int b = status(r.engine.call(1, cmd::NewOffscreenArea, {}));
    CHECK_EQ(b, std::numeric_limits<int32_t>::max());
    CHECK_EQ(status(r.engine.call(1, cmd::NewOffscreenArea, {})), 0);
    CHECK_EQ(lastCode(r.engine, 1, 0), 14);
    CHECK_EQ(status(r.engine.call(1, cmd::DeleteOffscreenArea, {A(a)})), 0);
    CHECK_EQ(status(r.engine.call(1, cmd::DeleteOffscreenArea, {A(a)})), 1);
    CHECK_EQ(status(r.engine.call(1, cmd::GetState, {A(a)})), -1);
    CHECK_EQ(lastCode(r.engine, 1, a), 1);
    CHECK_EQ(status(r.engine.call(1, cmd::NewOffscreenArea, {})), 0);  // never reused
}

TEST(scopes_and_processes) {
    Rig r;
    auto form = r.area();
    int off = status(r.engine.call(1, cmd::NewOffscreenArea, {}));
    CHECK_EQ(status(r.engine.call(2, cmd::SetVolume, {A(form->id), A(0.5)})), 1);  // the form belongs to process 1
    CHECK_EQ(lastCode(r.engine, 1, 0), 0);                                        // per-process error
    CHECK_EQ(lastCode(r.engine, 2, 0), 1);
    CHECK_EQ(status(r.engine.call(1, cmd::Play, {A(off)})), 11);
    CHECK_EQ(status(r.engine.call(1, cmd::DeleteOffscreenArea, {A(form->id)})), 11);
    CHECK_EQ(status(r.engine.call(2, cmd::GetState, {A(off)})), 0);
    r.engine.processClosed(2);
    CHECK_EQ(lastCode(r.engine, 2, 0), 0);
}

TEST(error_lifetime) {
    Rig r;
    auto s = r.area();
    auto call = [&](int sel, std::vector<Arg> a) { a.insert(a.begin(), A(s->id)); return status(r.engine.call(1, sel, a)); };
    CHECK_EQ(call(cmd::SetVolume, {A(2)}), 2);
    CHECK_EQ(lastCode(r.engine, 1, s->id), 2);
    call(cmd::GetVolume, {});
    CHECK_EQ(lastCode(r.engine, 1, 0), 0);      // last call of the process
    CHECK_EQ(lastCode(r.engine, 1, s->id), 2);  // a getter does not erase it
    r.engine.call(1, cmd::GetErrorText, {A(3)});
    CHECK_EQ(lastCode(r.engine, 1, 0), 0);
    CHECK_EQ(call(cmd::SetVolume, {A(0.3)}), 0);
    CHECK_EQ(lastCode(r.engine, 1, s->id), 0);
    CHECK_EQ(call(cmd::SetVolume, {A(NAN)}), 2);
    CHECK_EQ(s->settings().volume, 0.3);
}

TEST(source_options) {
    Rig r;
    auto s = r.area();
    auto set = [&](Object o) { return status(r.engine.call(1, cmd::SetSource, {A(s->id), A("/a.mp4"), A(std::move(o))})); };
    r.load(*s, "/first.mp4");
    CHECK_EQ(set({{"nope", true}}), 2);
    CHECK_EQ(set({{"volume", 2.0}}), 2);
    CHECK_EQ(set({{"volume", true}}), 2);
    CHECK_EQ(set({{"rate", -1.0}}), 2);
    CHECK_EQ(set({{"timeout", 0.0}}), 2);
    CHECK_EQ(set({{"timeout", 121.0}}), 2);
    CHECK_EQ(set({{"startTime", -1.0}}), 2);
    CHECK_EQ(set({{"wait", true}}), 11);
    CHECK_EQ(status(r.engine.call(1, cmd::SetSource, {A(s->id), A("a.mp4")})), 2);
    CHECK_EQ(s->source(), std::string("/first.mp4"));  // rejected input does not disturb the media
    CHECK_EQ(s->state(), State::Ready);
    CHECK_EQ(set({{"volume", 0.5}, {"loop", true}}), 0);
    CHECK_EQ(s->settings().volume, 0.5);
    int off = status(r.engine.call(1, cmd::NewOffscreenArea, {}));
    auto setOff = [&](Object o) { return status(r.engine.call(1, cmd::SetSource, {A(off), A("/a.mp4"), A(std::move(o))})); };
    CHECK_EQ(setOff({{"autoplay", true}}), 11);
    CHECK_EQ(setOff({{"muted", true}}), 11);
    CHECK_EQ(setOff({{"volume", 1.0}, {"rate", 1.0}, {"loop", false}}), 0);
}

// --- Loads ---

TEST(load_ready_then_autoplay) {
    Rig r;
    auto s = r.area();
    s->setEventMethod("m", 0);
    SourceOptions o;
    o.autoplay = true;
    o.startTime = 3;
    s->setSource({false, "/a", "/a"}, o);
    CHECK_EQ(s->state(), State::Loading);
    CHECK_EQ(s->seek(1, 0), 7);
    CHECK(Rig::until([&] { return r.opensOf(0) == 1; }));
    r.player().opened();
    CHECK_EQ(s->state(), State::Loading);  // initial positioning is part of loading
    r.player().finishSeek();
    CHECK_EQ(s->time(), 3.0);
    r.drain(*s);
    CHECK_EQ(r.names(), std::string("ready"));  // no `play` before the clock moves
    r.player().advancing();
    r.player().advancing();
    r.drain(*s);
    CHECK_EQ(r.names(), std::string("play"));
    CHECK_EQ(s->state(), State::Playing);
}

TEST(load_intent_changes) {
    for (int k = 0; k < 3; ++k) {
        Rig r;
        auto s = r.area();
        r.be->hold("/a", true);
        SourceOptions o;
        o.autoplay = k != 0;
        o.startTime = 4;
        s->setSource({false, "/a", "/a"}, o);
        if (k == 0) s->play(2); else if (k == 1) s->pause(); else s->stop();
        r.be->hold("/a", false);
        CHECK(Rig::until([&] { return r.opensOf(0) == 1; }));
        r.player().opened();
        r.player().finishSeek();
        CHECK_EQ(s->state(), State::Ready);
        CHECK_EQ(r.player().rate.load(), k == 0 ? 2.0 : 0.0);
        CHECK_EQ(s->time(), k == 2 ? 0.0 : 4.0);
    }
}

TEST(load_a_then_b) {
    Rig r;
    auto s = r.area();
    s->setEventMethod("m", 0);
    r.be->hold("/stuck", true);
    s->setSource({false, "/stuck", "/stuck"}, {});
    CHECK(Rig::until([&] { return r.be->opens == 1; }));
    r.be->failing.insert("/stuck");
    r.load(*s, "/b");
    uint64_t oldGen = r.player().gen - 1;
    r.be->hold("/stuck", false);  // A now fails, after B is ready
    std::this_thread::sleep_for(std::chrono::milliseconds(30));
    s->onFailed(oldGen, {kBackend});
    s->onOpened(oldGen);
    s->onEnded(oldGen);
    CHECK_EQ(s->state(), State::Ready);
    CHECK_EQ(s->source(), std::string("/b"));
    r.drain(*s);
    CHECK_EQ(r.names(), std::string("ready"));
}

TEST(clear_during_open) {
    Rig r;
    auto s = r.area();
    s->setEventMethod("m", 0);
    r.be->hold("/a", true);
    s->setSource({false, "/a", "/a"}, {});
    CHECK_EQ(s->clear(), 0);
    CHECK_EQ(s->clear(), 0);
    r.be->hold("/a", false);
    std::this_thread::sleep_for(std::chrono::milliseconds(20));
    CHECK_EQ(s->state(), State::Empty);
    CHECK_EQ(s->source(), std::string());
    r.drain(*s);
    CHECK_EQ(r.names(), std::string());
    CHECK_EQ(s->eventMethod(), std::string("m"));
}

TEST(load_failure_and_timeout) {
    Rig r;
    auto s = r.area();
    s->setEventMethod("m", 0);
    r.be->failing.insert("/gone");
    s->setSource({false, "/gone", "/gone"}, {});
    CHECK(Rig::until([&] { return s->state() == State::Error; }));
    CHECK_EQ(s->lastError().code, 3);
    CHECK_EQ(s->lastError().nativeCode, std::string("-2"));
    CHECK_EQ(s->source(), std::string("/gone"));
    r.engine.call(1, cmd::GetTime, {A(s->id)});
    CHECK_EQ(lastCode(r.engine, 1, 0), 7); CHECK_EQ(lastCode(r.engine, 1, s->id), 3);
    r.drain(*s);
    CHECK_EQ(r.got.size(), size_t(1));
    CHECK(std::get<bool>(find(r.got[0].info, "fatal")->v));
    r.names();
    r.be->hold("/stuck", true);
    SourceOptions o;
    o.timeout = 0.05;
    s->setSource({false, "/stuck", "/stuck"}, o);
    CHECK(Rig::until([&] { return s->state() == State::Error; }));
    CHECK_EQ(s->lastError().code, 12);
    int off = status(r.engine.call(1, cmd::NewOffscreenArea, {}));
    auto t0 = SteadyClock::now();
    CHECK_EQ(status(r.engine.call(1, cmd::SetSource, {A(off), A("/stuck"), A(Object{{"timeout", 0.05}})})), 12);
    CHECK(SteadyClock::now() - t0 < std::chrono::seconds(1));
    r.engine.call(1, cmd::ProbeFile, {A("/stuck"), A(Object{{"timeout", 0.05}})});
    CHECK_EQ(lastCode(r.engine, 1, 0), 12);
    r.be->hold("/stuck", false);
    std::this_thread::sleep_for(std::chrono::milliseconds(20));
    CHECK_EQ(s->state(), State::Error);  // the late result changes nothing
    r.load(*s, "/ok");
    CHECK_EQ(s->state(), State::Ready);
    CHECK_EQ(s->lastError().code, 0);
    o = {};
    o.startTime = 11;
    s->setSource({false, "/a", "/a"}, o);
    CHECK(Rig::until([&] { return s->state() == State::Error; }));
    CHECK_EQ(s->lastError().code, 8);
}

// --- Transport ---

TEST(hundred_seeks) {
    Rig r;
    auto s = r.area();
    s->setEventMethod("m", 0);
    r.load(*s);
    r.drain(*s); r.names();
    for (int i = 1; i <= 100; ++i) CHECK_EQ(s->seek(i * 0.05, 0.1), 0);
    CHECK_EQ(s->time(), 0.0);  // the confirmed time, not the target
    int native = 0;
    while (r.player().finishSeek()) ++native;
    CHECK_EQ(native, 2);
    CHECK_EQ(s->time(), 5.0);
    CHECK_EQ(s->state(), State::Paused);
    r.drain(*s);
    CHECK_EQ(r.got.size(), size_t(1));
    CHECK_EQ(Rig::num(r.got[0].info, "requestedTime"), 5.0);
}

TEST(seek_rules) {
    Rig r;
    auto s = r.area();
    r.load(*s);
    CHECK_EQ(s->seek(-0.1, 0), 8); CHECK_EQ(s->seek(10.1, 0), 8); CHECK_EQ(s->seek(1, -1), 2); CHECK_EQ(s->seek(NAN, 0), 2);
    s->setEventMethod("m", 0);
    s->play(0); r.player().advancing();
    CHECK_EQ(s->seek(4, 0), 0);
    r.player().now = 9;
    CHECK_EQ(s->time(), 0.0);
    s->pause();  // the pause wins over the seek's resume
    r.player().finishSeek();
    CHECK_EQ(r.player().rate.load(), 0.0);
    CHECK_EQ(s->state(), State::Paused);
    s->play(0); r.player().advancing();
    CHECK_EQ(s->seek(10, 0), 0);  // exactly the end: parked, no natural completion
    r.player().finishSeek();
    r.player().ended();
    CHECK_EQ(s->state(), State::Paused); CHECK_EQ(s->time(), 10.0);
    r.drain(*s);
    CHECK_EQ(r.names(), std::string("play pause seeked play pause seeked"));
    s->play(0);  // replays from the start
    CHECK(r.player().finishSeek());
    CHECK_EQ(s->time(), 0.0); CHECK_EQ(r.player().rate.load(), 1.0);
}

TEST(seek_failure_is_not_fatal) {
    Rig r;
    auto s = r.area();
    s->setEventMethod("m", 0);
    r.load(*s);
    s->seek(2, 0);
    r.player().finishSeek(false);
    CHECK_EQ(s->state(), State::Ready);
    CHECK_EQ(s->time(), 0.0);
    r.drain(*s);
    CHECK_EQ(r.names(), std::string("ready error"));
    CHECK_EQ(s->lastError().code, 10);
}

TEST(stop_and_ended) {
    Rig r;
    auto s = r.area();
    s->setEventMethod("m", 0);
    r.load(*s);
    s->play(0); r.player().advancing();
    r.player().now = 9.99;
    r.player().ended(); r.player().ended();
    CHECK_EQ(s->state(), State::Ended); CHECK_EQ(s->time(), 10.0); CHECK_EQ(s->rate(), 0.0);
    r.drain(*s);
    CHECK_EQ(r.names(), std::string("ready play ended"));
    s->stop(); r.player().finishSeek();
    CHECK_EQ(s->state(), State::Ready); CHECK_EQ(s->time(), 0.0);
    s->play(0); r.player().advancing(); s->stop();
    r.drain(*s);
    CHECK_EQ(r.names(), std::string("seeked play pause"));
    r.player().finishSeek(); r.drain(*s);
    CHECK_EQ(r.names(), std::string("seeked"));
}

TEST(buffering) {
    Rig r;
    auto s = r.area();
    s->setEventMethod("m", 0);
    r.load(*s);
    auto& p = r.player();
    s->play(0);
    s->onWaiting(p.gen); s->onWaiting(p.gen);
    CHECK_EQ(s->state(), State::Buffering);
    s->onStalled(p.gen); s->onStalled(p.gen);
    p.advancing();
    s->onWaiting(p.gen);
    s->pause();
    p.advancing();  // late: the pause cancelled the resume
    CHECK_EQ(s->state(), State::Paused);
    r.drain(*s);
    CHECK_EQ(r.names(), std::string("ready buffering stalled buffering play buffering pause"));
}

TEST(ranges_and_loop) {
    Rig r;
    auto s = r.area();
    s->setEventMethod("m", 0);
    r.load(*s);
    CHECK_EQ(s->setRange(3, 3), 2); CHECK_EQ(s->setRange(3, 11), 8); CHECK_EQ(s->setRange(-1, 3), 8);
    CHECK_EQ(s->setRange(2, 4), 0);
    CHECK(r.player().finishSeek());
    CHECK_EQ(s->time(), 2.0);
    CHECK_EQ(s->seek(1, 0), 8); CHECK_EQ(s->seek(4.5, 0), 8);
    s->setLoop(true);
    s->play(0); r.player().advancing();
    for (int i = 0; i < 20; ++i) { r.player().now = 4; r.player().ended(); r.player().ended(); CHECK(r.player().finishSeek()); CHECK_EQ(r.player().now.load(), 2.0); CHECK_EQ(s->state(), State::Playing); }
    r.drain(*s);
    CHECK_EQ(r.names(), std::string("ready play"));
    s->setLoop(false);
    r.player().now = 4; r.player().ended();
    CHECK_EQ(s->state(), State::Ended); CHECK_EQ(s->time(), 4.0);
    Image img; std::vector<uint8_t> art;
    CHECK_EQ(s->frame(-1, 0, 0, img, art), 0);
    CHECK(std::fabs(img.time - 119 / 30.0) < 1e-9);  // the last frame of the range is still on screen
    CHECK_EQ(s->clearRange(), 0);
    CHECK_EQ(s->time(), 4.0);
    s->setRange(2, 4);
    r.player().finishSeek();
    CHECK_EQ(s->play(-1), 0);  // reverse from the beginning of the range enters at its end
    CHECK(r.player().finishSeek());
    CHECK_EQ(r.player().now.load(), 4.0); CHECK_EQ(r.player().rate.load(), -1.0);
    r.player().advancing(); r.player().ended();
    CHECK_EQ(s->time(), 2.0); CHECK_EQ(s->state(), State::Ended);
}

TEST(rates) {
    Rig r;
    auto s = r.area();
    CHECK_EQ(s->setRate(5), 2); CHECK_EQ(s->setRate(0.1), 2); CHECK_EQ(s->setRate(INFINITY), 2);
    r.be->media.canReverse = false;
    r.load(*s);
    CHECK_EQ(s->setRate(-1), 11); CHECK_EQ(s->play(-1), 11); CHECK_EQ(s->setRate(0.25), 11);  // slower than 0.5 not offered
    CHECK_EQ(s->setRate(2), 0);
    CHECK_EQ(r.player().rate.load(), 0.0);  // does not start a paused player
    s->play(0); r.player().advancing();
    CHECK_EQ(s->rate(), 2.0);
    s->setRate(0);
    CHECK_EQ(s->state(), State::Paused); CHECK_EQ(s->rate(), 0.0);
    s->play(0); CHECK_EQ(r.player().rate.load(), 2.0);
}

TEST(stepping) {
    Rig r;
    auto s = r.area();
    r.load(*s);
    CHECK_EQ(s->step(0), 2); CHECK_EQ(s->step(-1), 8);
    CHECK_EQ(s->step(1), 0); CHECK_EQ(s->step(1), 0); CHECK_EQ(s->step(1), 0);  // accumulates on the pending target
    while (r.player().finishSeek()) {}
    CHECK(std::fabs(s->time() - 0.1) < 1e-9);
    s->seek(10, 0); r.player().finishSeek();
    CHECK_EQ(s->step(1), 8);
    CHECK_EQ(s->step(-1), 0); r.player().finishSeek();
    CHECK(std::fabs(s->time() - 298 / 30.0) < 1e-9);
    r.be->media.info.hasVideo = false;
    r.load(*s, "/audio");
    CHECK_EQ(s->step(1), 11);
}

TEST(live_streams) {
    Rig r;
    r.be->media.info.duration = -1; r.be->media.info.seekable = false; r.be->media.info.live = true;
    auto s = r.area();
    r.load(*s);
    CHECK_EQ(s->state(), State::Ready);
    CHECK_EQ(s->seek(1, 0), 11); CHECK_EQ(s->step(1), 11); CHECK_EQ(s->setLoop(true), 11); CHECK_EQ(s->setRange(0, 1), 11);
    CHECK_EQ(s->duration(), -1.0);
    s->play(0); r.player().advancing(); r.player().now = 7; s->stop();
    CHECK_EQ(s->state(), State::Paused); CHECK_EQ(s->time(), 7.0);
}

TEST(tracks) {
    Rig r;
    auto s = r.area();
    s->setEventMethod("m", 0);
    r.load(*s);
    r.drain(*s); r.names();
    int32_t sel = 0;
    CHECK_EQ(s->selectTrack(2, 1), 2); CHECK_EQ(s->selectTrack(2, -1), 2); CHECK_EQ(s->selectTrack(9, 1), 2); CHECK_EQ(s->selectTrack(1, 1), 0);
    CHECK_EQ(s->selectTrack(2, 3), 0);
    s->selectedTrack(2, sel); CHECK_EQ(sel, 2);  // unconfirmed
    s->onTrack(r.player().gen, r.player().trackOp, true);
    s->selectedTrack(2, sel); CHECK_EQ(sel, 3);
    CHECK(s->tracks()[2].isEnabled); CHECK(!s->tracks()[1].isEnabled);
    CHECK_EQ(s->setSubtitlesVisible(true), 0); s->onTrack(r.player().gen, r.player().trackOp, true);
    CHECK(s->subtitlesVisible());
    CHECK_EQ(s->setSubtitlesVisible(false), 0); s->onTrack(r.player().gen, r.player().trackOp, true);
    CHECK(!s->subtitlesVisible());
    s->selectedTrack(3, sel); CHECK_EQ(sel, -1);
    s->selectTrack(2, 2); s->onTrack(r.player().gen, r.player().trackOp, false);
    s->selectedTrack(2, sel); CHECK_EQ(sel, 3);
    r.drain(*s);
    CHECK_EQ(r.names(), std::string("trackChange trackChange trackChange error"));
    CHECK_EQ(s->seekToChapter(2), 0); r.player().finishSeek(); CHECK_EQ(s->time(), 4.0);
    CHECK_EQ(s->seekToChapter(3), 2);
}

// --- Events ---

TEST(time_events_have_no_backlog) {
    Rig r;
    auto s = r.area();
    s->setEventMethod("m", 0.25);
    r.load(*s);
    s->play(0); r.player().advancing(); r.drain(*s); r.names();
    *r.clock = 0.2; r.drain(*s); CHECK_EQ(r.names(), std::string());
    *r.clock = 30; r.player().now = 5; r.drain(*s); r.drain(*s);  // the form was blocked for 30 s
    CHECK_EQ(r.got.size(), size_t(1)); CHECK_EQ(Rig::num(r.got[0].info, "time"), 5.0); r.names();
    s->pause(); *r.clock = 60; r.drain(*s); r.drain(*s);
    CHECK_EQ(r.names(), std::string("pause"));
}

TEST(callback_reentrancy) {
    Rig r;
    auto s = r.area();
    r.load(*s);
    s->setEventMethod("first", 0);
    s->play(0); r.player().advancing(); s->pause();
    std::string log;
    s->drain([&](const std::string& m, const Event& e) { log += m + ":" + e.name + " "; s->setEventMethod("second", 0); s->drain([&](auto&, auto&) { log += "nested"; return true; }); return true; });
    CHECK_EQ(log, std::string("first:play "));  // the rest of the batch belonged to the old subscription
    s->play(0); r.player().advancing();
    log.clear();
    s->drain([&](const std::string& m, const Event& e) { log += m + ":" + e.name + " "; r.engine.close(s->id); return true; });
    CHECK_EQ(log, std::string("second:play "));
    s->drain([&](auto&, auto&) { log += "after close"; return true; });
    CHECK_EQ(log, std::string("second:play "));
    CHECK(r.player().closed);
}

TEST(callback_replaces_source) {
    Rig r;
    auto s = r.area();
    s->setEventMethod("m", 0);
    r.load(*s);
    s->play(0); r.player().advancing(); s->pause();
    std::string log;
    s->drain([&](auto&, const Event& e) { log += e.name; s->clear(); return true; });
    CHECK_EQ(log, std::string("ready"));
}

TEST(missing_method) {
    Rig r;
    auto s = r.area();
    s->setEventMethod("nowhere", 0);
    r.load(*s);
    int calls = 0;
    for (int i = 0; i < 3; ++i) s->drain([&](auto&, auto&) { ++calls; return false; });
    CHECK_EQ(calls, 1);
    CHECK_EQ(s->eventMethod(), std::string());
    CHECK_EQ(s->lastError().code, 2);
}

TEST(event_overflow) {
    Rig r;
    auto s = r.area();
    s->setEventMethod("m", 0);
    r.load(*s);
    for (int i = 0; i < 400; ++i) { s->play(0); r.player().advancing(); s->pause(); }
    size_t last = 1;
    for (int i = 0; i < 20 && last != r.got.size(); ++i) { last = r.got.size(); r.drain(*s); }
    CHECK_EQ(r.got.size(), size_t(256));
    CHECK_EQ(r.got.back().name, std::string("error"));
    CHECK_EQ(Rig::num(r.got.back().info, "code"), 10.0);
    double previous = 0;
    for (auto& g : r.got) { CHECK(Rig::num(g.info, "sequence") > previous); previous = Rig::num(g.info, "sequence"); }
    r.names();
    s->play(0); r.player().advancing(); r.drain(*s); CHECK_EQ(r.names(), std::string());
    s->setEventMethod("m", 0); s->pause(); r.drain(*s); CHECK_EQ(r.names(), std::string("pause"));
}

TEST(fullscreen_and_drop) {
    Rig r;
    Settings set; set.acceptFileDrop = true; set.keyboardControl = true;
    auto s = r.area(set);
    CHECK_EQ(s->setFullscreen(true), 11);  // no surface yet
    auto surface = std::make_shared<FakeSurface>();
    s->attachSurface(surface);
    s->setEventMethod("m", 0);
    CHECK_EQ(s->setFullscreen(true), 0);
    CHECK(!s->fullscreen());
    s->onFullscreen(true); s->onFullscreen(true);
    CHECK(s->fullscreen());
    s->dropped("/x.mp4");
    r.drain(*s);
    CHECK_EQ(r.names(), std::string("fullscreenChange dropFile"));
    CHECK_EQ(s->source(), std::string());
    r.load(*s);
    CHECK(r.engine.key(*s, Key::Space, false)); r.player().advancing(); CHECK_EQ(s->state(), State::Playing);
    CHECK(r.engine.key(*s, Key::Left, false)); r.player().finishSeek(); CHECK_EQ(s->time(), 0.0);
    CHECK(r.engine.key(*s, Key::M, false)); CHECK(r.player().muted);
    r.engine.close(s->id);
    CHECK(surface->detached); CHECK(!surface->fullscreen);
}

// --- Published shapes: contracts/results.json and the events of commands.json ---

static Value readJson(const char* name) {
    std::ifstream f(std::string(REPOSITORY) + name, std::ios::binary);
    Value v;
    CHECK(parseJson({std::istreambuf_iterator<char>(f), {}}, v));
    return v;
}
static const Object& asObject(const Value& v) { return *std::get<std::shared_ptr<Object>>(v.v); }
static std::string keys(const Object& o) { std::string s; for (auto& f : o) s += f.first + " "; return s; }
static void matches(const Object& schemas, const char* name, const Object& got) {
    const Object& want = asObject(*find(schemas, name));
    CHECK_EQ(keys(got), keys(want));
    static const char* const types[] = {"null", "boolean", "number", "text", "object", "array"};
    for (auto& f : want) {
        auto v = find(got, f.first.c_str());
        auto type = std::get<std::string>(f.second.v);
        if (v && type.find(types[v->v.index()]) == std::string::npos) { std::printf("  %s.%s is %s\n", name, f.first.c_str(), types[v->v.index()]); CHECK(false); }
    }
}
TEST(result_contracts) {
    Value file = readJson("contracts/results.json");
    const Object& c = asObject(file);
    Tags tags; tags.raw.push_back({"k", "v", "f", ""});
    Object t = toObject(tags), caps = toObject(Capabilities{});
    matches(c, "MediaInfo", toObject(MediaInfo{})); matches(c, "Track", toObject(Track{})); matches(c, "Tags", t); matches(c, "Error", toObject(ErrorInfo{})); matches(c, "Capabilities", caps);
    matches(c, "RawTag", asObject((*std::get<std::shared_ptr<Array>>(find(t, "raw")->v))[0]));
    matches(c, "HardwareDecode", asObject(*find(caps, "hardwareDecode"))); matches(c, "Features", asObject(*find(caps, "features")));
    matches(c, "Chapter", asObject(toArray(std::vector<Chapter>{{"a", 0, 1}})[0]));
}
TEST(event_contracts) {
    Value file = readJson("commands.json");
    const Object& events = asObject(*find(asObject(file), "events"));
    std::string common;
    for (auto& f : *std::get<std::shared_ptr<Array>>(find(asObject(file), "eventFields")->v)) common += std::get<std::string>(f.v) + " ";
    Rig r;
    Settings set; set.acceptFileDrop = true;
    auto s = r.area(set);
    s->setEventMethod("m", 0.1);
    r.load(*s);
    s->play(0); r.player().advancing(); *r.clock += 1; s->onWaiting(1); r.player().advancing(); s->onStalled(1); s->pause(); s->seek(1, 0); r.player().finishSeek(); s->onFullscreen(true); s->dropped("/x"); s->onFailed(1, {kBackend, "playback"});
    r.drain(*s); r.drain(*s);
    std::set<std::string> seen;
    for (auto& g : r.got) {
        auto extra = find(events, g.name.c_str());
        CHECK(extra != nullptr);
        if (!extra) continue;
        std::string want = common;
        for (auto& f : *std::get<std::shared_ptr<Array>>(extra->v)) want += std::get<std::string>(f.v) + " ";
        CHECK_EQ(keys(g.info), want);
        seen.insert(g.name);
    }
    for (auto n : {"ready", "play", "buffering", "pause", "seeked", "fullscreenChange", "dropFile", "error"}) if (!seen.count(n)) { std::printf("  not seen: %s\n", n); CHECK(false); }
}

// --- Images ---

TEST(pictures) {
    Rig r;
    int off = status(r.engine.call(1, cmd::NewOffscreenArea, {}));
    CHECK_EQ(status(r.engine.call(1, cmd::SetSource, {A(off), A("/a.mp4")})), 0);
    auto pic = [&](double t, int w, int h) { return r.engine.call(1, cmd::GetPicture, {A(off), A(t), A(w), A(h)}); };
    CHECK_EQ(pic(1.01, 320, 180).image.width, 101);
    CHECK_EQ(pic(1.01, 320, 180).image.time, 1.0);
    CHECK_EQ(pic(10, 0, 0).image.width, 0); CHECK_EQ(lastCode(r.engine, 1, 0), 8);
    CHECK_EQ(pic(-2, 0, 0).image.width, 0); CHECK_EQ(lastCode(r.engine, 1, 0), 2);
    CHECK_EQ(status(r.engine.call(1, cmd::Seek, {A(off), A(2.0)})), 0);
    CHECK_EQ(status(r.engine.call(1, cmd::StepFrame, {A(off), A(3)})), 0);
    CHECK(std::fabs(pic(-1, 0, 0).image.time - 2.1) < 1e-9);
    auto save = [&](const char* p, const char* f) { return status(r.engine.call(1, cmd::CaptureToFile, {A(off), A(p), A(1), A(f)})); };
    CHECK_EQ(save("/out.png", "PNG"), 0); CHECK_EQ(save("/out.png", "png"), 13); CHECK_EQ(save("/a.mp4", "png"), 2);
    CHECK_EQ(save("rel.png", "png"), 2); CHECK_EQ(save("/o.gif", "gif"), 2); CHECK_EQ(save("/o.jpg", "Jpeg"), 0);
    CHECK_EQ(r.engine.call(1, cmd::GetFilePicture, {A("/a.mp4"), A(2.0), A(108)}).image.height, 192);
    r.be->media.info.hasVideo = false;
    r.engine.call(1, cmd::SetSource, {A(off), A("/audio.mp3")});
    pic(0, 0, 0); CHECK_EQ(lastCode(r.engine, 1, 0), 9);
    r.engine.call(1, cmd::GetArtwork, {A(off)}); CHECK_EQ(lastCode(r.engine, 1, 0), 0);  // no art is not an error
    r.be->media.artwork = {1, 2, 3};
    r.engine.call(1, cmd::SetSource, {A(off), A("/audio.mp3")});
    CHECK_EQ(pic(0, 0, 0).picture.size(), size_t(3)); CHECK_EQ(pic(0, 100, 50).image.width, 50);
}

TEST(capture_is_cancelled) {
    Rig r;
    int off = status(r.engine.call(1, cmd::NewOffscreenArea, {}));
    r.engine.call(1, cmd::SetSource, {A(off), A("/a.mp4"), A(Object{{"timeout", 1.0}})});
    auto reader = r.be->readers.back();
    *reader->hold = true;
    int32_t result = 0;
    std::thread t([&] { result = status(r.engine.call(5, cmd::CaptureToFile, {A(off), A("/x.png"), A(1), A("png")})); });
    CHECK(Rig::until([&] { return reader->frames > 0; }));
    r.engine.call(1, cmd::DeleteOffscreenArea, {A(off)});
    t.join();
    CHECK_EQ(result, 15); CHECK(r.be->files.empty());
    off = status(r.engine.call(1, cmd::NewOffscreenArea, {}));
    r.engine.call(1, cmd::SetSource, {A(off), A("/a.mp4"), A(Object{{"timeout", 0.05}})});
    *r.be->readers.back()->hold = true;
    CHECK_EQ(status(r.engine.call(1, cmd::CaptureToFile, {A(off), A("/x.png"), A(1), A("png")})), 12);
    *r.be->readers.back()->hold = false;
    std::this_thread::sleep_for(std::chrono::milliseconds(20));
    CHECK(r.be->files.empty());
}

TEST(pool_limits) {
    WorkPool pool(2, 4, 1);
    std::atomic<bool> go{false};
    std::atomic<int> peak{0}, now{0};
    auto heavy = [&] { int n = ++now; peak = std::max(peak.load(), n); while (!go) std::this_thread::yield(); --now; };
    int accepted = 0;
    pool.submit(heavy, true);
    CHECK(Rig::until([&] { return now == 1; }));
    for (int i = 0; i < 10; ++i) accepted += pool.submit(heavy, true);
    CHECK_EQ(accepted, 4);
    CHECK_EQ(pool.call(std::make_shared<CancelToken>(), after(1), false, [] { return 0; }), int32_t(kResourceLimit));
    go = true;
    Rig::until([&] { return now == 0; });
    CHECK_EQ(peak.load(), 1);
}

TEST(stress_open_play_close) {
    Rig r;
    std::atomic<bool> stop{false};
    std::atomic<int> bad{0}, done{0};
    std::vector<std::thread> workers;
    for (int w = 0; w < 3; ++w) workers.emplace_back([&, w] {
        while (!stop) { auto x = r.engine.call(10 + w, cmd::GetFilePicture, {A("/a.mp4"), A(1.0), A(100)}); if (x.image.width != 100) ++bad; ++done; }
    });
    std::vector<std::weak_ptr<Session>> weak;
    for (int i = 0; i < 100; ++i) {
        auto s = r.area();
        weak.push_back(s);
        s->setSource({false, "/a", "/a"}, {});
        if (i % 2) { Rig::until([&] { return r.opensOf(size_t(i)) == 1; }); r.player(size_t(i)).opened(); s->play(0); r.player(size_t(i)).advancing(); }
        r.engine.close(s->id);
    }
    stop = true;
    for (auto& t : workers) t.join();
    CHECK_EQ(bad.load(), 0); CHECK(done > 0);
    CHECK(Rig::until([&] { return std::all_of(weak.begin(), weak.end(), [](auto& x) { return x.expired(); }); }));
}

int main(int argc, char** argv) { return runTests(argc, argv); }
