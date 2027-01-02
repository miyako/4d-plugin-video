#pragma once
#import <AVFoundation/AVFoundation.h>
#import <AppKit/AppKit.h>
#import <CoreImage/CoreImage.h>

#include "../core/Backend.h"

namespace vid {

ErrorInfo fromNSError(NSError* error, const char* operation, int32_t fallback = kBackend);
std::string utf8(NSString* s);
inline double seconds(CMTime t) { return CMTIME_IS_NUMERIC(t) ? CMTimeGetSeconds(t) : -1; }

class MacReader : public IReader {
public:
    AVURLAsset* asset = nil;
    AVAssetTrack* video = nil;  // selected for presentation and extraction
    bool remote = false, hdr = false;
    std::map<int32_t, AVMediaSelectionOption*> options;  // by published track ID
    // A time usable by AVFoundation that lands on the sample which starts at, or contains, these seconds.
    CMTime toTime(double seconds) const;
    ErrorInfo frame(const FrameRequest&, const Cancel&, Image& out) override;
    ErrorInfo sampleTime(double from, int32_t steps, const Cancel&, double& out) override;

private:
    bool locate(CMTime t, int32_t steps, CMTime& start, ErrorInfo& e) const;
};

ErrorInfo openMacReader(const SourceDesc&, const Cancel&, std::shared_ptr<IReader>&, Media&);
ErrorInfo encodeImage(const Image&, NSString* uti, std::vector<uint8_t>& out);
ErrorInfo drawImage(CGImageRef source, int32_t width, int32_t height, Image& out);
std::shared_ptr<IPlayer> createMacPlayer(std::weak_ptr<IPlayerSink>);
AVPlayer* avPlayerOf(const std::shared_ptr<IPlayer>&);  // main thread only
std::shared_ptr<ISurface> createMacSurface(NSWindow*, std::weak_ptr<IPlayerSink>, std::shared_ptr<IPlayer>);
std::shared_ptr<IBackend> createMacBackend();

}  // namespace vid
