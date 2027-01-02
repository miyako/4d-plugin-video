#include "Types.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>

namespace vid {

const Value* find(const Object& o, const char* key) {
    for (const auto& [k, v] : o) if (k == key) return &v;
    return nullptr;
}

static void quote(std::string& out, const std::string& s) {
    out += '"';
    for (unsigned char c : s) {
        if (c == '"' || c == '\\') { out += '\\'; out += char(c); }
        else if (c < 0x20) { char b[8]; std::snprintf(b, sizeof b, "\\u%04x", c); out += b; }
        else out += char(c);
    }
    out += '"';
}

std::string toJson(const Value& value) {
    struct Visitor {
        std::string& out;
        void operator()(std::nullptr_t) { out += "null"; }
        void operator()(bool b) { out += b ? "true" : "false"; }
        void operator()(double d) { char b[40]; std::snprintf(b, sizeof b, "%.15g", d); out += b; }
        void operator()(const std::string& s) { quote(out, s); }
        void operator()(const std::shared_ptr<Object>& o) {
            out += '{';
            bool first = true;
            for (auto& [k, v] : *o) { if (!first) out += ','; first = false; quote(out, k); out += ':'; std::visit(*this, v.v); }
            out += '}';
        }
        void operator()(const std::shared_ptr<Array>& a) {
            out += '[';
            bool first = true;
            for (auto& v : *a) { if (!first) out += ','; first = false; std::visit(*this, v.v); }
            out += ']';
        }
    };
    std::string out;
    std::visit(Visitor{out}, value.v);
    return out;
}

namespace {
struct Parser {
    const std::string& s;
    size_t i = 0;
    void space() { while (i < s.size() && (s[i] == ' ' || s[i] == '\t' || s[i] == '\n' || s[i] == '\r')) ++i; }
    bool take(char c) { space(); if (i < s.size() && s[i] == c) { ++i; return true; } return false; }
    bool word(const char* w) { std::string t(w); if (s.compare(i, t.size(), t)) return false; i += t.size(); return true; }
    bool text(std::string& out) {
        if (!take('"')) return false;
        while (i < s.size() && s[i] != '"') {
            if (s[i] != '\\') { out += s[i++]; continue; }
            if (++i >= s.size()) return false;
            char c = s[i++];
            if (c == 'u') {  // property values are ASCII; anything else becomes a placeholder
                if (i + 4 > s.size()) return false;
                unsigned n = 0;
                for (int k = 0; k < 4; ++k) { char h = s[i++]; if (!std::isxdigit((unsigned char)h)) return false; n = n * 16 + unsigned(h <= '9' ? h - '0' : (h | 32) - 'a' + 10); }
                out += n < 128 ? char(n) : '?';
            } else {
                size_t at = std::string("nrtbf").find(c);
                out += at == std::string::npos ? c : "\n\r\t\b\f"[at];
            }
        }
        return take('"');
    }
    bool value(Value& out, int depth) {
        space();
        if (depth > 16 || i >= s.size()) return false;
        char c = s[i];
        if (c == '{') {
            ++i;
            Object o;
            if (!take('}')) do { std::string k; Value v; if (!text(k) || !take(':') || !value(v, depth + 1)) return false; o.push_back({k, v}); } while (take(','));
            else { out = o; return true; }
            out = o;
            return take('}');
        }
        if (c == '[') {
            ++i;
            Array a;
            if (!take(']')) do { Value v; if (!value(v, depth + 1)) return false; a.push_back(v); } while (take(','));
            else { out = a; return true; }
            out = a;
            return take(']');
        }
        if (c == '"') { std::string t; if (!text(t)) return false; out = t; return true; }
        if (word("true")) { out = true; return true; }
        if (word("false")) { out = false; return true; }
        if (word("null")) { out = nullptr; return true; }
        size_t end = s.find_first_not_of("+-0123456789.eE", i);
        std::string n = s.substr(i, end == std::string::npos ? end : end - i);
        char* stop = nullptr;
        double d = std::strtod(n.c_str(), &stop);
        if (n.empty() || *stop || !std::isfinite(d)) return false;
        i += n.size();
        out = d;
        return true;
    }
};
}  // namespace

bool parseJson(const std::string& text, Value& out) {
    Parser p{text};
    if (!p.value(out, 0)) return false;
    p.space();
    return p.i == text.size();
}

const char* errorText(int32_t code) {
    static const char* const text[] = {
        "Success", "Unknown, closed or wrong-process area", "Invalid parameter or option", "File not found", "Unsupported container",
        "Video or audio codec not decodable", "Codec extension missing", "Media is not ready", "Time, range or frame out of bounds",
        "No frame could be captured", "The media system reported a failure", "Not supported for this area, media or system",
        "The operation timed out", "Access, network or destination failure", "Size, queue or token limit exceeded", "Cancelled"};
    return code >= 0 && code <= kCancelled ? text[code] : nullptr;
}

std::string describeError(int32_t code) {
    if (const char* t = errorText(code)) return t;
    return "Unknown error " + std::to_string(code);
}

Object toObject(const MediaInfo& i) {
    return {{"container", i.container}, {"duration", i.duration}, {"seekable", i.seekable}, {"live", i.live}, {"width", i.width},
            {"height", i.height}, {"encodedWidth", i.encodedWidth}, {"encodedHeight", i.encodedHeight}, {"rotation", i.rotation},
            {"frameRate", i.frameRate}, {"bitRate", i.bitRate}, {"hasAudio", i.hasAudio}, {"hasVideo", i.hasVideo}, {"videoCodec", i.videoCodec},
            {"audioCodec", i.audioCodec}, {"hdr", i.hdr}, {"colorPrimaries", i.colorPrimaries}, {"transferFunction", i.transferFunction},
            {"hardwareDecoding", Value(i.hardwareDecoding)}, {"preferredRate", i.preferredRate}, {"preferredVolume", i.preferredVolume}};
}

Object toObject(const Tags& t) {
    Array raw;
    for (auto& r : t.raw) raw.push_back(Object{{"key", r.key}, {"value", r.value}, {"format", r.format}, {"language", r.language}});
    return {{"title", t.title}, {"artist", t.artist}, {"album", t.album}, {"albumArtist", t.albumArtist}, {"composer", t.composer},
            {"genre", t.genre}, {"track", t.track}, {"disc", t.disc}, {"date", t.date}, {"comment", t.comment}, {"description", t.description},
            {"copyright", t.copyright}, {"encoder", t.encoder}, {"creationDate", t.creationDate}, {"location", t.location}, {"make", t.make},
            {"model", t.model}, {"software", t.software}, {"raw", std::move(raw)}};
}

Object toObject(const Track& t) {
    const char* type = t.type == TrackType::Video ? "video" : t.type == TrackType::Audio ? "audio" : "subtitle";
    return {{"id", t.id}, {"type", type}, {"language", t.language}, {"title", t.title}, {"codec", t.codec}, {"width", t.width},
            {"height", t.height}, {"channels", t.channels}, {"sampleRate", t.sampleRate}, {"isDefault", t.isDefault}, {"isEnabled", t.isEnabled}};
}

Object toObject(const ErrorInfo& e) {
    return {{"code", e.code}, {"message", e.message.empty() && e.code ? describeError(e.code) : e.message}, {"operation", e.operation},
            {"nativeDomain", e.nativeDomain}, {"nativeCode", e.nativeCode}, {"nativeMessage", e.nativeMessage}, {"generation", e.generation}};
}

Object toObject(const Capabilities& c) {
    Object hw;
    for (const char* k : {"h264", "hevc", "av1", "vp9", "prores"}) {
        auto it = c.hardwareDecode.find(k);
        hw.push_back({k, it == c.hardwareDecode.end() ? Value() : Value(it->second)});
    }
    Array missing(c.missingExtensions.begin(), c.missingExtensions.end());
    return {{"platform", c.platform}, {"backend", c.backend}, {"available", c.available}, {"hardwareDecode", std::move(hw)},
            {"missingExtensions", std::move(missing)},
            {"features", Object{{"fullscreen", c.fullscreen}, {"headless", c.headless}, {"chapters", Value(c.chapters)},
                                {"trackSelection", Value(c.trackSelection)}, {"externalSubtitles", false}, {"drm", false}}}};
}

Array toArray(const std::vector<Track>& tracks) {
    Array a;
    for (auto& t : tracks) a.push_back(toObject(t));
    return a;
}

Array toArray(const std::vector<Chapter>& chapters) {
    Array a;
    int32_t n = 0;
    for (auto& c : chapters) a.push_back(Object{{"index", ++n}, {"title", c.title}, {"start", c.start}, {"end", c.end}});
    return a;
}

int32_t positiveNumerator(const std::string& s) {
    int64_t n = 0;
    size_t i = s.find_first_not_of(" \t");
    if (i == std::string::npos) return 0;
    for (; i < s.size() && s[i] >= '0' && s[i] <= '9' && n < 1000000; ++i) n = n * 10 + (s[i] - '0');
    return n < 1000000 ? int32_t(n) : 0;
}

void finishChapters(std::vector<Chapter>& c, double duration) {
    std::stable_sort(c.begin(), c.end(), [](auto& a, auto& b) { return a.start < b.start; });
    for (size_t i = 0; i < c.size(); ++i)
        if (c[i].end <= c[i].start) c[i].end = i + 1 < c.size() ? c[i + 1].start : duration > c[i].start ? duration : -1;
}

}  // namespace vid
