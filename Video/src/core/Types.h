// Plain values shared by every layer. No 4D, AVFoundation or Windows types here.
#pragma once
#include <cmath>
#include <cstdint>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace vid {

enum Err : int32_t {
    kOK = 0, kInvalidArea, kInvalidParameter, kFileNotFound, kUnsupportedContainer, kUnsupportedCodec, kCodecMissing, kNotReady,
    kOutOfRange, kCaptureFailed, kBackend, kUnsupported, kTimeout, kIO, kResourceLimit, kCancelled
};

enum class State : int32_t { Empty, Loading, Ready, Playing, Paused, Buffering, Ended, Error };
enum class DisplayMode : int32_t { Fit, Fill, Stretch, ActualSize };
enum class Key : int32_t { Space, Left, Right, F, M };
enum class TrackType : int32_t { Video = 1, Audio, Subtitle };

struct ErrorInfo {
    int32_t code = kOK;
    std::string message, operation, nativeDomain, nativeCode, nativeMessage;
    uint64_t generation = 0;
    ErrorInfo() = default;
    ErrorInfo(int32_t c, std::string op = {}, std::string msg = {}) : code(c), message(std::move(msg)), operation(std::move(op)) {}
    explicit operator bool() const { return code != kOK; }
};

// A small JSON-like value used for event payloads and results.
struct Value;
using Object = std::vector<std::pair<std::string, Value>>;  // keeps insertion order
using Array = std::vector<Value>;
struct Value {
    std::variant<std::nullptr_t, bool, double, std::string, std::shared_ptr<Object>, std::shared_ptr<Array>> v = nullptr;
    Value() = default;
    Value(std::nullptr_t) {}
    Value(bool b) : v(b) {}
    Value(double d) : v(d) {}
    Value(int32_t i) : v(double(i)) {}
    Value(uint64_t i) : v(double(i)) {}
    Value(const char* s) : v(std::string(s)) {}
    Value(std::string s) : v(std::move(s)) {}
    Value(Object o) : v(std::make_shared<Object>(std::move(o))) {}
    Value(Array a) : v(std::make_shared<Array>(std::move(a))) {}
    Value(std::optional<bool> b) { if (b) v = *b; }
};
const Value* find(const Object& o, const char* key);
std::string toJson(const Value& v);
bool parseJson(const std::string& text, Value& out);  // strict, bounded nesting; for form properties

struct SourceDesc {
    bool remote = false;
    std::string original;  // exactly as given
    std::string path;      // native path, or the absolute URL
};

struct MediaInfo {
    std::string container;
    double duration = -1;
    bool seekable = false, live = false;
    int32_t width = 0, height = 0, encodedWidth = 0, encodedHeight = 0, rotation = 0;
    double frameRate = 0, bitRate = 0;
    bool hasAudio = false, hasVideo = false;
    std::string videoCodec, audioCodec, hdr, colorPrimaries, transferFunction;
    std::optional<bool> hardwareDecoding;
    double preferredRate = 1, preferredVolume = 1;
};

struct Track {
    int32_t id = 0;
    TrackType type = TrackType::Video;
    std::string language, title, codec;
    int32_t width = 0, height = 0, channels = 0;
    double sampleRate = 0;
    bool isDefault = false, isEnabled = false;
    bool switchable = false;  // not published: the backend can select it
};

struct Chapter { std::string title; double start = 0, end = -1; };

struct RawTag { std::string key, value, format, language; };
struct Tags {
    std::string title, artist, album, albumArtist, composer, genre;
    int32_t track = 0, disc = 0;
    std::string date, comment, description, copyright, encoder, creationDate, location, make, model, software;
    std::vector<RawTag> raw;
};

// Immutable facts about one opened source.
struct Media {
    MediaInfo info;
    std::vector<Track> tracks;
    std::vector<Chapter> chapters;
    bool chaptersKnown = true;
    Tags tags;
    std::vector<uint8_t> artwork;  // front cover or first decodable embedded picture, as PNG or JPEG bytes
    int32_t artworkError = kOK;    // kResourceLimit when the only pictures were too large
    bool canReverse = false, canFastReverse = false, canSlowReverse = false, canFast = false, canSlow = false;
    bool supportsRate(double r) const {
        double m = std::fabs(r);
        if (r < 0) return m == 1 ? canReverse : m > 1 ? canFastReverse : canSlowReverse;
        return m == 1 || m == 0.5 || m == 2 || (m > 1 ? canFast : canSlow);
    }
};

// 8-bit sRGB, BGRA in memory, opaque.
struct Image {
    int32_t width = 0, height = 0;
    size_t stride = 0;
    std::vector<uint8_t> pixels;
    double time = 0;  // presentation time of the sample that was decoded
};

struct Capabilities {
    std::string platform, backend;
    bool available = false;
    std::map<std::string, std::optional<bool>> hardwareDecode;  // h264 hevc av1 vp9 prores
    std::vector<std::string> missingExtensions;
    bool fullscreen = false, headless = false;
    std::optional<bool> chapters, trackSelection;
};

constexpr double kMinRate = 0.25, kMaxRate = 4, kDefaultTimeout = 15, kMaxTimeout = 120;
constexpr int32_t kMaxAxis = 16384;
constexpr int64_t kMaxPixels = 64LL * 1000 * 1000, kMaxImageBytes = 256LL << 20, kMaxArtworkBytes = 16LL << 20;

const char* errorText(int32_t code);  // nullptr when unknown
std::string describeError(int32_t code);

Object toObject(const MediaInfo&);
Object toObject(const Tags&);
Object toObject(const Track&);
Object toObject(const ErrorInfo&);
Object toObject(const Capabilities&);
Array toArray(const std::vector<Track>&);
Array toArray(const std::vector<Chapter>&);
int32_t positiveNumerator(const std::string& text);  // "4/12" -> 4
void finishChapters(std::vector<Chapter>& chapters, double duration);

}  // namespace vid
