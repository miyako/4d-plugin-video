#include "Win.h"

#include <windowsx.h>

#include <deque>
#include <utility>

namespace vid {

// One thread per player, in the multithreaded apartment, owns the engine, the Direct3D device and the swap chain. Calls are
// queued to it and events of the engine are forwarded to it, so that nothing here needs a lock except the clock and the queue.
// The child window lives on the thread of its parent and only talks to the player through the same queue.

struct View {  // what the player draws into; the surface replaces it as a whole
    HWND window = nullptr;
    int w = 0, h = 0;                    // client size in pixels
    double areaX = 0, areaY = 0, areaW = 0, areaH = 0;  // the full area relative to the client origin
    bool shown = false;
};

class WinPlayer;

class Notify : public Microsoft::WRL::RuntimeClass<Microsoft::WRL::RuntimeClassFlags<Microsoft::WRL::ClassicCom>, IMFMediaEngineNotify> {
public:
    std::function<void(DWORD, DWORD_PTR, DWORD)> forward;
    STDMETHODIMP EventNotify(DWORD event, DWORD_PTR p1, DWORD p2) override { forward(event, p1, p2); return S_OK; }
};

// The clock of an audio file on a computer that cannot play sound, which the engine refuses to open. It runs silently instead.
class SilentClock {
public:
    void start(double rate) { std::lock_guard<std::mutex> l(m_); at_ = read(); from_ = SteadyClock::now(); rate_ = rate; }
    void stop() { start(0); }
    void set(double t) { std::lock_guard<std::mutex> l(m_); at_ = t; from_ = SteadyClock::now(); }
    void reset(double end) { std::lock_guard<std::mutex> l(m_); at_ = rate_ = 0; end_ = end; }
    double time() { std::lock_guard<std::mutex> l(m_); return read(); }

private:
    std::mutex m_;
    SteadyClock::time_point from_{};
    double at_ = 0, rate_ = 0, end_ = -1;  // end_ < 0: unknown
    double read() {
        double t = std::max(0.0, at_ + rate_ * std::chrono::duration<double>(SteadyClock::now() - from_).count());
        return end_ >= 0 ? std::min(t, end_) : t;
    }
};

struct PlayerQueue {  // outlives the player object while a callback can still arrive
    std::mutex m;
    std::deque<std::function<void(WinPlayer&)>> work;
    HANDLE wake = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    bool stop = false;
    ~PlayerQueue() { CloseHandle(wake); }
    void post(std::function<void(WinPlayer&)> f) {
        { std::lock_guard<std::mutex> l(m); if (stop) return; work.push_back(std::move(f)); }
        SetEvent(wake);
    }
};

class WinPlayer : public IPlayer {
public:
    explicit WinPlayer(std::weak_ptr<IPlayerSink> s) : sink_(std::move(s)), queue_(std::make_shared<PlayerQueue>()) { thread_ = std::thread([this] { run(); }); }
    ~WinPlayer() override {
        { std::lock_guard<std::mutex> l(queue_->m); queue_->stop = true; }
        SetEvent(queue_->wake);
        stopOpening();
        // The last reference can be dropped by this player's own thread, inside a notification.
        if (thread_.get_id() != std::this_thread::get_id()) { thread_.join(); return; }
        stopEngine();
        releaseDevice();
        destroyedHere = true;  // run() sees this and touches no member again
        thread_.detach();
    }

    // --- IPlayer, any thread ---
    void open(uint64_t gen, std::shared_ptr<IReader> r) override {
        auto reader = std::static_pointer_cast<WinReader>(r);
        queue_->post([gen, reader](WinPlayer& p) { p.reader_ = reader; p.origin_ = reader->origin; p.gen_ = gen; p.seekOp_ = 0; p.opened_ = p.wanted_ = p.restored_ = false; p.boundEnd_ = -1; p.track_ = 0; p.noSound_ = !hasSoundDevice(); p.start(); });
    }
    void close() override { stopOpening(); queue_->post([](WinPlayer& p) { ++p.gen_; p.reader_.reset(); p.stopEngine(); p.clearPicture(); }); }
    void play(double rate) override {
        whenSettled([rate](WinPlayer& p) {
            if (p.silent_) {
                p.wanted_ = true;
                p.rate_ = rate;
                p.clock_.start(rate);
                p.tell([&](IPlayerSink& s) { s.onAdvancing(p.gen_); });
                return;
            }
            if (!p.engine_) return;
            p.wanted_ = true;
            p.unpark();
            p.rate_ = rate;
            p.engine_->SetDefaultPlaybackRate(rate);
            p.engine_->SetPlaybackRate(rate);
            HRESULT hr = p.engine_->Play();
            if (FAILED(hr)) p.fail(fromHResult(hr, "playback"));
        });
    }
    void pause() override { whenSettled([](WinPlayer& p) { p.wanted_ = false; if (p.silent_) p.clock_.stop(); if (p.engine_) p.engine_->Pause(); }); }
    void seek(uint64_t op, double t, double tolerance) override {
        whenSettled([=](WinPlayer& p) {
            if (p.silent_) { p.clock_.set(t); p.tell([&](IPlayerSink& s) { s.onSeeked(p.gen_, op, true, t); }); return; }
            if (!p.engine_) return;
            p.seekOp_ = op;
            p.seeking_ = true;
            p.park(t, tolerance > 0);
            HRESULT hr = p.engine_->SetCurrentTimeEx(t + p.origin_, tolerance > 0 ? MF_MEDIA_ENGINE_SEEK_MODE_APPROXIMATE : MF_MEDIA_ENGINE_SEEK_MODE_NORMAL);
            if (FAILED(hr)) { p.seeking_ = false; p.tell([&](IPlayerSink& s) { s.onSeeked(p.gen_, op, false, p.now()); }); }
            p.expectFrames();
        });
    }
    void setBounds(double, double end) override { queue_->post([end](WinPlayer& p) { p.boundEnd_ = end; }); }
    void setVolume(double v, bool muted) override { queue_->post([=](WinPlayer& p) { p.volume_ = v; p.muted_ = muted; p.applyVolume(); }); }
    void selectTrack(uint64_t op, TrackType type, int32_t id) override {
        whenSettled([=](WinPlayer& p) {
            uint64_t g = p.gen_;
            // Without a playback device there is nothing to switch; a later restart or device takes the chosen track.
            if (type == TrackType::Audio && p.noSound_ && p.opened_ && p.reader_->audioStreams.count(id)) { p.track_ = id; p.tell([&](IPlayerSink& s) { s.onTrack(g, op, true); }); return; }
            ComPtr<IMFMediaSource> source;
            // The present stream goes on until the new source is open; a failure changes nothing.
            if (type != TrackType::Audio || !p.engine_ || !p.opened_ || p.openTrack(id, source)) { p.tell([&](IPlayerSink& s) { s.onTrack(g, op, false); }); return; }
            p.track_ = id;
            p.reload(source);
            p.trackOp_ = op;
        });
    }
    double time() override {
        if (restoring_) return heldTime_;
        if (silent_) return clock_.time();
        ComPtr<IMFMediaEngineEx> e = shared();
        if (double parked = parked_; e && parked >= 0) return parked;
        return e ? std::max(0.0, e->GetCurrentTime() - origin_) : -1;
    }
    double bufferedEnd() override {
        if (restoring_) return -1;
        ComPtr<IMFMediaEngineEx> e = shared();
        ComPtr<IMFMediaTimeRange> r;
        if (!e || FAILED(e->GetBuffered(&r))) return -1;
        double t = e->GetCurrentTime();
        for (DWORD i = 0; i < r->GetLength(); ++i) {
            double a = 0, b = 0;
            if (SUCCEEDED(r->GetStart(i, &a)) && SUCCEEDED(r->GetEnd(i, &b)) && a <= t && t <= b) return std::max(0.0, b - origin_);
        }
        return -1;
    }
    void describe(Media& m) override {  // from onOpened, on the player's own thread
        if (silent_) { m.canFast = m.canSlow = true; return; }
        if (!engine_) return;
        m.canReverse = engine_->IsPlaybackRateSupported(-1);
        m.canFastReverse = engine_->IsPlaybackRateSupported(-2);
        m.canSlowReverse = engine_->IsPlaybackRateSupported(-0.5);
        m.canFast = engine_->IsPlaybackRateSupported(4);
        m.canSlow = engine_->IsPlaybackRateSupported(0.25);
        if (!reader_ || !reader_->source.remote) return;
        MediaInfo& i = m.info;
        double d = engine_->GetDuration();
        i.live = std::isinf(d);
        i.duration = std::isfinite(d) ? d : -1;
        ComPtr<IMFMediaTimeRange> r;
        i.seekable = !i.live && SUCCEEDED(engine_->GetSeekable(&r)) && r->GetLength() > 0;
        i.hasVideo = engine_->HasVideo();
        if (!noSound_) i.hasAudio = engine_->HasAudio();  // else the reader's answer counts
        DWORD w = 0, h = 0;
        if (!i.width && i.hasVideo && SUCCEEDED(engine_->GetNativeVideoSize(&w, &h))) { i.width = i.encodedWidth = int32_t(w); i.height = i.encodedHeight = int32_t(h); }
    }
    ErrorInfo currentFrame(Image& out) override {
        // Runs on a pool worker: the player's thread copies, because it owns the device context.
        struct Reply { std::mutex m; std::condition_variable cv; bool done = false; ErrorInfo e; Image image; };
        auto r = std::make_shared<Reply>();
        queue_->post([r](WinPlayer& p) {
            Image i;
            ErrorInfo e = p.copyPicture(i);
            { std::lock_guard<std::mutex> l(r->m); r->e = std::move(e); r->image = std::move(i); r->done = true; }
            r->cv.notify_all();
        });
        std::unique_lock<std::mutex> l(r->m);
        if (!r->cv.wait_for(l, std::chrono::seconds(2), [&] { return r->done; })) return {kTimeout, "frame"};
        out = std::move(r->image);
        return r->e;
    }

    // --- From the surface ---
    std::shared_ptr<PlayerQueue> queue() { return queue_; }
    void setView(const View& v) {
        if (v.window != view_.window) { target_.Reset(); if (d2d_) d2d_->SetTarget(nullptr); chain_.Reset(); if (context_) { context_->ClearState(); context_->Flush(); } }
        view_ = v;
        draw();
        expectFrames();
    }
    void lose() { recover(DXGI_ERROR_DEVICE_REMOVED); }
    void setDisplay(DisplayMode m, uint32_t rgb, int32_t w, int32_t h) { mode_ = m; rgb_ = rgb; picture_ = {w, h}; draw(); }

private:
    std::weak_ptr<IPlayerSink> sink_;
    std::shared_ptr<PlayerQueue> queue_;
    std::thread thread_;

    std::mutex engineMutex_;  // guards only the pointer that time() reads
    ComPtr<IMFMediaEngineEx> engine_;
    ComPtr<Notify> notify_;
    std::shared_ptr<WinReader> reader_;
    uint64_t gen_ = 0, seekOp_ = 0, trackOp_ = 0, engineNumber_ = 0;
    bool checkPicture_ = false;  // see nudge
    bool loaded_ = false, opened_ = false, wanted_ = false, seeking_ = false, restored_ = false, muted_ = false;
    std::atomic<double> origin_{0};  // see WinReader; every other time in this class is a published one
    double rate_ = 1, volume_ = 1, boundEnd_ = -1, pictureTime_ = 0, firstPicture_ = 0;
    int32_t track_ = 0;
    // A lost device and a new audio track both replace the engine: same source, position and intent. Until that is done the clock
    // is held and transport calls wait.
    std::atomic<bool> restoring_{false};
    bool noSound_ = false;            // no playback device when the source was opened: the engine gets it without sound
    std::atomic<bool> silent_{false};  // and it has no video either: no engine, clock_ counts
    SilentClock clock_;
    std::atomic<double> heldTime_{0};
    // The engine refuses to seek past its duration, which ignores the origin: the last pictures are then reached by single steps, and
    // this is the published position until the next transport call. An exact seek sets it as well. Negative: the engine's clock counts.
    std::atomic<double> parked_{-1};
    int steps_ = 0, nudges_ = 0;
    ComPtr<IMFMediaSource> source_;  // set when the engine does not open the source itself
    std::vector<std::function<void(WinPlayer&)>> later_;
    Cancel opening_;  // guarded by the queue's mutex
    SteadyClock::time_point framesUntil_{}, loadedUntil_{}, checkAt_{};

    ComPtr<ID3D11Device> device_;
    ComPtr<ID3D11DeviceContext> context_;
    ComPtr<IMFDXGIDeviceManager> manager_;
    UINT managerToken_ = 0;
    ComPtr<ID2D1Factory1> factory_;
    ComPtr<ID2D1DeviceContext> d2d_;
    ComPtr<IDXGISwapChain1> chain_;
    ComPtr<ID2D1Bitmap1> target_, pictureBitmap_;
    ComPtr<ID3D11Texture2D> pictureTexture_;  // the last frame, kept for redraws and for streams that cannot be read twice
    bool havePicture_ = false;
    View view_;
    DisplayMode mode_ = DisplayMode::Fit;
    uint32_t rgb_ = 0;
    SizeI picture_;

    ComPtr<IMFMediaEngineEx> shared() { std::lock_guard<std::mutex> l(engineMutex_); return engine_; }
    template <class F> void tell(F f) { if (auto s = sink_.lock()) f(*s); }
    void whenSettled(std::function<void(WinPlayer&)> f) {
        queue_->post([f = std::move(f)](WinPlayer& p) { if (p.restoring_) p.later_.push_back(f); else f(p); });
    }
    void resume() {
        restoring_ = false;
        expectFrames();
        if (uint64_t op = std::exchange(trackOp_, 0)) tell([&](IPlayerSink& s) { s.onTrack(gen_, op, true); });
        if (uint64_t op = std::exchange(seekOp_, 0)) tell([&](IPlayerSink& s) { s.onSeeked(gen_, op, true, now()); });  // the restart was made at its target
        for (auto& f : std::exchange(later_, {})) whenSettled(std::move(f));  // again through the queue: one of them can reload again
        // Last, so that a pause or a seek that waited comes before any sound.
        if (wanted_) whenSettled([](WinPlayer& p) { if (p.wanted_ && p.engine_) { p.unpark(); p.engine_->SetDefaultPlaybackRate(p.rate_); p.engine_->SetPlaybackRate(p.rate_); p.engine_->Play(); } });
    }
    double now() { return silent_ ? clock_.time() : engine_ && parked_ >= 0 ? double(parked_) : engine_ ? std::max(0.0, engine_->GetCurrentTime() - origin_) : -1; }
    void fail(ErrorInfo e) { uint64_t g = gen_; tell([&](IPlayerSink& s) { s.onFailed(g, std::move(e)); }); }
    void applyVolume() { if (engine_) { engine_->SetVolume(volume_); engine_->SetMuted(muted_); } }
    void expectFrames() { framesUntil_ = SteadyClock::now() + std::chrono::seconds(1); }

    // --- The thread ---
    void run() {
        HRESULT com = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
        HANDLE timer = CreateWaitableTimerExW(nullptr, nullptr, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);
        if (!timer) timer = CreateWaitableTimerExW(nullptr, nullptr, 0, TIMER_ALL_ACCESS);  // before Windows 10 1803: about 15 ms
        auto queue = queue_;
        for (;;) {
            // Nothing to present: sleep until the next call or event. Otherwise look for a frame about twice per refresh.
            // The engine completes a seek only while it is asked for frames, however long that takes.
            bool active = silent_ ? wanted_ : engine_ && (opened_ || loaded_) && (wanted_ || loaded_ || seeking_ || restoring_ || SteadyClock::now() < framesUntil_);
            if (active) {
                LARGE_INTEGER due;
                due.QuadPart = view_.shown ? -60000 : -100000;  // 6 ms; 10 ms when only the range end matters
                SetWaitableTimer(timer, &due, 0, nullptr, nullptr, FALSE);
                HANDLE both[] = {queue->wake, timer};
                WaitForMultipleObjects(2, both, FALSE, 100);
            } else {
                WaitForSingleObject(queue->wake, INFINITE);
            }
            bool stop = false;
            for (;;) {
                std::function<void(WinPlayer&)> f;
                {
                    std::lock_guard<std::mutex> l(queue->m);
                    stop = queue->stop;
                    if (stop || queue->work.empty()) break;
                    f = std::move(queue->work.front());
                    queue->work.pop_front();
                }
                f(*this);
                // A notification can have dropped the last reference: nothing of this object may be touched then.
                { std::lock_guard<std::mutex> l(queue->m); stop = queue->stop; }
                if (stop) break;
            }
            if (stop) break;
            if (active) tick();
            { std::lock_guard<std::mutex> l(queue->m); stop = queue->stop; }
            if (stop) break;
        }
        CloseHandle(timer);
        if (!destroyedHere) {
            stopEngine();
            releaseDevice();
        }
        if (SUCCEEDED(com)) CoUninitialize();
    }
    static inline thread_local bool destroyedHere = false;

    void tick() {
        if (silent_) {
            double end = boundEnd_ >= 0 ? boundEnd_ : reader_ ? reader_->length : -1;
            if (!wanted_ || !(rate_ < 0 ? now() <= 0 : end >= 0 && now() >= end)) return;
            wanted_ = false;
            clock_.stop();
            uint64_t g = gen_;
            tell([&](IPlayerSink& s) { s.onEnded(g); });
            return;
        }
        if (!engine_) return;
        if (gFaults & kFaultSlowRestore && loaded_ && restoring_ && SteadyClock::now() < loadedUntil_ + std::chrono::seconds(1)) return;
        if (loaded_ && SteadyClock::now() > loadedUntil_) { checkPicture_ = true; checkAt_ = SteadyClock::now(); begin(); return; }  // not announced: see nudge
        LONGLONG pts = 0;
        HRESULT hr = engine_->HasVideo() ? engine_->OnVideoStreamTick(&pts) : S_FALSE;
        if (hr == DXGI_ERROR_DEVICE_REMOVED || hr == DXGI_ERROR_DEVICE_RESET) { recover(hr); return; }
        bool past = wanted_ && !seeking_ && !restoring_ && rate_ > 0 && boundEnd_ >= 0 && now() >= boundEnd_ - 1e-4;
        double at = std::max(0.0, seconds(pts) - origin_);
        // While paused, a picture after the position asked for comes from a step or an older seek. The first one of a file can start late.
        double asked = parked_;
        bool ahead = asked >= 0 && havePicture_ && !wanted_ && at > asked + 0.002 && at > firstPicture_ + 0.002;
        if (hr != S_OK && checkPicture_ && !wanted_ && !seeking_ && !loaded_ && !restoring_ && SteadyClock::now() > checkAt_) nudge();
        // A frame that begins at or after the end of the range is never shown.
        if (hr == S_OK && !ahead && !(boundEnd_ >= 0 && at >= boundEnd_ - 1e-4 && wanted_)) { if (take(at)) { draw(); if (!wanted_ && !seeking_ && !loaded_ && !restoring_) stepToEnd(); } }
        if (hr == S_OK && loaded_) { begin(); return; }
        if (past) {
            wanted_ = false;
            engine_->Pause();
            uint64_t g = gen_;
            tell([&](IPlayerSink& s) { s.onEnded(g); });
        }
    }

    // --- Engine ---
    void start(ComPtr<IMFMediaSource> source = nullptr) {
        stopEngine();
        if (!source) clearPicture();  // a new track keeps the frame on screen meanwhile
        // Without a playback device the engine waits two seconds for one at every start, and refuses files that only have sound.
        if (reader_ && noSound_ && !reader_->audioStreams.empty()) {
            if (reader_->videoStream == kNoStream) { startSilent(); return; }
            if (!source) if (ErrorInfo e = openSource(source)) { fail(std::move(e)); return; }
            source = withOneAudio(std::move(source), kNoStream);
        }
        source_ = std::move(source);
        if (!reader_) return;
        HRESULT hr = makeDevice();
        ComPtr<IMFMediaEngineClassFactory> factory;
        ComPtr<IMFAttributes> a;
        ComPtr<IMFMediaEngine> engine;
        if (SUCCEEDED(hr)) hr = CoCreateInstance(CLSID_MFMediaEngineClassFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory));
        if (SUCCEEDED(hr)) hr = mediaApi().CreateAttributes(&a, 4);
        notify_ = Microsoft::WRL::Make<Notify>();
        uint64_t number = ++engineNumber_;
        std::weak_ptr<PlayerQueue> queue = queue_;
        notify_->forward = [queue, number](DWORD event, DWORD_PTR p1, DWORD p2) {
            if (auto q = queue.lock()) q->post([=](WinPlayer& p) { if (number == p.engineNumber_ && p.engine_) p.onEvent(event, p1, p2); });
        };
        if (SUCCEEDED(hr)) hr = a->SetUnknown(MF_MEDIA_ENGINE_CALLBACK, notify_.Get());
        if (SUCCEEDED(hr)) hr = a->SetUnknown(MF_MEDIA_ENGINE_DXGI_MANAGER, manager_.Get());
        if (SUCCEEDED(hr)) hr = a->SetUINT32(MF_MEDIA_ENGINE_VIDEO_OUTPUT_FORMAT, DXGI_FORMAT_B8G8R8A8_UNORM);
        if (SUCCEEDED(hr) && source_) hr = a->SetUnknown(MF_MEDIA_ENGINE_EXTENSION, extensionFor(source_).Get());
        if (SUCCEEDED(hr)) hr = factory->CreateInstance(0, a.Get(), &engine);
        ComPtr<IMFMediaEngineEx> ex;
        if (SUCCEEDED(hr)) hr = engine.As(&ex);
        if (FAILED(hr)) { fail(fromHResult(hr, "open", mediaApi().ok ? kBackend : kCodecMissing)); return; }
        { std::lock_guard<std::mutex> l(engineMutex_); engine_ = ex; }
        applyVolume();
        ex->SetAutoPlay(FALSE);
        ex->SetPreload(MF_MEDIA_ENGINE_PRELOAD_AUTOMATIC);
        std::wstring name = source_ ? L"vidsource:" : wide(reader_->source.path);
        BSTR url = SysAllocString(name.c_str());
        if (source_ || reader_->source.remote) hr = ex->SetSource(url);
        else {
            ComPtr<IMFByteStream> bytes;
            hr = mediaApi().CreateFile_(MF_ACCESSMODE_READ, MF_OPENMODE_FAIL_IF_NOT_EXIST, MF_FILEFLAGS_NONE, name.c_str(), &bytes);
            if (SUCCEEDED(hr)) hr = ex->SetSourceFromByteStream(bytes.Get(), url);
        }
        // Setting a source starts loading it. A call to Load would abort that and start again, with a source already shut down.
        SysFreeString(url);
        if (FAILED(hr)) fail(fromHResult(hr, "open"));
    }
    void stopEngine() {
        ++engineNumber_;
        ComPtr<IMFMediaEngineEx> e;
        { std::lock_guard<std::mutex> l(engineMutex_); e = std::move(engine_); engine_ = nullptr; }
        if (e) { e->Pause(); e->Shutdown(); }
        if (source_) source_->Shutdown();
        source_.Reset();
        seeking_ = restoring_ = loaded_ = checkPicture_ = silent_ = false;
        parked_ = -1;
        trackOp_ = 0;
        later_.clear();
    }
    void startSilent() {
        clock_.reset(reader_->length);
        silent_ = opened_ = true;
        uint64_t g = gen_;
        tell([&](IPlayerSink& s) { s.onOpened(g); });
    }
    ErrorInfo openTrack(int32_t id, ComPtr<IMFMediaSource>& out) {
        auto stream = reader_->audioStreams.find(id);
        if (stream == reader_->audioStreams.end()) return {kInvalidParameter, "track"};
        ComPtr<IMFMediaSource> whole;
        ErrorInfo e = openSource(whole);
        if (!e) out = withOneAudio(whole, stream->second);
        return e;
    }
    ErrorInfo openSource(ComPtr<IMFMediaSource>& out) {  // waits for it
        Cancel cancel;
        { std::lock_guard<std::mutex> l(queue_->m); if (queue_->stop) return {kCancelled, "track"}; cancel = opening_ = std::make_shared<CancelToken>(); }
        return openMediaSource(reader_->source, cancel, out);
    }
    void stopOpening() {  // any thread
        Cancel c;
        { std::lock_guard<std::mutex> l(queue_->m); c = std::exchange(opening_, nullptr); }
        if (c) c->cancel();
    }
    void reload(ComPtr<IMFMediaSource> source) {
        double at = now();
        bool wanted = wanted_;
        heldTime_ = at;
        // Calls that already wait are kept: stopEngine drops them, because it also ends a generation.
        auto later = std::exchange(later_, {});
        start(std::move(source));
        if (!engine_) return;
        later_ = std::move(later);
        wanted_ = wanted;
        restoring_ = true;
    }
    void unpark() { parked_ = -1; checkPicture_ = false; }  // playback delivers its own pictures
    void park(double t, bool approximate) {
        steps_ = nudges_ = 0;
        parked_ = approximate && !pastEngine(t) ? -1 : t;
    }
    bool pastEngine(double t) {
        double d = engine_->GetDuration();
        return origin_ > 0 && std::isfinite(d) && t + origin_ > d;
    }
    bool stepToEnd() {  // after the seek and after every step; false when the picture is there
        double t = parked_, rate = reader_ ? reader_->frameRate : 0;
        if (t < 0 || !pastEngine(t) || rate <= 0 || steps_ >= 8) return false;
        double last = std::min(t, reader_->length - 0.5 / rate);
        if (havePicture_ && std::floor((pictureTime_ + 0.002) * rate) >= std::floor((last + 0.002) * rate)) return false;
        ++steps_;
        engine_->FrameStep(TRUE);
        checkPicture_ = true;
        checkAt_ = SteadyClock::now() + std::chrono::milliseconds(60);
        expectFrames();
        return true;
    }
    // A seek while paused sometimes ends without a new picture from the engine, or with one of the former position. One step forward
    // then usually delivers the right one; otherwise the seek is repeated. The last attempt is a seek, which leaves the engine at the
    // position. Pictures that last longer than the nominal rate go through this for nothing, and `ahead` keeps the right one.
    void nudge() {
        checkPicture_ = false;
        double t = now(), rate = reader_ ? reader_->frameRate : 0;
        auto number = [rate](double x) { return std::floor((x + 0.002) * (rate > 0 ? rate : 30)); };
        if (!engine_->HasVideo() || stepToEnd() || (havePicture_ && number(pictureTime_) == number(t)) || ++nudges_ > 4) return;
        parked_ = t;  // the step can move the engine's clock
        checkPicture_ = true;
        checkAt_ = SteadyClock::now() + std::chrono::milliseconds(60);
        if (nudges_ % 2) engine_->FrameStep(TRUE);
        else engine_->SetCurrentTimeEx(t + origin_, MF_MEDIA_ENGINE_SEEK_MODE_NORMAL);
        expectFrames();
    }
    void begin() {  // the source is loaded and its first picture is taken
        loaded_ = false;
        if (restoring_) {  // continues at SEEKED
            park(heldTime_, false);
            if (FAILED(engine_->SetCurrentTimeEx(heldTime_ + origin_, MF_MEDIA_ENGINE_SEEK_MODE_NORMAL))) resume();
            return;
        }
        opened_ = true;
        expectFrames();
        uint64_t g = gen_;
        tell([&](IPlayerSink& s) { s.onOpened(g); });
    }
    void onEvent(DWORD event, DWORD_PTR p1, DWORD p2) {
        uint64_t g = gen_;
        switch (event) {
            case MF_MEDIA_ENGINE_EVENT_LOADEDDATA:
                if (opened_ && !restoring_) break;
                // A seek that overtakes the first picture can leave the engine without a picture until it plays.
                loaded_ = true;
                loadedUntil_ = SteadyClock::now() + std::chrono::milliseconds(200);
                if (!engine_->HasVideo()) begin();
                break;
            case MF_MEDIA_ENGINE_EVENT_SEEKED:
                seeking_ = false;
                checkPicture_ = true;
                checkAt_ = SteadyClock::now() + std::chrono::milliseconds(60);
                expectFrames();
                if (restoring_) {
                    resume();
                } else if (uint64_t op = std::exchange(seekOp_, 0)) {
                    double t = now();
                    tell([&](IPlayerSink& s) { s.onSeeked(g, op, true, t); });
                }
                break;
            case MF_MEDIA_ENGINE_EVENT_PLAYING: if (wanted_) tell([&](IPlayerSink& s) { s.onAdvancing(g); }); break;
            case MF_MEDIA_ENGINE_EVENT_WAITING: case MF_MEDIA_ENGINE_EVENT_BUFFERINGSTARTED: if (wanted_ && !seeking_ && !restoring_) tell([&](IPlayerSink& s) { s.onWaiting(g); }); break;
            case MF_MEDIA_ENGINE_EVENT_STALLED: tell([&](IPlayerSink& s) { s.onStalled(g); }); break;
            case MF_MEDIA_ENGINE_EVENT_ENDED:
                if (wanted_) { wanted_ = false; tell([&](IPlayerSink& s) { s.onEnded(g); }); }
                break;
            case MF_MEDIA_ENGINE_EVENT_ERROR: {
                auto hr = HRESULT(p2);
                if (hr == DXGI_ERROR_DEVICE_REMOVED || hr == DXGI_ERROR_DEVICE_RESET) { recover(hr); break; }
                // The playback device went away since the source was opened. Go on without sound.
                if (!noSound_ && reader_ && !reader_->audioStreams.empty() && !hasSoundDevice()) { goSilent(); break; }
                int32_t code = p1 == MF_MEDIA_ENGINE_ERR_NETWORK ? kIO : p1 == MF_MEDIA_ENGINE_ERR_DECODE ? kBackend : p1 == MF_MEDIA_ENGINE_ERR_SRC_NOT_SUPPORTED ? kUnsupportedContainer
                             : p1 == MF_MEDIA_ENGINE_ERR_ENCRYPTED ? kUnsupported : kBackend;
                if (restoring_) { parked_ = double(heldTime_); restoring_ = false; }  // nothing more will come: stop asking for frames
                seeking_ = loaded_ = false;
                later_.clear();
                fail(fromHResult(hr, opened_ ? "playback" : "open", code));
                break;
            }
            default: break;
        }
    }

    void goSilent() {
        noSound_ = true;
        if (!opened_) { start(); return; }
        double at = restoring_ ? double(heldTime_) : now();
        if (reader_->videoStream != kNoStream) {
            uint64_t op = trackOp_;
            reload(nullptr);
            heldTime_ = at;
            trackOp_ = op;
            return;
        }
        bool wanted = wanted_;
        uint64_t seek = std::exchange(seekOp_, 0), track = trackOp_;
        auto later = std::exchange(later_, {});
        start();  // tells onOpened again, which the session ignores
        clock_.set(at);
        wanted_ = wanted;
        if (wanted) clock_.start(rate_);
        if (seek) tell([&](IPlayerSink& s) { s.onSeeked(gen_, seek, true, at); });
        if (track) tell([&](IPlayerSink& s) { s.onTrack(gen_, track, true); });
        for (auto& f : later) whenSettled(std::move(f));
    }

    // --- Device ---
    HRESULT makeDevice() {
        if (device_) return S_OK;
        const MediaApi& api = mediaApi();
        if (!api.ok) return api.error;
        UINT flags = D3D11_CREATE_DEVICE_VIDEO_SUPPORT | D3D11_CREATE_DEVICE_BGRA_SUPPORT;
        HRESULT hr = api.CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, flags, nullptr, 0, D3D11_SDK_VERSION, &device_, nullptr, &context_);
        if (FAILED(hr)) hr = api.CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, D3D11_CREATE_DEVICE_BGRA_SUPPORT, nullptr, 0, D3D11_SDK_VERSION, &device_, nullptr, &context_);
        ComPtr<ID3D10Multithread> protect;  // the engine uses the device on its own threads
        if (SUCCEEDED(hr)) hr = device_.As(&protect);
        if (SUCCEEDED(hr)) protect->SetMultithreadProtected(TRUE);
        if (SUCCEEDED(hr)) hr = api.CreateDXGIDeviceManager(&managerToken_, &manager_);
        if (SUCCEEDED(hr)) hr = manager_->ResetDevice(device_.Get(), managerToken_);
        D2D1_FACTORY_OPTIONS options = {};
        if (SUCCEEDED(hr)) hr = api.CreateD2DFactory(D2D1_FACTORY_TYPE_MULTI_THREADED, __uuidof(ID2D1Factory1), &options, reinterpret_cast<void**>(factory_.ReleaseAndGetAddressOf()));
        ComPtr<IDXGIDevice> dxgi;
        ComPtr<ID2D1Device> d;
        if (SUCCEEDED(hr)) hr = device_.As(&dxgi);
        if (SUCCEEDED(hr)) hr = factory_->CreateDevice(dxgi.Get(), &d);
        if (SUCCEEDED(hr)) hr = d->CreateDeviceContext(D2D1_DEVICE_CONTEXT_OPTIONS_NONE, &d2d_);
        if (SUCCEEDED(hr)) d2d_->SetUnitMode(D2D1_UNIT_MODE_PIXELS);
        if (FAILED(hr)) releaseDevice();
        return hr;
    }
    void releaseDevice() {
        if (d2d_) d2d_->SetTarget(nullptr);
        target_.Reset();
        chain_.Reset();
        if (context_) { context_->ClearState(); context_->Flush(); }  // or the window still counts as taken by the old swap chain
        pictureBitmap_.Reset();
        pictureTexture_.Reset();
        havePicture_ = false;
        d2d_.Reset();
        factory_.Reset();
        manager_.Reset();
        context_.Reset();
        device_.Reset();
    }
    // One attempt per source: a new device, the same source, position, track and intent.
    void recover(HRESULT why) {
        if (silent_) { releaseDevice(); return; }  // only the background is drawn
        if (restored_ || !reader_ || !opened_) { fail(fromHResult(why, "playback")); return; }
        restored_ = true;
        ComPtr<IMFMediaSource> source;
        if (track_ && !noSound_) if (ErrorInfo e = openTrack(track_, source)) { fail(std::move(e)); return; }
        uint64_t op = trackOp_;  // the device can go while a track is being changed
        double held = heldTime_;
        bool again = restoring_;
        releaseDevice();
        reload(std::move(source));
        if (again) { heldTime_ = held; trackOp_ = op; }
    }

    // --- Pictures ---
    void clearPicture() { havePicture_ = false; draw(); }

    bool take(double time) {  // copies the engine's current frame into the picture texture
        DWORD w = 0, h = 0;
        if (FAILED(engine_->GetNativeVideoSize(&w, &h)) || !w || !h) return false;
        D3D11_TEXTURE2D_DESC have = {};
        if (pictureTexture_) pictureTexture_->GetDesc(&have);
        if (!pictureTexture_ || have.Width != w || have.Height != h) {
            pictureBitmap_.Reset();
            pictureTexture_.Reset();
            D3D11_TEXTURE2D_DESC d = {};
            d.Width = w;
            d.Height = h;
            d.MipLevels = d.ArraySize = 1;
            d.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
            d.SampleDesc.Count = 1;
            d.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
            ComPtr<IDXGISurface> surface;
            HRESULT hr = device_->CreateTexture2D(&d, nullptr, &pictureTexture_);
            if (SUCCEEDED(hr)) hr = pictureTexture_.As(&surface);
            auto properties = D2D1::BitmapProperties1(D2D1_BITMAP_OPTIONS_NONE, D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_IGNORE));
            if (SUCCEEDED(hr)) hr = d2d_->CreateBitmapFromDxgiSurface(surface.Get(), &properties, &pictureBitmap_);
            if (FAILED(hr)) { pictureTexture_.Reset(); return false; }
        }
        MFVideoNormalizedRect all = {0, 0, 1, 1};
        RECT whole = {0, 0, LONG(w), LONG(h)};
        MFARGB black = {0, 0, 0, 255};
        HRESULT hr = engine_->TransferVideoFrame(pictureTexture_.Get(), &all, &whole, &black);
        if (FAILED(hr)) { if (hr == DXGI_ERROR_DEVICE_REMOVED) recover(hr); return false; }
        havePicture_ = true;
        if (!opened_) firstPicture_ = time;
        pictureTime_ = time;
        return true;
    }

    bool makeTarget() {
        if (!view_.window || view_.w <= 0 || view_.h <= 0 || FAILED(makeDevice())) return false;
        HRESULT hr = S_OK;
        DXGI_SWAP_CHAIN_DESC1 d = {};
        if (chain_) chain_->GetDesc1(&d);
        if (!chain_) {
            ComPtr<IDXGIDevice1> dxgi;
            ComPtr<IDXGIAdapter> adapter;
            ComPtr<IDXGIFactory2> factory;
            hr = device_.As(&dxgi);
            if (SUCCEEDED(hr)) { dxgi->SetMaximumFrameLatency(1); hr = dxgi->GetAdapter(&adapter); }
            if (SUCCEEDED(hr)) hr = adapter->GetParent(IID_PPV_ARGS(&factory));
            d = {};
            d.Width = UINT(view_.w);
            d.Height = UINT(view_.h);
            d.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
            d.SampleDesc.Count = 1;
            d.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
            d.BufferCount = 2;
            d.Scaling = DXGI_SCALING_NONE;
            d.SwapEffect = DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;
            d.AlphaMode = DXGI_ALPHA_MODE_IGNORE;
            if (SUCCEEDED(hr)) hr = factory->CreateSwapChainForHwnd(device_.Get(), view_.window, &d, nullptr, nullptr, &chain_);
            if (SUCCEEDED(hr)) factory->MakeWindowAssociation(view_.window, DXGI_MWA_NO_ALT_ENTER | DXGI_MWA_NO_WINDOW_CHANGES);
        } else if (d.Width != UINT(view_.w) || d.Height != UINT(view_.h)) {
            d2d_->SetTarget(nullptr);
            target_.Reset();  // every reference to the back buffer goes before the resize
            hr = chain_->ResizeBuffers(0, UINT(view_.w), UINT(view_.h), DXGI_FORMAT_UNKNOWN, 0);
        }
        if (SUCCEEDED(hr) && !target_) {
            ComPtr<IDXGISurface> back;
            hr = chain_->GetBuffer(0, IID_PPV_ARGS(&back));
            auto properties = D2D1::BitmapProperties1(D2D1_BITMAP_OPTIONS_TARGET | D2D1_BITMAP_OPTIONS_CANNOT_DRAW, D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_IGNORE));
            if (SUCCEEDED(hr)) hr = d2d_->CreateBitmapFromDxgiSurface(back.Get(), &properties, &target_);
        }
        return SUCCEEDED(hr);
    }

    void draw() {
        if (!view_.shown || !makeTarget()) return;
        d2d_->SetTarget(target_.Get());
        d2d_->BeginDraw();
        d2d_->Clear(D2D1::ColorF(rgb_ & 0xFFFFFF));
        if (havePicture_ && pictureBitmap_) {
            D3D11_TEXTURE2D_DESC t = {};
            pictureTexture_->GetDesc(&t);
            SizeI p = picture_.w > 0 && picture_.h > 0 ? picture_ : SizeI{int32_t(t.Width), int32_t(t.Height)};
            RectD r = placePicture(mode_, view_.areaW, view_.areaH, p.w, p.h);  // relative to the full area; the window clips
            auto to = D2D1::RectF(float(view_.areaX + r.x), float(view_.areaY + r.y), float(view_.areaX + r.x + r.w), float(view_.areaY + r.y + r.h));
            d2d_->DrawBitmap(pictureBitmap_.Get(), &to, 1.0f, D2D1_INTERPOLATION_MODE_HIGH_QUALITY_CUBIC);
        }
        HRESULT hr = d2d_->EndDraw();
        if (SUCCEEDED(hr)) hr = chain_->Present(1, 0);
        if (hr == DXGI_ERROR_DEVICE_REMOVED || hr == DXGI_ERROR_DEVICE_RESET || hr == D2DERR_RECREATE_TARGET) {
            if (engine_ && opened_) recover(hr); else releaseDevice();
        }
    }

    ErrorInfo copyPicture(Image& out) {
        if (!havePicture_ || !pictureTexture_) return {kCaptureFailed, "frame"};
        D3D11_TEXTURE2D_DESC d = {};
        pictureTexture_->GetDesc(&d);
        D3D11_TEXTURE2D_DESC s = d;
        s.Usage = D3D11_USAGE_STAGING;
        s.BindFlags = 0;
        s.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
        ComPtr<ID3D11Texture2D> staging;
        HRESULT hr = device_->CreateTexture2D(&s, nullptr, &staging);
        if (FAILED(hr)) return fromHResult(hr, "frame", kCaptureFailed);
        context_->CopyResource(staging.Get(), pictureTexture_.Get());
        D3D11_MAPPED_SUBRESOURCE map = {};
        hr = context_->Map(staging.Get(), 0, D3D11_MAP_READ, 0, &map);
        if (FAILED(hr)) return fromHResult(hr, "frame", kCaptureFailed);
        out.width = int32_t(d.Width);
        out.height = int32_t(d.Height);
        out.stride = size_t(d.Width) * 4;
        out.pixels.resize(out.stride * d.Height);
        out.time = pictureTime_;
        for (UINT y = 0; y < d.Height; ++y) memcpy(out.pixels.data() + out.stride * y, static_cast<uint8_t*>(map.pData) + size_t(map.RowPitch) * y, out.stride);
        context_->Unmap(staging.Get(), 0);
        for (size_t i = 3; i < out.pixels.size(); i += 4) out.pixels[i] = 255;
        return {};
    }
};

std::shared_ptr<IPlayer> createWinPlayer(std::weak_ptr<IPlayerSink> s) { return std::make_shared<WinPlayer>(std::move(s)); }
void loseDevice(const std::shared_ptr<IPlayer>& p) { static_cast<WinPlayer*>(p.get())->queue()->post([](WinPlayer& w) { w.lose(); }); }

// --- The window -------------------------------------------------------------------------------------

static constexpr UINT kTask = WM_APP + 0x56;
static const wchar_t* const kClass = L"VIDVideoSurface";

static HINSTANCE thisModule();

struct SurfaceCore : std::enable_shared_from_this<SurfaceCore> {
    HWND host = nullptr, child = nullptr, full = nullptr;
    std::weak_ptr<IPlayerSink> sink;
    std::shared_ptr<IPlayer> player;
    Layout layout;  // window thread only
    std::mutex m;
    std::deque<std::function<void(SurfaceCore&)>> work;  // until the child exists, and while it does
    bool gone = false;

    void post(std::function<void(SurfaceCore&)> f) {
        HWND w;
        { std::lock_guard<std::mutex> l(m); if (gone) return; work.push_back(std::move(f)); w = child; }
        if (w) PostMessageW(w, kTask, 0, 0);
    }
    void drain() {
        for (;;) {
            std::function<void(SurfaceCore&)> f;
            { std::lock_guard<std::mutex> l(m); if (work.empty()) return; f = std::move(work.front()); work.pop_front(); }
            f(*this);
        }
    }
    void show() {
        if (!child) return;
        const RectD &a = layout.area, &v = layout.visible;
        auto px = [](double d) { return int(std::lround(d)); };
        int l = px(v.x), t = px(v.y), r = px(v.x + v.w), b = px(v.y + v.h);
        bool on = layout.shown && r > l && b > t;
        if (on) SetWindowPos(child, HWND_TOP, l, t, r - l, b - t, SWP_NOACTIVATE | SWP_SHOWWINDOW | SWP_NOOWNERZORDER);
        else ShowWindow(child, SW_HIDE);
        View view;
        if (full) {
            RECT c;
            GetClientRect(full, &c);
            view = {full, c.right, c.bottom, 0, 0, double(c.right), double(c.bottom), true};
        } else {
            view = {child, r - l, b - t, a.x - l, a.y - t, a.w, a.h, on};
        }
        static_cast<WinPlayer*>(player.get())->queue()->post([view](WinPlayer& p) { p.setView(view); });
    }
    void enter() {
        if (full || !child) return;
        RECT r;
        GetWindowRect(child, &r);
        MONITORINFO mi = {sizeof mi};
        GetMonitorInfoW(MonitorFromPoint({(r.left + r.right) / 2, (r.top + r.bottom) / 2}, MONITOR_DEFAULTTONEAREST), &mi);
        auto* self = new std::weak_ptr<SurfaceCore>(weak_from_this());
        HWND w = CreateWindowExW(WS_EX_TOPMOST, kClass, L"", WS_POPUP, mi.rcMonitor.left, mi.rcMonitor.top, mi.rcMonitor.right - mi.rcMonitor.left, mi.rcMonitor.bottom - mi.rcMonitor.top,
                                 GetAncestor(host, GA_ROOT), nullptr, thisModule(), self);
        if (!w) { delete self; return; }
        full = w;
        ShowWindow(full, SW_SHOW);
        SetForegroundWindow(full);
        SetFocus(full);
        show();
        if (auto s = sink.lock()) s->onFullscreen(true);
    }
    void leave(bool report) {
        if (!full) return;
        HWND w = full;
        full = nullptr;
        show();  // the player moves its swap chain to the child
        DestroyWindow(w);
        if (IsWindow(host)) SetFocus(host);
        if (report) if (auto s = sink.lock()) s->onFullscreen(false);
    }
    void abandon() {  // no more work; what is queued is released outside the lock, since it can hold the last reference
        std::deque<std::function<void(SurfaceCore&)>> rest;
        std::lock_guard<std::mutex> l(m);
        gone = true;
        rest.swap(work);
    }
    void finish() {
        leave(false);
        abandon();
        static_cast<WinPlayer*>(player.get())->queue()->post([](WinPlayer& p) { p.setView({}); });
        HWND w = std::exchange(child, nullptr);
        if (w) DestroyWindow(w);
    }
};

static LRESULT CALLBACK surfaceProc(HWND w, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_NCCREATE) SetWindowLongPtrW(w, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(reinterpret_cast<CREATESTRUCTW*>(lp)->lpCreateParams));
    auto* held = reinterpret_cast<std::weak_ptr<SurfaceCore>*>(GetWindowLongPtrW(w, GWLP_USERDATA));
    if (msg == WM_NCDESTROY) {
        SetWindowLongPtrW(w, GWLP_USERDATA, 0);
        if (held) {
            if (auto c = held->lock()) if (c->child == w) { { std::lock_guard<std::mutex> l(c->m); c->child = nullptr; } c->abandon(); }  // the host closed its window first
            delete held;
        }
        return DefWindowProcW(w, msg, wp, lp);
    }
    auto core = held ? held->lock() : nullptr;
    if (!core) return DefWindowProcW(w, msg, wp, lp);
    bool full = w == core->full;
    switch (msg) {
        case kTask: core->drain(); return 0;
        case WM_NCHITTEST: if (!full) return HTTRANSPARENT; break;  // 4D keeps all mouse handling
        case WM_MOUSEACTIVATE: if (!full) return MA_NOACTIVATE; break;
        case WM_ERASEBKGND: return 1;  // the swap chain covers the whole client area
        case WM_PAINT: {
            ValidateRect(w, nullptr);
            core->show();  // redraws the last frame
            return 0;
        }
        case WM_KEYDOWN: {
            if (!full) break;
            bool shift = GetKeyState(VK_SHIFT) < 0;
            if (GetKeyState(VK_CONTROL) < 0 || GetKeyState(VK_MENU) < 0) break;
            if (wp == VK_ESCAPE) { core->leave(true); return 0; }
            auto s = core->sink.lock();
            if (!s) return 0;
            if (wp == VK_SPACE) s->onKey(Key::Space, shift);
            else if (wp == VK_LEFT) s->onKey(Key::Left, shift);
            else if (wp == VK_RIGHT) s->onKey(Key::Right, shift);
            else if (wp == 'F') s->onKey(Key::F, shift);
            else if (wp == 'M') s->onKey(Key::M, shift);
            return 0;
        }
        case WM_CLOSE: if (full) { core->leave(true); return 0; } break;
        case WM_DISPLAYCHANGE:
            if (full) {
                MONITORINFO mi = {sizeof mi};
                if (GetMonitorInfoW(MonitorFromWindow(w, MONITOR_DEFAULTTONEAREST), &mi))
                    SetWindowPos(w, nullptr, mi.rcMonitor.left, mi.rcMonitor.top, mi.rcMonitor.right - mi.rcMonitor.left, mi.rcMonitor.bottom - mi.rcMonitor.top, SWP_NOZORDER | SWP_NOACTIVATE);
                core->show();
            }
            break;
        default: break;
    }
    return DefWindowProcW(w, msg, wp, lp);
}

static HINSTANCE thisModule() {
    HMODULE m = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCWSTR>(&surfaceProc), &m);
    return m;
}

class WinSurface : public ISurface {
public:
    WinSurface(HWND host, std::weak_ptr<IPlayerSink> sink, std::shared_ptr<IPlayer> player, const OnWindowThread& run) : core(std::make_shared<SurfaceCore>()) {
        core->host = host;
        core->sink = std::move(sink);
        core->player = std::move(player);
        auto c = core;
        run(host, [c] {
            static const ATOM registered = [] {
                WNDCLASSEXW k = {sizeof k};
                k.lpfnWndProc = surfaceProc;
                k.hInstance = thisModule();
                k.hCursor = LoadCursorW(nullptr, IDC_ARROW);
                k.lpszClassName = kClass;
                return RegisterClassExW(&k);
            }();
            if (!registered || !IsWindow(c->host)) return;
            // So that the host does not paint over the video.
            SetWindowLongPtrW(c->host, GWL_STYLE, GetWindowLongPtrW(c->host, GWL_STYLE) | WS_CLIPCHILDREN);
            auto* self = new std::weak_ptr<SurfaceCore>(c);
            HWND w = CreateWindowExW(WS_EX_NOPARENTNOTIFY, kClass, L"", WS_CHILD | WS_CLIPSIBLINGS, 0, 0, 1, 1, c->host, nullptr, thisModule(), self);
            if (!w) { delete self; return; }
            { std::lock_guard<std::mutex> l(c->m); c->child = w; }
            c->drain();
        });
    }
    ~WinSurface() override { detach(); }
    void setLayout(const Layout& l) override { core->post([l](SurfaceCore& c) { c.layout = l; c.show(); }); }
    void setDisplay(DisplayMode m, uint32_t rgb, int32_t w, int32_t h) override {
        static_cast<WinPlayer*>(core->player.get())->queue()->post([=](WinPlayer& p) { p.setDisplay(m, rgb, w, h); });
    }
    void setFullscreen(bool on) override { core->post([on](SurfaceCore& c) { if (on) c.enter(); else c.leave(true); }); }
    void detach() override {  // the message keeps the core alive until the window thread has closed both windows
        core->post([keep = core](SurfaceCore& c) { c.finish(); });
        std::lock_guard<std::mutex> l(core->m);
        if (!core->child) core->work.clear();
    }

private:
    std::shared_ptr<SurfaceCore> core;
};

std::shared_ptr<ISurface> createWinSurface(HWND host, std::weak_ptr<IPlayerSink> s, std::shared_ptr<IPlayer> p, const OnWindowThread& run) {
    return std::make_shared<WinSurface>(host, std::move(s), std::move(p), run);
}

}  // namespace vid
