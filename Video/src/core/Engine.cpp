#include "Engine.h"

#include <algorithm>
#include <limits>

#include "../4d/Commands.gen.h"

#ifndef VID_VERSION
#define VID_VERSION "0.0.0"
#endif

namespace vid {

static const cmd::Info* commandInfo(int32_t selector) {
    int32_t i = selector - 2;
    return i >= 0 && size_t(i) < std::size(cmd::kCommands) ? &cmd::kCommands[i] : nullptr;
}

// --- Registry --------------------------------------------------------------------------------------

std::shared_ptr<Session> Engine::open(int32_t process, bool offscreen, const Settings& settings) {
    std::lock_guard<std::mutex> l(m_);
    if (stop_ || next_ <= 0) return nullptr;
    int32_t token = next_;
    auto s = std::make_shared<Session>(env_, token, process, offscreen, settings);
    sessions_.emplace(token, s);
    next_ = token == std::numeric_limits<int32_t>::max() ? 0 : token + 1;  // never reused
    return s;
}
std::shared_ptr<Session> Engine::find(int32_t token) {
    std::lock_guard<std::mutex> l(m_);
    auto it = sessions_.find(token);
    return it == sessions_.end() ? nullptr : it->second;
}
bool Engine::close(int32_t token) {
    std::shared_ptr<Session> s;
    {
        std::lock_guard<std::mutex> l(m_);
        auto it = sessions_.find(token);
        if (it == sessions_.end()) return false;
        s = std::move(it->second);
        sessions_.erase(it);
    }
    s->close();
    return true;
}
void Engine::processClosed(int32_t process) { std::lock_guard<std::mutex> l(m_); processErrors_.erase(process); }
void Engine::shutdown() {
    std::unordered_map<int32_t, std::shared_ptr<Session>> all;
    {
        std::lock_guard<std::mutex> l(m_);
        if (stop_) return;
        stop_ = true;
        all.swap(sessions_);
        processErrors_.clear();
    }
    for (auto& [id, s] : all) s->close();
    all.clear();
    if (env_.pool) env_.pool->shutdown();
    if (env_.backend) env_.backend->shutdown();
}

// --- Options and properties ------------------------------------------------------------------------

static const bool* asBool(const Value& v) { return std::get_if<bool>(&v.v); }
static const double* asNumber(const Value& v) { return std::get_if<double>(&v.v); }

static int32_t readOptions(const std::optional<Object>& in, bool sourceOptions, SourceOptions& o) {
    if (!in) return kOK;
    for (auto& [key, v] : *in) {
        const bool* b = asBool(v);
        const double* n = asNumber(v);
        if (n && !std::isfinite(*n)) return kInvalidParameter;
        if (key == "timeout") {
            if (!n || *n <= 0 || *n > kMaxTimeout) return kInvalidParameter;
            o.timeout = *n;
        } else if (!sourceOptions) {
            return kInvalidParameter;
        } else if (key == "autoplay" && b) { o.autoplay = *b;
        } else if (key == "loop" && b) { o.loop = *b;
        } else if (key == "muted" && b) { o.muted = *b;
        } else if (key == "wait" && b) { o.wait = *b;
        } else if (key == "volume" && n && *n >= 0 && *n <= 1) { o.volume = *n;
        } else if (key == "rate" && n && *n >= kMinRate && *n <= kMaxRate) { o.rate = *n;
        } else if (key == "startTime" && n && *n >= 0) { o.startTime = *n;
        } else {
            return kInvalidParameter;  // unknown key, wrong type or value
        }
    }
    return kOK;
}

Settings Engine::settingsFromProperties(const Object& p) {
    Settings s;
    auto flag = [&](const char* k, bool& to) { if (auto v = vid::find(p, k)) if (auto b = asBool(*v)) to = *b; };
    flag("autoplay", s.autoplay);
    flag("loop", s.loop);
    flag("muted", s.muted);
    flag("keyboardControl", s.keyboardControl);
    flag("acceptFileDrop", s.acceptFileDrop);
    auto number = [&](const char* k, double lo, double hi) -> std::optional<double> {
        auto v = vid::find(p, k);
        auto n = v ? asNumber(*v) : nullptr;
        return n && *n >= lo && *n <= hi ? std::optional<double>(*n) : std::nullopt;
    };
    if (auto n = number("volume", 0, 1)) s.volume = *n;
    if (auto n = number("displayMode", 0, 3)) s.mode = DisplayMode(int32_t(*n));
    if (auto n = number("backgroundColor", 0, 0xFFFFFF)) s.background = uint32_t(*n);
    return s;
}

int32_t Engine::setSource(Session& s, const std::vector<Arg>& a, ErrorInfo& detail) {
    SourceDesc desc;
    SourceOptions o;
    if (int32_t e = parseSource(a[1].text, env_.backend->pathStyle(), desc)) return e;
    if (int32_t e = readOptions(a[2].object, true, o)) return e;
    if (!s.offscreen && o.wait.value_or(false)) return kUnsupported;  // never block the form for a load
    if (s.offscreen && (o.autoplay.value_or(false) || o.loop.value_or(false) || o.muted.value_or(false) || o.volume.value_or(1) != 1 || o.rate.value_or(1) != 1))
        return kUnsupported;
    int32_t r = s.setSource(desc, o);
    if (r) { ErrorInfo e = s.lastError(); if (e.code == r) detail = e; }
    return r;
}

// Probe file, Get file tags and Get file picture: one private silent session that lives for the call.
int32_t Engine::helper(const std::vector<Arg>& a, int32_t selector, Result& out, ErrorInfo& detail) {
    SourceDesc desc;
    SourceOptions o;
    if (int32_t e = parseSource(a[0].text, env_.backend->pathStyle(), desc)) return e;
    if (selector == cmd::ProbeFile)
        if (int32_t e = readOptions(a[1].object, false, o)) return e;
    bool picture = selector == cmd::GetFilePicture;
    if (picture && (!std::isfinite(a[1].number) || a[1].number < 0 || a[2].number < 0 || a[3].number < 0)) return kInvalidParameter;
    auto s = std::make_shared<Session>(env_, 0, 0, true, Settings{});
    struct Closer { Session& s; ~Closer() { s.close(); } } closer{*s};
    Deadline deadline = after(o.timeout.value_or(kDefaultTimeout));
    if (int32_t e = s->setSource(desc, o)) { detail = s->lastError(); return e; }
    if (picture) {
        double left = std::chrono::duration<double>(deadline - SteadyClock::now()).count();
        if (left <= 0) return kTimeout;
        return s->frame(a[1].number, int32_t(a[2].number), int32_t(a[3].number), out.image, out.picture, &detail, left);
    }
    auto media = s->media();
    if (!media) return kBackend;
    out.value = selector == cmd::ProbeFile ? toObject(media->info) : toObject(media->tags);
    return kOK;
}

// --- Dispatch --------------------------------------------------------------------------------------

static Value failureValue(int32_t selector, char returns, int32_t code) {
    switch (returns) {
        case 'E': return code;
        case 'T': return "";
        case 'O': return Object{};
        case 'C': return Array{};
        case 'P': return nullptr;
        default: break;
    }
    return selector == cmd::GetState || selector == cmd::GetSelectedTrack || selector == cmd::GetDuration || selector == cmd::GetBufferedEnd ? -1 : 0;
}

Result Engine::call(int32_t process, int32_t selector, const std::vector<Arg>& given) {
    Result out;
    const cmd::Info* info = commandInfo(selector);
    if (!info) { out.value = int32_t(kInvalidParameter); return out; }
    std::vector<Arg> a = given;
    a.resize(6);
    int32_t code = kOK;
    ErrorInfo detail;
    std::shared_ptr<Session> s;
    uint64_t mark = 0;
    auto num = [&](size_t i) { return a[i].number; };
    auto integer = [&](size_t i) { return int32_t(a[i].number); };

    // Diagnostics change neither error store.
    if (selector == cmd::GetErrorText) { out.value = describeError(integer(0)); return out; }
    if (selector == cmd::GetLastError) {
        int32_t token = integer(0);
        if (token == 0) {
            std::lock_guard<std::mutex> l(m_);
            auto it = processErrors_.find(process);
            out.value = toObject(it == processErrors_.end() ? ErrorInfo{} : it->second);
            return out;
        }
        s = find(token);
        out.value = toObject(s && (s->offscreen || s->process == process) ? s->lastError() : ErrorInfo(kInvalidArea, info->name));
        return out;
    }

    try {
        if (info->scope != cmd::Scope::None) {
            s = find(integer(0));
            if (s && !s->offscreen && s->process != process) s = nullptr;  // the form of another 4D process
            if (!s) code = kInvalidArea;
            else if (s->offscreen ? info->scope == cmd::Scope::Form : info->scope == cmd::Scope::Offscreen) code = kUnsupported;
            if (s) mark = s->errorMark();
        }
        if (!code) switch (selector) {
            case cmd::NewOffscreenArea: {
                auto n = open(process, true, {});
                if (n) out.value = n->id; else code = kResourceLimit;
                break;
            }
            case cmd::DeleteOffscreenArea: if (!close(s->id)) code = kInvalidArea; break;
            case cmd::SetSource: code = setSource(*s, a, detail); break;
            case cmd::Clear: code = s->clear(); break;
            case cmd::GetSource: out.value = s->source(); break;
            case cmd::ProbeFile: case cmd::GetFileTags: case cmd::GetFilePicture: code = helper(a, selector, out, detail); break;
            case cmd::GetMediaInfo: if (auto m = s->media()) out.value = toObject(m->info); else code = kNotReady; break;
            case cmd::GetCapabilities: out.value = toObject(env_.backend->capabilities()); break;
            case cmd::GetVersion: out.value = VID_VERSION; break;
            case cmd::Play: code = s->play(num(1)); break;
            case cmd::Pause: code = s->pause(); break;
            case cmd::Stop: code = s->stop(); break;
            case cmd::Seek: code = s->seek(num(1), num(2)); break;
            case cmd::GetTime: code = s->readiness(); if (!code) out.value = s->time(); break;
            case cmd::GetDuration: code = s->readiness(); if (!code) out.value = s->duration(); break;
            case cmd::StepFrame: code = s->step(integer(1), &detail); break;
            case cmd::SetRate: code = s->setRate(num(1)); break;
            case cmd::GetRate: out.value = s->rate(); break;
            case cmd::SetLoop: code = s->setLoop(a[1].flag); break;
            case cmd::GetLoop: out.value = int32_t(s->settings().loop); break;
            case cmd::SetRange: code = s->setRange(num(1), num(2)); break;
            case cmd::ClearRange: code = s->clearRange(); break;
            case cmd::GetState: out.value = int32_t(s->state()); break;
            case cmd::GetBufferedEnd: code = s->readiness(); if (!code) out.value = s->bufferedEnd(); break;
            case cmd::SetVolume: code = s->setVolume(num(1)); break;
            case cmd::GetVolume: out.value = s->settings().volume; break;
            case cmd::SetMuted: code = s->setMuted(a[1].flag); break;
            case cmd::GetMuted: out.value = int32_t(s->settings().muted); break;
            case cmd::SetDisplayMode: code = s->setDisplayMode(integer(1)); break;
            case cmd::GetDisplayMode: out.value = int32_t(s->settings().mode); break;
            case cmd::SetBackgroundColor: code = s->setBackground(integer(1)); break;
            case cmd::SetFullscreen: code = s->setFullscreen(a[1].flag); break;
            case cmd::GetFullscreen: out.value = int32_t(s->fullscreen()); break;
            case cmd::GetTracks: code = s->readiness(); if (!code) out.value = toArray(s->tracks()); break;
            case cmd::SelectTrack: code = s->selectTrack(integer(1), integer(2)); break;
            case cmd::GetSelectedTrack: { int32_t t = -1; code = s->selectedTrack(integer(1), t); out.value = t; break; }
            case cmd::SetSubtitlesVisible: code = s->setSubtitlesVisible(a[1].flag); break;
            case cmd::GetSubtitlesVisible: code = s->readiness(); if (!code) out.value = int32_t(s->subtitlesVisible()); break;
            case cmd::GetChapters:
                if (auto m = s->media()) { if (m->chaptersKnown) out.value = toArray(m->chapters); else code = kUnsupported; }
                else code = kNotReady;
                break;
            case cmd::SeekToChapter: code = s->seekToChapter(integer(1)); break;
            case cmd::GetTags: if (auto m = s->media()) out.value = toObject(m->tags); else code = kNotReady; break;
            case cmd::GetArtwork:
                if (auto m = s->media()) { out.picture = m->artwork; if (m->artwork.empty()) code = m->artworkError; }
                else code = kNotReady;
                break;
            case cmd::GetPicture: code = s->frame(num(1), integer(2), integer(3), out.image, out.picture, &detail); break;
            case cmd::CaptureToFile: {
                std::string format = a[3].text;
                std::transform(format.begin(), format.end(), format.begin(), [](unsigned char c) { return char(c >= 'A' && c <= 'Z' ? c + 32 : c); });
                SourceDesc to;
                if ((format != "png" && format != "jpeg") || parseSource(a[1].text, env_.backend->pathStyle(), to) || to.remote) code = kInvalidParameter;
                else code = s->captureToFile(to.path, num(2), format == "jpeg", &detail);
                break;
            }
            case cmd::SetEventMethod: code = s->setEventMethod(a[1].text, num(2)); break;
            case cmd::GetEventMethod: out.value = s->eventMethod(); break;
            default: code = kUnsupported; break;
        }
    } catch (const std::bad_alloc&) {
        code = kResourceLimit;
    } catch (const std::exception& e) {
        code = kBackend;
        detail.nativeMessage = e.what();
    }

    if (code) {
        detail.code = code;
        if (detail.operation.empty()) detail.operation = info->name;
        if (detail.message.empty()) detail.message = describeError(code);
        if (s) { s->fail(code, info->name, detail); detail.generation = s->lastError().generation; }
        out = {};
        out.value = failureValue(selector, info->returns, code);
    } else {
        detail = {};
        if (info->returns == 'E') {
            out.value = 0;
            if (s) s->succeeded(mark);
        }
    }
    std::lock_guard<std::mutex> l(m_);
    if (!stop_) processErrors_[process] = detail;
    return out;
}

bool Engine::key(Session& s, Key k, bool shift) {
    if (!s.settings().keyboardControl) return false;
    double duration = s.duration(), t = s.time();
    switch (k) {
        case Key::Space: { State st = s.state(); return (st == State::Playing || st == State::Buffering ? s.pause() : s.play(0)) == kOK; }
        case Key::M: return s.setMuted(!s.settings().muted) == kOK;
        case Key::F: return s.setFullscreen(!s.fullscreen()) == kOK;
        case Key::Left: case Key::Right: {
            int d = k == Key::Left ? -1 : 1;
            if (shift) return s.step(d) == kOK;
            auto [lo, hi] = s.limits();
            if (duration >= 0) return s.seek(std::clamp(t + 5 * d, lo, hi), 0.1) == kOK;
            return s.seek(std::max(0.0, t + 5 * d), 0.1) == kOK;
        }
    }
    return false;
}

}  // namespace vid
