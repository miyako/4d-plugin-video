#include "Session.h"

#include <algorithm>
#include <cstring>

namespace vid {

static constexpr size_t kMaxEvents = 256, kBatch = 32;
static constexpr double kEps = 1e-6;
static constexpr double kBeforeEnd = 1e-5;  // larger than the 1 microsecond snapping of seconds to sample times

Session::Session(Env env, int32_t id_, int32_t process_, bool off, Settings s)
    : id(id_), process(process_), offscreen(off), env_(std::move(env)), set_(s), cancel_(std::make_shared<CancelToken>()) {}

Session::~Session() { if (player_) player_->close(); }

// --- Errors ----------------------------------------------------------------------------------------

int32_t Session::fail(int32_t code, const char* op, ErrorInfo d) {
    std::lock_guard<std::mutex> l(m_);
    if (state_ == State::Error && code == kNotReady) return code;  // polling must not hide why the media failed
    d.code = code;
    if (d.operation.empty()) d.operation = op;
    if (d.message.empty()) d.message = describeError(code);
    d.generation = gen_;
    setError(std::move(d));
    return code;
}
uint64_t Session::errorMark() { std::lock_guard<std::mutex> l(m_); return errorCount_; }
void Session::succeeded(uint64_t mark) { std::lock_guard<std::mutex> l(m_); if (mark == errorCount_ && state_ != State::Error) error_ = {}; }

void Session::reportNonfatal(int32_t code, const char* op, const char* text) {
    ErrorInfo e(code, op, text ? text : describeError(code));
    e.generation = gen_;
    Object info = toObject(e);
    info.push_back({"fatal", false});
    setError(std::move(e));
    emit("error", std::move(info));
}
ErrorInfo Session::lastError() { std::lock_guard<std::mutex> l(m_); ErrorInfo e = error_; e.generation = gen_; return e; }

// --- Source ----------------------------------------------------------------------------------------

void Session::unload() {
    ++gen_;
    cancel_->cancel();
    cancel_ = std::make_shared<CancelToken>();
    if (timer_) env_.pool->cancelTimer(timer_), timer_ = 0;
    if (player_) player_->close();
    reader_.reset();
    media_.reset();
    source_ = {};
    range_.reset();
    flying_.reset();
    queued_.reset();
    trackOp_.reset();
    selected_.clear();
    lastSubtitle_ = -1;
    subtitles_ = wantPlay_ = announced_ = stalled_ = endedOnce_ = started_ = false;
    time_ = 0;
    events_.clear();  // anything queued belongs to the old generation
    state_ = State::Empty;
    wake();
}

int32_t Session::setSource(const SourceDesc& desc, const SourceOptions& o) {
    Lock l(m_);
    if (closed_) return kInvalidArea;
    unload();
    source_ = desc;
    timeout_ = o.timeout.value_or(kDefaultTimeout);
    startTime_ = o.startTime.value_or(-1);
    if (o.loop) set_.loop = *o.loop;
    if (o.muted) set_.muted = *o.muted;
    if (o.volume) set_.volume = *o.volume;
    if (o.rate) set_.rate = *o.rate;
    wantPlay_ = !offscreen && o.autoplay.value_or(set_.autoplay);
    error_ = {};
    state_ = State::Loading;
    applyDisplay();
    if (!offscreen && !player_) player_ = env_.backend->createPlayer(weak_from_this());
    if (player_) player_->setVolume(set_.volume, set_.muted);

    uint64_t gen = gen_;
    std::weak_ptr<Session> self = weak_from_this();
    Cancel cancel = cancel_;
    auto backend = env_.backend;
    Deadline deadline = after(timeout_);
    timer_ = env_.pool->at(deadline, [self, gen] {
        if (auto s = self.lock()) {
            Lock l(s->m_);
            if (gen == s->gen_ && s->state_ == State::Loading) s->fatal({kTimeout, "open"});
        }
    });
    bool queued = env_.pool->submit([self, gen, cancel, backend, desc] {
        if (cancel->cancelled()) return;
        std::shared_ptr<IReader> reader;
        auto media = std::make_shared<Media>();
        ErrorInfo e;
        try { e = backend->openReader(desc, cancel, reader, *media); } catch (...) { e = {kBackend, "open"}; }
        if (auto s = self.lock()) {
            Lock l(s->m_);
            s->readerOpened(gen, std::move(e), std::move(reader), std::move(media));
        }
    });
    if (!queued) { fatal({kResourceLimit, "open"}); return offscreen ? kResourceLimit : kOK; }
    if (!offscreen || !o.wait.value_or(true)) return kOK;
    changed_.wait_until(l, deadline + std::chrono::milliseconds(50), [&] { return gen != gen_ || closed_ || state_ != State::Loading; });
    if (gen != gen_ || closed_) return kCancelled;
    if (state_ == State::Loading) fatal({kTimeout, "open"});
    return state_ == State::Error ? error_.code : kOK;
}

void Session::readerOpened(uint64_t gen, ErrorInfo e, std::shared_ptr<IReader> reader, std::shared_ptr<Media> media) {
    if (gen != gen_ || closed_ || state_ != State::Loading) return;
    if (e) { if (e.operation.empty()) e.operation = "open"; fatal(std::move(e)); return; }
    finishChapters(media->chapters, media->info.duration);
    reader_ = std::move(reader);
    media_ = std::move(media);
    for (auto& t : media_->tracks) if (t.isEnabled) selected_.emplace(t.type, t.id);
    if (selected_.count(TrackType::Subtitle)) { lastSubtitle_ = selected_[TrackType::Subtitle]; subtitles_ = true; }
    if (!source_.remote && !startTimeFits()) return;
    applyDisplay();
    if (offscreen) {
        time_ = std::max(0.0, startTime_);
        commitReady();
    } else {
        player_->open(gen_, reader_);
    }
}

bool Session::startTimeFits() {
    if (startTime_ <= 0) return true;
    const MediaInfo& i = media_->info;
    if (!i.seekable) { fatal({kUnsupported, "open", "The start time needs a seekable source"}); return false; }
    if (i.duration >= 0 && startTime_ > i.duration) { fatal({kOutOfRange, "open", "The start time is after the end"}); return false; }
    return true;
}

void Session::onOpened(uint64_t gen) {
    std::lock_guard<std::mutex> l(m_);
    if (gen != gen_ || closed_ || state_ != State::Loading) return;
    auto described = std::make_shared<Media>(*media_);
    player_->describe(*described);
    media_ = std::move(described);
    if (!startTimeFits()) return;
    applyDisplay();
    player_->setBounds(0, -1);
    if (startTime_ > 0) startSeek({0, SeekKind::Initial, startTime_, 0, startTime_, false});
    else commitReady();
}

void Session::commitReady() {
    if (timer_) env_.pool->cancelTimer(timer_), timer_ = 0;
    if (!offscreen && !media_->supportsRate(set_.rate)) set_.rate = 1;
    state_ = State::Ready;
    if (!offscreen && !flying_ && media_->info.live) time_ = player_->time();
    emit("ready");
    wake();
    if (wantPlay_) startPlayback();
}

void Session::fatal(ErrorInfo e) {
    if (timer_) env_.pool->cancelTimer(timer_), timer_ = 0;
    time_ = clock();
    if (player_) player_->close();
    cancel_->cancel();
    cancel_ = std::make_shared<CancelToken>();
    flying_.reset();
    queued_.reset();
    trackOp_.reset();
    wantPlay_ = false;
    state_ = State::Error;
    if (e.message.empty()) e.message = describeError(e.code);
    e.generation = gen_;
    setError(e);
    Object info = toObject(e);
    info.push_back({"fatal", true});
    emit("error", std::move(info));
    wake();
}

void Session::onFailed(uint64_t gen, ErrorInfo e) {
    std::lock_guard<std::mutex> l(m_);
    if (gen != gen_ || closed_ || state_ == State::Error || state_ == State::Empty) return;
    if (e.operation.empty()) e.operation = state_ == State::Loading ? "open" : "playback";
    fatal(std::move(e));
}

int32_t Session::clear() {
    std::lock_guard<std::mutex> l(m_);
    if (closed_) return kInvalidArea;
    unload();
    error_ = {};
    applyDisplay();
    return kOK;
}

void Session::close() {
    std::shared_ptr<ISurface> surface;
    {
        std::lock_guard<std::mutex> l(m_);
        if (closed_) return;
        unload();
        closed_ = true;
        method_.clear();
        ++epoch_;
        surface.swap(surface_);
    }
    if (surface) { surface->setFullscreen(false); surface->detach(); }
}

// --- Transport -------------------------------------------------------------------------------------

double Session::clock() {
    if (!offscreen && player_ && media_ && !flying_ && active()) {
        double t = player_->time();
        if (std::isfinite(t) && t >= 0) time_ = media_->info.duration >= 0 ? std::min(t, media_->info.duration) : t;
    }
    return time_;
}

int32_t Session::rateError(double r) const {
    double m = std::fabs(r);
    if (!std::isfinite(r) || m < kMinRate || m > kMaxRate) return kInvalidParameter;
    return media_ && !media_->supportsRate(r) ? kUnsupported : kOK;
}

int32_t Session::play(double rate) {
    std::lock_guard<std::mutex> l(m_);
    if (rate != 0) if (int32_t e = rateError(rate)) return e;
    if (state_ == State::Loading) {
        if (rate != 0) set_.rate = rate;
        wantPlay_ = true;
        return kOK;
    }
    if (!loaded()) return kNotReady;
    if (rate != 0) set_.rate = rate;
    if (active()) { player_->play(set_.rate); return kOK; }
    startPlayback();
    return kOK;
}

void Session::startPlayback() {
    wantPlay_ = true;
    announced_ = false;
    endedOnce_ = false;
    bool finite = media_->info.seekable && media_->info.duration >= 0;
    double at = queued_ ? queued_->target : flying_ ? flying_->target : time_;
    if (finite && set_.rate > 0 && at >= rangeEnd() - kEps) startSeek({0, SeekKind::Internal, rangeStart(), 0, 0, true});
    else if (finite && set_.rate < 0 && at <= rangeStart() + kEps) startSeek({0, SeekKind::Internal, rangeEnd(), 0, 0, true});
    else if (flying_) (queued_ ? *queued_ : *flying_).resume = true;
    else player_->play(set_.rate);
}

// Leaves an advancing or buffering state. Emits `pause` once when something was running.
void Session::suspend(State to, bool announce) {
    bool was = active();
    time_ = clock();
    wantPlay_ = false;
    if (flying_) flying_->resume = false;
    if (queued_) queued_->resume = false;
    player_->pause();
    if (was) {
        state_ = to;
        stalled_ = false;
        if (announce) emit("pause");
    }
}

int32_t Session::pause() {
    std::lock_guard<std::mutex> l(m_);
    if (state_ == State::Loading) { wantPlay_ = false; return kOK; }
    if (!loaded()) return kNotReady;
    suspend(State::Paused, true);
    return kOK;
}

int32_t Session::stop() {
    std::lock_guard<std::mutex> l(m_);
    if (state_ == State::Loading) {
        wantPlay_ = false;
        startTime_ = -1;
        if (flying_ && flying_->target > 0) startSeek({0, SeekKind::Initial, 0, 0, 0, false});
        return kOK;
    }
    if (!loaded()) return kNotReady;
    suspend(State::Paused, true);
    if (media_->info.seekable) startSeek({0, SeekKind::Stop, rangeStart(), 0, rangeStart(), false});
    return kOK;
}

// One native seek is in flight; only the newest later target is kept.
void Session::startSeek(Seek s) {
    if (flying_) {
        const Seek& old = queued_ ? *queued_ : *flying_;
        // A user seek that an internal one replaces must still not be reported with the wrong position.
        s.resume = s.resume || (old.resume && s.kind != SeekKind::Stop);
        queued_ = s;
        return;
    }
    time_ = clock();
    flying_ = s;
    issue();
}

void Session::issue() {
    flying_->op = ++nextOp_;
    player_->seek(flying_->op, flying_->target, flying_->tolerance);
}

void Session::onSeeked(uint64_t gen, uint64_t op, bool ok, double t) {
    std::lock_guard<std::mutex> l(m_);
    if (gen != gen_ || closed_ || !flying_ || flying_->op != op) return;
    if (queued_) { flying_ = queued_; queued_.reset(); issue(); return; }  // superseded: say nothing about the old one
    Seek s = *flying_;
    flying_.reset();
    if (!ok) {
        if (s.kind == SeekKind::Initial) { fatal({kBackend, "seek"}); return; }
        reportNonfatal(kBackend, "seek");
        if (wantPlay_) player_->play(set_.rate);
        return;
    }
    time_ = t;
    endedOnce_ = false;
    switch (s.kind) {
        case SeekKind::Initial: commitReady(); return;
        case SeekKind::Stop:
            state_ = State::Ready;
            emit("seeked", {{"requestedTime", s.requested}}, t);
            break;
        case SeekKind::User:
            if (!active()) state_ = State::Paused;
            emit("seeked", {{"requestedTime", s.requested}}, t);
            break;
        default: break;
    }
    wake();
    if (wantPlay_ && (s.resume || active())) player_->play(set_.rate);
}

int32_t Session::seek(double seconds, double tolerance) {
    std::lock_guard<std::mutex> l(m_);
    if (!std::isfinite(seconds) || !std::isfinite(tolerance) || tolerance < 0) return kInvalidParameter;
    if (!loaded()) return kNotReady;
    const MediaInfo& i = media_->info;
    if (!i.seekable) return kUnsupported;
    double lo = offscreen ? 0 : rangeStart(), hi = offscreen ? i.duration : rangeEnd();
    if (seconds < lo || (hi >= 0 && seconds > hi)) return kOutOfRange;
    if (offscreen) { time_ = seconds; state_ = State::Paused; return kOK; }
    if (hi >= 0 && seconds >= hi) suspend(State::Paused, true);  // parks on the last frame, no natural completion
    if (state_ == State::Ended) state_ = State::Paused;
    startSeek({0, SeekKind::User, seconds, tolerance, seconds, wantPlay_});
    return kOK;
}

int32_t Session::step(int32_t frames, ErrorInfo* detail) {
    std::lock_guard<std::mutex> one(stepping_);
    std::shared_ptr<IReader> reader;
    Cancel cancel;
    double from, lo, hi, timeout;
    uint64_t gen;
    {
        std::lock_guard<std::mutex> l(m_);
        if (frames == 0) return kInvalidParameter;
        if (!loaded()) return kNotReady;
        if (!media_->info.hasVideo || !media_->info.seekable || media_->info.duration < 0) return kUnsupported;
        if (!offscreen) suspend(State::Paused, true);
        from = queued_ ? queued_->target : flying_ ? flying_->target : time_;
        lo = offscreen ? 0 : rangeStart();
        hi = offscreen ? media_->info.duration : rangeEnd();
        reader = reader_;
        cancel = cancel_;
        gen = gen_;
        timeout = timeout_;
    }
    auto to = std::make_shared<double>(0);
    auto err = std::make_shared<ErrorInfo>();
    int32_t r = env_.pool->call(cancel, after(timeout), false, [=] { *err = reader->sampleTime(from, frames, cancel, *to); return err->code; });
    std::lock_guard<std::mutex> l(m_);
    if (gen != gen_ || closed_) return kCancelled;
    if (r) { if (detail && r == err->code) *detail = *err; return r; }
    if (*to < lo - kEps || *to >= hi - kEps) return kOutOfRange;
    if (offscreen) { time_ = *to; state_ = State::Paused; return kOK; }
    if (state_ == State::Ended || state_ == State::Ready) state_ = State::Paused;
    startSeek({0, SeekKind::User, *to, 0, *to, false});
    return kOK;
}

int32_t Session::setRate(double rate) {
    if (rate == 0) return pause();
    std::lock_guard<std::mutex> l(m_);
    if (int32_t e = rateError(rate)) return e;
    set_.rate = rate;
    if (active() && !flying_) player_->play(rate);
    return kOK;
}

int32_t Session::setLoop(bool on) {
    std::lock_guard<std::mutex> l(m_);
    if (on && loaded() && !media_->info.seekable) return kUnsupported;
    set_.loop = on;
    return kOK;
}

int32_t Session::setRange(double start, double end) {
    std::lock_guard<std::mutex> l(m_);
    if (!std::isfinite(start) || !std::isfinite(end) || start >= end) return kInvalidParameter;
    if (!loaded()) return kNotReady;
    if (!media_->info.seekable || media_->info.duration < 0) return kUnsupported;
    if (start < 0 || end > media_->info.duration) return kOutOfRange;
    double at = clock();
    range_ = {start, end};
    player_->setBounds(start, end);
    if (at < start || at >= end) {
        if (state_ == State::Ended) state_ = State::Paused;
        startSeek({0, SeekKind::Internal, start, 0, start, wantPlay_});
    }
    return kOK;
}

int32_t Session::clearRange() {
    std::lock_guard<std::mutex> l(m_);
    if (!loaded()) return kNotReady;
    range_.reset();
    player_->setBounds(0, -1);
    return kOK;
}

int32_t Session::seekToChapter(int32_t index) {
    double start;
    {
        std::lock_guard<std::mutex> l(m_);
        if (!loaded()) return kNotReady;
        if (!media_->chaptersKnown) return kUnsupported;
        if (index < 1 || size_t(index) > media_->chapters.size()) return kInvalidParameter;
        start = media_->chapters[size_t(index - 1)].start;
    }
    return seek(start, 0);
}

// --- Player notifications ---------------------------------------------------------------------------

void Session::onAdvancing(uint64_t gen) {
    std::lock_guard<std::mutex> l(m_);
    if (gen != gen_ || closed_ || !wantPlay_ || !loaded() || flying_) return;
    if (state_ == State::Buffering) emit("buffering", {{"active", false}, {"bufferedEnd", player_->bufferedEnd()}});
    state_ = State::Playing;
    stalled_ = false;
    started_ = true;
    if (!announced_) { announced_ = true; lastTimeEvent_ = env_.now(); emit("play"); }
}

void Session::onWaiting(uint64_t gen) {
    std::lock_guard<std::mutex> l(m_);
    if (gen != gen_ || closed_ || !wantPlay_ || !loaded() || flying_ || state_ == State::Buffering) return;
    time_ = clock();
    state_ = State::Buffering;
    emit("buffering", {{"active", true}, {"bufferedEnd", player_->bufferedEnd()}});
}

void Session::onStalled(uint64_t gen) {
    std::lock_guard<std::mutex> l(m_);
    if (gen != gen_ || closed_ || !active() || stalled_) return;
    stalled_ = true;
    emit("stalled");
}

void Session::onEnded(uint64_t gen) {
    std::lock_guard<std::mutex> l(m_);
    if (gen != gen_ || closed_ || !active() || flying_ || endedOnce_) return;  // one completion per traversal
    endedOnce_ = true;
    bool forward = set_.rate > 0;
    if (set_.loop && media_->info.seekable) {
        startSeek({0, SeekKind::Loop, forward ? rangeStart() : rangeEnd(), 0, 0, true});
        return;
    }
    double end = forward ? rangeEnd() : rangeStart();
    time_ = end >= 0 ? end : clock();
    wantPlay_ = false;
    player_->pause();
    state_ = State::Ended;
    emit("ended");
}

void Session::onTrack(uint64_t gen, uint64_t op, bool ok) {
    std::lock_guard<std::mutex> l(m_);
    if (gen != gen_ || closed_ || !trackOp_ || trackOp_->op != op) return;
    TrackOp t = *trackOp_;
    trackOp_.reset();
    if (!ok) {
        reportNonfatal(kUnsupported, "selectTrack");
        return;
    }
    if (t.type == TrackType::Subtitle) {
        subtitles_ = t.id > 0;
        if (t.id > 0) lastSubtitle_ = t.id;
    }
    if (t.id > 0) selected_[t.type] = t.id; else selected_.erase(t.type);
    emit("trackChange", {{"type", int32_t(t.type)}, {"trackId", t.id}});
}

void Session::onKey(Key key, bool shift) {
    std::lock_guard<std::mutex> l(m_);
    if (!closed_ && set_.keyboardControl && keys_.size() < 32) keys_.push_back({key, shift});
}
std::vector<std::pair<Key, bool>> Session::takeKeys() {
    std::lock_guard<std::mutex> l(m_);
    return std::exchange(keys_, {});
}

void Session::onFullscreen(bool on) {
    std::lock_guard<std::mutex> l(m_);
    if (closed_ || fullscreen_ == on) return;
    fullscreen_ = on;
    emit("fullscreenChange", {{"fullscreen", on}});
}

// --- Settings --------------------------------------------------------------------------------------

int32_t Session::setVolume(double v) {
    std::lock_guard<std::mutex> l(m_);
    if (!std::isfinite(v) || v < 0 || v > 1) return kInvalidParameter;
    set_.volume = v;
    if (player_) player_->setVolume(v, set_.muted);
    return kOK;
}
int32_t Session::setMuted(bool on) {
    std::lock_guard<std::mutex> l(m_);
    set_.muted = on;
    if (player_) player_->setVolume(set_.volume, on);
    return kOK;
}
void Session::applyDisplay() {
    if (surface_) surface_->setDisplay(set_.mode, set_.background, media_ ? media_->info.width : 0, media_ ? media_->info.height : 0);
}
int32_t Session::setDisplayMode(int32_t mode) {
    std::lock_guard<std::mutex> l(m_);
    if (mode < 0 || mode > 3) return kInvalidParameter;
    set_.mode = DisplayMode(mode);
    applyDisplay();
    return kOK;
}
int32_t Session::setBackground(int32_t rgb) {
    std::lock_guard<std::mutex> l(m_);
    if (rgb < 0 || rgb > 0xFFFFFF) return kInvalidParameter;
    set_.background = uint32_t(rgb);
    applyDisplay();
    return kOK;
}
int32_t Session::setFullscreen(bool on) {
    std::lock_guard<std::mutex> l(m_);
    if (!surface_) return kUnsupported;
    if (on != fullscreen_) surface_->setFullscreen(on);
    return kOK;
}

int32_t Session::selectTrack(int32_t type, int32_t trackId) {
    std::lock_guard<std::mutex> l(m_);
    if (type < 1 || type > 3) return kInvalidParameter;
    if (!loaded()) return kNotReady;
    TrackType t = TrackType(type);
    if (trackId == -1) {
        if (t != TrackType::Subtitle) return kInvalidParameter;
        if (offscreen) return kUnsupported;
        if (!selected_.count(t) && !trackOp_) return kOK;
    } else {
        auto it = std::find_if(media_->tracks.begin(), media_->tracks.end(), [&](auto& x) { return x.id == trackId && x.type == t; });
        if (it == media_->tracks.end()) return kInvalidParameter;
        auto cur = selected_.find(t);
        if (cur != selected_.end() && cur->second == trackId && !trackOp_) return kOK;
        if (offscreen || !it->switchable) return kUnsupported;
    }
    trackOp_ = TrackOp{++nextOp_, t, trackId};
    player_->selectTrack(nextOp_, t, trackId);
    return kOK;
}

int32_t Session::setSubtitlesVisible(bool on) {
    int32_t pick = -1;
    {
        std::lock_guard<std::mutex> l(m_);
        if (!loaded()) return kNotReady;
        if (on == subtitles_) return kOK;
        if (on) {
            pick = lastSubtitle_;
            for (auto& t : media_->tracks)
                if (t.type == TrackType::Subtitle && (pick < 0 || (t.isDefault && lastSubtitle_ < 0))) pick = t.id;
            if (pick < 0) return kUnsupported;
        }
    }
    return selectTrack(int32_t(TrackType::Subtitle), pick);
}

// --- Snapshots -------------------------------------------------------------------------------------

State Session::state() { std::lock_guard<std::mutex> l(m_); return state_; }
double Session::time() { std::lock_guard<std::mutex> l(m_); return clock(); }
double Session::duration() { std::lock_guard<std::mutex> l(m_); return media_ ? media_->info.duration : -1; }
double Session::rate() { std::lock_guard<std::mutex> l(m_); return state_ == State::Playing ? set_.rate : 0; }
double Session::bufferedEnd() {
    std::lock_guard<std::mutex> l(m_);
    if (!media_) return -1;
    if (!source_.remote) return media_->info.duration;
    return player_ && loaded() ? player_->bufferedEnd() : -1;
}
std::string Session::source() { std::lock_guard<std::mutex> l(m_); return source_.original; }
Settings Session::settings() { std::lock_guard<std::mutex> l(m_); return set_; }
bool Session::fullscreen() { std::lock_guard<std::mutex> l(m_); return fullscreen_; }
bool Session::subtitlesVisible() { std::lock_guard<std::mutex> l(m_); return subtitles_; }
std::string Session::eventMethod() { std::lock_guard<std::mutex> l(m_); return method_; }
std::shared_ptr<const Media> Session::media() { std::lock_guard<std::mutex> l(m_); return loaded() ? media_ : nullptr; }
int32_t Session::readiness() { std::lock_guard<std::mutex> l(m_); return loaded() ? kOK : kNotReady; }
std::vector<Track> Session::tracks() {
    std::lock_guard<std::mutex> l(m_);
    std::vector<Track> out;
    if (!loaded()) return out;
    out = media_->tracks;
    for (auto& t : out) { auto it = selected_.find(t.type); t.isEnabled = it != selected_.end() && it->second == t.id; }
    return out;
}
int32_t Session::selectedTrack(int32_t type, int32_t& out) {
    std::lock_guard<std::mutex> l(m_);
    out = -1;
    if (type < 1 || type > 3) return kInvalidParameter;
    if (!loaded()) return kNotReady;
    auto it = selected_.find(TrackType(type));
    if (it != selected_.end()) out = it->second;
    return kOK;
}

// --- Images ----------------------------------------------------------------------------------------

int32_t Session::frame(double t, int32_t w, int32_t h, Image& out, std::vector<uint8_t>& artwork, ErrorInfo* detail, double budget) {
    std::function<ErrorInfo(Image&)> work;
    Cancel cancel;
    uint64_t gen;
    double timeout;
    {
        std::lock_guard<std::mutex> l(m_);
        if (!std::isfinite(t) || (t < 0 && t != -1) || w < 0 || h < 0) return kInvalidParameter;
        if (!loaded()) return kNotReady;
        const MediaInfo& i = media_->info;
        bool current = t == -1;
        if (!current && !i.seekable) return kUnsupported;
        if (!current && i.duration >= 0 && t >= i.duration) return kOutOfRange;
        cancel = cancel_;
        gen = gen_;
        timeout = budget > 0 ? budget : timeout_;
        auto media = media_;
        if (!i.hasVideo) {
            if (media->artwork.empty()) return media->artworkError ? media->artworkError : int32_t(kCaptureFailed);
            if (!w && !h) { artwork = media->artwork; return kOK; }
            work = [backend = env_.backend, media, w, h](Image& img) { return backend->decode(media->artwork, w, h, img); };
        } else if (!i.seekable) {
            if (w || h) return kUnsupported;
            if (!player_) return kUnsupported;
            work = [player = player_](Image& img) { return player->currentFrame(img); };
        } else {
            if (current) {
                t = clock();
                if (range_ && t >= range_->second) t = range_->second - kBeforeEnd;  // parked: the last frame stays on screen
                else if (i.duration >= 0 && t >= i.duration) t = std::max(0.0, i.duration - kBeforeEnd);
            }
            SizeI size;
            if (int32_t e = stillSize({i.width, i.height}, w, h, size)) return e;
            work = [reader = reader_, cancel, q = FrameRequest{t, size.w, size.h}](Image& img) { return reader->frame(q, cancel, img); };
        }
    }
    auto img = std::make_shared<Image>();
    auto err = std::make_shared<ErrorInfo>();
    int32_t r = env_.pool->call(cancel, after(timeout), true, [img, err, work] { *err = work(*img); return err->code; });
    std::lock_guard<std::mutex> l(m_);
    if (gen != gen_ || closed_) return kCancelled;
    if (!r) out = std::move(*img);
    else if (detail && r == err->code) *detail = *err;
    return r;
}

int32_t Session::captureToFile(const std::string& path, double t, bool jpeg, ErrorInfo* detail) {
    uint64_t gen;
    SourceDesc src;
    Cancel cancel;
    double timeout;
    {
        std::lock_guard<std::mutex> l(m_);
        if (!loaded()) return kNotReady;
        gen = gen_;
        src = source_;
        cancel = cancel_;
        timeout = timeout_;
    }
    Deadline deadline = after(timeout);
    if (!src.remote && env_.backend->sameFile(src, path)) return kInvalidParameter;
    auto img = std::make_shared<Image>();
    std::vector<uint8_t> art;
    if (int32_t e = frame(t, 0, 0, *img, art, detail)) return e;
    auto err = std::make_shared<ErrorInfo>();
    // The commit check runs on the worker just before publication; a deleted session or a passed deadline publishes nothing.
    auto current = [self = weak_from_this(), gen, cancel, deadline] {
        if (cancel->cancelled() || SteadyClock::now() >= deadline) return false;
        auto s = self.lock();
        if (!s) return false;
        std::lock_guard<std::mutex> l(s->m_);
        return gen == s->gen_ && !s->closed_;
    };
    int32_t r = env_.pool->call(cancel, deadline, true, [=, backend = env_.backend]() mutable {
        std::vector<uint8_t> bytes;
        if (!art.empty()) *err = backend->decode(art, 0, 0, *img);
        if (!*err) *err = backend->encode(*img, jpeg, bytes);
        if (!*err) *err = backend->publish(path, bytes, current);
        return err->code;
    });
    if (r && detail && r == err->code) *detail = *err;
    return r;
}

// --- Host and events -------------------------------------------------------------------------------

std::shared_ptr<IPlayer> Session::player() {
    std::lock_guard<std::mutex> l(m_);
    if (!offscreen && !closed_ && !player_) {
        player_ = env_.backend->createPlayer(weak_from_this());
        player_->setVolume(set_.volume, set_.muted);
    }
    return player_;
}
void Session::attachSurface(std::shared_ptr<ISurface> s) {
    std::lock_guard<std::mutex> l(m_);
    if (closed_) return;
    surface_ = std::move(s);
    applyDisplay();
}
void Session::setLayout(const Layout& layout) { std::lock_guard<std::mutex> l(m_); if (surface_) surface_->setLayout(layout); }
void Session::dropped(const std::string& path) {
    std::lock_guard<std::mutex> l(m_);
    if (!closed_ && set_.acceptFileDrop) emit("dropFile", {{"path", path}});
}

int32_t Session::setEventMethod(const std::string& name, double interval) {
    std::lock_guard<std::mutex> l(m_);
    if (!std::isfinite(interval) || interval < 0) return kInvalidParameter;
    method_ = name;
    interval_ = interval;
    lastTimeEvent_ = env_.now();
    muteEvents_ = false;
    events_.clear();
    ++epoch_;
    return kOK;
}

void Session::emit(const char* name, Object extra, std::optional<double> t) {
    if (method_.empty() || muteEvents_ || closed_) return;
    if (events_.size() >= kMaxEvents) {
        // Keep transitions; the newest buffering report replaces older ones.
        for (auto it = events_.begin(); it != events_.end() && events_.size() >= kMaxEvents;)
            it = it->name == "buffering" || it->name == "time" ? events_.erase(it) : it + 1;
        if (events_.size() >= kMaxEvents) {
            muteEvents_ = true;
            events_.pop_back();  // the reserved slot
            ErrorInfo e(kBackend, "events", "Event queue overflow: register the event method again");
            e.generation = gen_;
            extra = toObject(e);
            extra.push_back({"fatal", false});
            name = "error";
        }
    }
    Object info{{"generation", gen_}, {"sequence", ++sequence_}, {"state", int32_t(state_)}, {"time", t ? *t : clock()},
                {"duration", media_ ? media_->info.duration : -1}};
    for (auto& f : extra) if (f.first != "generation") info.push_back(std::move(f));
    events_.push_back({name, std::move(info), gen_});
}

void Session::drain(const std::function<bool(const std::string&, const Event&)>& call) {
    std::vector<Event> batch;
    std::string method;
    uint64_t epoch;
    {
        std::lock_guard<std::mutex> l(m_);
        if (closed_ || draining_ || method_.empty()) return;
        double now = env_.now();
        if (interval_ > 0 && state_ == State::Playing && !flying_ && now - lastTimeEvent_ >= interval_) {
            lastTimeEvent_ = now;  // generated on demand, so a blocked form never receives a backlog
            emit("time");
        }
        if (events_.empty()) return;
        size_t n = std::min(events_.size(), kBatch);
        batch.assign(std::make_move_iterator(events_.begin()), std::make_move_iterator(events_.begin() + std::ptrdiff_t(n)));
        events_.erase(events_.begin(), events_.begin() + std::ptrdiff_t(n));
        method = method_;
        epoch = epoch_;
        draining_ = true;
    }
    for (auto& e : batch) {
        {
            std::lock_guard<std::mutex> l(m_);
            if (closed_ || epoch != epoch_) break;  // the method closed the form or changed the subscription
            if (e.generation != gen_) continue;
        }
        if (!call(method, e)) {
            std::lock_guard<std::mutex> l(m_);
            if (epoch != epoch_) break;
            method_.clear();  // no callback about a missing callback
            events_.clear();
            ++epoch_;
            setError({kInvalidParameter, "event", "The event method does not exist"});
            break;
        }
    }
    std::lock_guard<std::mutex> l(m_);
    draining_ = false;
}

}  // namespace vid
