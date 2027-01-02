// One media session: the only owner of state transitions, settings, operation ids and pending events.
#pragma once
#include <deque>
#include <set>

#include "Backend.h"
#include "Source.h"

namespace vid {

struct Settings {
    bool autoplay = false, loop = false, muted = false;
    double volume = 1, rate = 1;
    DisplayMode mode = DisplayMode::Fit;
    uint32_t background = 0;
    bool keyboardControl = false, acceptFileDrop = false;
};

struct SourceOptions {
    std::optional<bool> autoplay, loop, muted, wait;
    std::optional<double> volume, rate, startTime, timeout;
};

struct Event {
    std::string name;
    Object info;
    uint64_t generation = 0;
};

struct Env {  // shared services; the clock is replaced in tests
    std::shared_ptr<IBackend> backend;
    std::shared_ptr<WorkPool> pool;
    std::function<double()> now;
};

class Session : public IPlayerSink, public std::enable_shared_from_this<Session> {
public:
    Session(Env env, int32_t id, int32_t process, bool offscreen, Settings settings);
    ~Session() override;
    const int32_t id, process;
    const bool offscreen;

    // Source and lifetime
    int32_t setSource(const SourceDesc&, const SourceOptions&);
    int32_t clear();
    void close();  // final
    // Transport
    int32_t play(double rate);
    int32_t pause();
    int32_t stop();
    int32_t seek(double seconds, double tolerance);
    int32_t step(int32_t frames, ErrorInfo* detail = nullptr);
    int32_t setRate(double rate);
    int32_t setLoop(bool);
    int32_t setRange(double start, double end);
    int32_t clearRange();
    int32_t seekToChapter(int32_t index);
    // Settings
    int32_t setVolume(double);
    int32_t setMuted(bool);
    int32_t setDisplayMode(int32_t);
    int32_t setBackground(int32_t);
    int32_t setFullscreen(bool);
    int32_t selectTrack(int32_t type, int32_t id);
    int32_t setSubtitlesVisible(bool);
    int32_t setEventMethod(const std::string& name, double interval);
    // Snapshots
    State state();
    double time();
    double duration();
    double rate();
    double bufferedEnd();
    std::string source();
    std::pair<double, double> limits() { std::lock_guard<std::mutex> l(m_); return {rangeStart(), rangeEnd()}; }
    Settings settings();
    bool fullscreen();
    bool subtitlesVisible();
    int32_t selectedTrack(int32_t type, int32_t& out);
    std::string eventMethod();
    std::shared_ptr<const Media> media();  // null before readiness; `tracks()` has live selection flags
    std::vector<Track> tracks();
    int32_t readiness();  // kOK once media is available, else kNotReady
    // Images (blocking, bounded). time < 0: the frame on screen or at the cursor.
    // `artwork` receives the encoded picture of an audio-only source asked for at natural size; `out` is then empty.
    int32_t frame(double time, int32_t width, int32_t height, Image& out, std::vector<uint8_t>& artwork, ErrorInfo* detail = nullptr,
                  double budget = 0);
    int32_t captureToFile(const std::string& path, double time, bool jpeg, ErrorInfo* detail = nullptr);
    // Host
    void attachSurface(std::shared_ptr<ISurface>);
    void setLayout(const Layout&);
    void dropped(const std::string& path);
    std::shared_ptr<IPlayer> player();  // form sessions: created on first use
    // Delivers queued events without holding a lock; `call` returns false when the method does not exist.
    void drain(const std::function<bool(const std::string& method, const Event&)>& call);
    std::vector<std::pair<Key, bool>> takeKeys();
    // Errors
    ErrorInfo lastError();
    int32_t fail(int32_t code, const char* operation, ErrorInfo detail = {});
    uint64_t errorMark();
    void succeeded(uint64_t mark);  // clears an error that is not newer than the mark

    // IPlayerSink
    void onOpened(uint64_t) override;
    void onFailed(uint64_t, ErrorInfo) override;
    void onSeeked(uint64_t, uint64_t, bool, double) override;
    void onAdvancing(uint64_t) override;
    void onWaiting(uint64_t) override;
    void onStalled(uint64_t) override;
    void onEnded(uint64_t) override;
    void onTrack(uint64_t, uint64_t, bool) override;
    void onKey(Key, bool) override;
    void onFullscreen(bool) override;

private:
    enum class SeekKind { Initial, User, Stop, Internal, Loop };
    struct Seek { uint64_t op = 0; SeekKind kind = SeekKind::User; double target = 0, tolerance = 0, requested = 0; bool resume = false; };
    using Lock = std::unique_lock<std::mutex>;
    // All of these need m_.
    void unload();
    void readerOpened(uint64_t gen, ErrorInfo, std::shared_ptr<IReader>, std::shared_ptr<Media>);
    bool startTimeFits();
    void commitReady();
    void fatal(ErrorInfo);
    void startPlayback();
    void startSeek(Seek);
    void issue();
    void suspend(State to, bool announce);
    double rangeStart() const { return range_ ? range_->first : 0; }
    double rangeEnd() const { return range_ ? range_->second : media_ ? media_->info.duration : -1; }
    double clock();
    bool loaded() const { return media_ && state_ != State::Loading && state_ != State::Error && state_ != State::Empty; }
    bool active() const { return state_ == State::Playing || state_ == State::Buffering; }
    int32_t rateError(double r) const;
    void emit(const char* name, Object extra = {}, std::optional<double> time = {});
    void applyDisplay();
    void setError(ErrorInfo e) { error_ = std::move(e); ++errorCount_; }
    void reportNonfatal(int32_t code, const char* operation, const char* text = nullptr);
    void wake() { changed_.notify_all(); }

    Env env_;
    std::mutex m_;
    std::condition_variable changed_;
    bool closed_ = false;
    Settings set_;
    State state_ = State::Empty;
    uint64_t gen_ = 0, nextOp_ = 0, sequence_ = 0, timer_ = 0;
    SourceDesc source_;
    double timeout_ = kDefaultTimeout, startTime_ = 0;
    Cancel cancel_;
    std::shared_ptr<IReader> reader_;
    std::shared_ptr<const Media> media_;
    std::shared_ptr<IPlayer> player_;
    std::shared_ptr<ISurface> surface_;
    bool wantPlay_ = false, announced_ = false, stalled_ = false, fullscreen_ = false, endedOnce_ = false, started_ = false;
    std::optional<std::pair<double, double>> range_;
    double time_ = 0;  // last confirmed
    std::optional<Seek> flying_, queued_;
    std::map<TrackType, int32_t> selected_;
    int32_t lastSubtitle_ = -1;
    bool subtitles_ = false;
    struct TrackOp { uint64_t op; TrackType type; int32_t id; };
    std::optional<TrackOp> trackOp_;
    std::string method_;
    double interval_ = 0, lastTimeEvent_ = -1e300;
    uint64_t epoch_ = 0;
    bool muteEvents_ = false, draining_ = false;
    std::deque<Event> events_;
    std::vector<std::pair<Key, bool>> keys_;
    ErrorInfo error_;
    uint64_t errorCount_ = 0;
    std::mutex stepping_;  // serializes sample stepping on an offscreen cursor
};

}  // namespace vid
