// The boundary that a platform implements. No method here may throw.
#pragma once
#include "Geometry.h"
#include "Source.h"
#include "WorkPool.h"

namespace vid {

// Notifications from a player. They may arrive on any thread, but never from inside a call into the player or surface.
struct IPlayerSink {
    virtual ~IPlayerSink() = default;
    virtual void onOpened(uint64_t gen) = 0;
    virtual void onFailed(uint64_t gen, ErrorInfo error) = 0;
    virtual void onSeeked(uint64_t gen, uint64_t op, bool ok, double time) = 0;
    virtual void onAdvancing(uint64_t gen) = 0;             // the clock started to move
    virtual void onWaiting(uint64_t gen) = 0;               // play requested, data unavailable
    virtual void onStalled(uint64_t gen) = 0;
    virtual void onEnded(uint64_t gen) = 0;                 // native end or range boundary
    virtual void onTrack(uint64_t gen, uint64_t op, bool ok) = 0;
    virtual void onKey(Key key, bool shift) = 0;            // typed in the fullscreen window
    virtual void onFullscreen(bool on) = 0;                 // confirmed, also when the system or Escape leaves it
};

// What the host knows about the area, in points with a top-left origin relative to the window content.
struct Layout { RectD area, visible; bool shown = false; };

struct ISurface {
    virtual ~ISurface() = default;
    virtual void setLayout(const Layout&) = 0;
    virtual void setDisplay(DisplayMode, uint32_t rgb, int32_t pictureW, int32_t pictureH) = 0;
    virtual void setFullscreen(bool) = 0;
    virtual void detach() = 0;  // final; never destroys the host's views
};

class IReader;
struct IPlayer {
    virtual ~IPlayer() = default;
    virtual void open(uint64_t gen, std::shared_ptr<IReader> source) = 0;
    // Called from onOpened: adds what only the opened player knows (stream size, live and seekable windows, rates).
    virtual void describe(Media&) {}
    virtual void close() = 0;  // silences at once; no notification of that generation is relevant afterwards
    virtual void play(double rate) = 0;
    virtual void pause() = 0;
    virtual void seek(uint64_t op, double seconds, double tolerance) = 0;
    virtual void setBounds(double start, double end) = 0;  // end < 0: the whole item
    virtual void setVolume(double gain, bool muted) = 0;
    virtual void selectTrack(uint64_t op, TrackType, int32_t id) = 0;  // id -1: none (subtitles)
    virtual double time() = 0;         // last confirmed clock, callable from any thread
    virtual double bufferedEnd() = 0;  // -1 unknown
    // Natural-size copy of the frame on screen, for streams that cannot be read independently. Any thread, no waiting.
    virtual ErrorInfo currentFrame(Image& out) = 0;
};

struct FrameRequest { double time = 0; int32_t width = 0, height = 0; };

// An opened source for silent inspection and extraction. Methods block and run on pool workers only.
class IReader {
public:
    virtual ~IReader() = default;
    virtual ErrorInfo frame(const FrameRequest&, const Cancel&, Image& out) = 0;
    // Presentation time of the sample `steps` samples away from the one shown at `from` (0: that sample itself).
    virtual ErrorInfo sampleTime(double from, int32_t steps, const Cancel&, double& out) = 0;
};

struct IBackend {
    virtual ~IBackend() = default;
    virtual PathStyle pathStyle() const = 0;
    virtual Capabilities capabilities() = 0;
    virtual ErrorInfo openReader(const SourceDesc&, const Cancel&, std::shared_ptr<IReader>& reader, Media& media) = 0;
    virtual std::shared_ptr<IPlayer> createPlayer(std::weak_ptr<IPlayerSink>) = 0;
    virtual std::shared_ptr<ISurface> createSurface(void* hostWindow, std::weak_ptr<IPlayerSink>, std::shared_ptr<IPlayer>) = 0;
    virtual ErrorInfo encode(const Image&, bool jpeg, std::vector<uint8_t>& out) = 0;
    // Decodes an embedded picture into the box given by stillSize rules.
    virtual ErrorInfo decode(const std::vector<uint8_t>& bytes, int32_t width, int32_t height, Image& out) = 0;
    // Writes a sibling temporary file, asks `commit` and publishes without replacing an existing file.
    virtual ErrorInfo publish(const std::string& path, const std::vector<uint8_t>& bytes, const std::function<bool()>& commit) = 0;
    virtual bool sameFile(const SourceDesc& source, const std::string& path) = 0;
    virtual void shutdown() {}
};

}  // namespace vid
