#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

#import <ImageIO/ImageIO.h>
#import <VideoToolbox/VideoToolbox.h>

#import "Mac.h"

namespace vid {

ErrorInfo encodeImage(const Image& image, NSString* uti, std::vector<uint8_t>& out) {
    @autoreleasepool {
        CGColorSpaceRef srgb = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
        CGDataProviderRef data = CGDataProviderCreateWithData(nullptr, image.pixels.data(), image.pixels.size(), nullptr);
        CGImageRef i = CGImageCreate(size_t(image.width), size_t(image.height), 8, 32, image.stride, srgb, uint32_t(kCGImageAlphaNoneSkipFirst) | uint32_t(kCGBitmapByteOrder32Little),
                                     data, nullptr, false, kCGRenderingIntentDefault);
        CGDataProviderRelease(data);
        CGColorSpaceRelease(srgb);
        if (!i) return {kCaptureFailed, "encode"};
        NSMutableData* bytes = [NSMutableData data];
        CGImageDestinationRef d = CGImageDestinationCreateWithData((__bridge CFMutableDataRef)bytes, (__bridge CFStringRef)uti, 1, nullptr);
        bool ok = d != nullptr;
        if (ok) {
            CGImageDestinationAddImage(d, i, (__bridge CFDictionaryRef)@{(id)kCGImageDestinationLossyCompressionQuality: @0.9});
            ok = CGImageDestinationFinalize(d);
            CFRelease(d);
        }
        CGImageRelease(i);
        if (!ok) return {kCaptureFailed, "encode"};
        out.assign((const uint8_t*)bytes.bytes, (const uint8_t*)bytes.bytes + bytes.length);
        return {};
    }
}

static std::string posixPath(const std::string& path) {
    if (path.empty() || path[0] == '/') return path;
    @autoreleasepool {
        NSURL* u = CFBridgingRelease(CFURLCreateWithFileSystemPath(nullptr, (__bridge CFStringRef)[NSString stringWithUTF8String:path.c_str()], kCFURLHFSPathStyle, false));
        return u.path ? utf8(u.path) : path;
    }
}

static ErrorInfo ioError(int code) { ErrorInfo e(kIO, "capture"); e.nativeDomain = "errno"; e.nativeCode = std::to_string(code); return e; }

class MacBackend : public IBackend {
public:
    PathStyle pathStyle() const override { return PathStyle::Mac; }
    Capabilities capabilities() override {
        Capabilities c;
        c.platform = "macos";
        c.backend = "avfoundation";
        c.available = c.fullscreen = c.headless = true;
        c.chapters = c.trackSelection = true;
        // What this Mac's decoder supports, not proof of what a given stream uses.
        c.hardwareDecode["h264"] = VTIsHardwareDecodeSupported(kCMVideoCodecType_H264);
        c.hardwareDecode["hevc"] = VTIsHardwareDecodeSupported(kCMVideoCodecType_HEVC);
        c.hardwareDecode["av1"] = VTIsHardwareDecodeSupported('av01');
        c.hardwareDecode["vp9"] = VTIsHardwareDecodeSupported(kCMVideoCodecType_VP9);
        c.hardwareDecode["prores"] = VTIsHardwareDecodeSupported(kCMVideoCodecType_AppleProRes422);
        return c;
    }
    ErrorInfo openReader(const SourceDesc& s, const Cancel& c, std::shared_ptr<IReader>& r, Media& m) override { return openMacReader(s, c, r, m); }
    std::shared_ptr<IPlayer> createPlayer(std::weak_ptr<IPlayerSink> s) override { return createMacPlayer(s); }
    std::shared_ptr<ISurface> createSurface(void* w, std::weak_ptr<IPlayerSink> s, std::shared_ptr<IPlayer> p) override {
        return w ? createMacSurface((__bridge NSWindow*)w, s, p) : nullptr;
    }
    ErrorInfo encode(const Image& i, bool jpeg, std::vector<uint8_t>& out) override { return encodeImage(i, jpeg ? @"public.jpeg" : @"public.png", out); }
    ErrorInfo decode(const std::vector<uint8_t>& bytes, int32_t w, int32_t h, Image& out) override {
        @autoreleasepool {
            NSData* d = [NSData dataWithBytes:bytes.data() length:bytes.size()];
            CGImageSourceRef s = CGImageSourceCreateWithData((__bridge CFDataRef)d, nullptr);
            CGImageRef i = s ? CGImageSourceCreateImageAtIndex(s, 0, nullptr) : nullptr;
            if (s) CFRelease(s);
            if (!i) return {kCaptureFailed, "artwork"};
            SizeI size;
            ErrorInfo e(stillSize({int32_t(CGImageGetWidth(i)), int32_t(CGImageGetHeight(i))}, w, h, size), "artwork");
            if (!e) e = drawImage(i, size.w, size.h, out);
            CGImageRelease(i);
            return e;
        }
    }
    ErrorInfo publish(const std::string& target, const std::vector<uint8_t>& bytes, const std::function<bool()>& commit) override {
        std::string path = posixPath(target), directory = path.substr(0, path.rfind('/') + 1);
        struct stat st;
        if (lstat(path.c_str(), &st) == 0) return ioError(EEXIST);
        std::string temp = directory + ".vid-" + utf8(NSUUID.UUID.UUIDString) + ".tmp";
        int fd = open(temp.c_str(), O_CREAT | O_EXCL | O_WRONLY | O_CLOEXEC, 0666);
        if (fd < 0) return ioError(errno);
        int err = 0;
        for (size_t at = 0; at < bytes.size() && !err;) {
            ssize_t n = write(fd, bytes.data() + at, bytes.size() - at);
            if (n < 0) { if (errno != EINTR) err = errno; } else at += size_t(n);
        }
        if (close(fd) != 0 && !err) err = errno;
        ErrorInfo e;
        if (err) e = ioError(err);
        else if (!commit()) e = {kCancelled, "capture"};
        else if (renamex_np(temp.c_str(), path.c_str(), RENAME_EXCL) != 0) {
            // Volumes without exclusive rename: a hard link fails in the same atomic way when the name exists.
            if (errno != ENOTSUP && errno != EINVAL) e = ioError(errno);
            else if (link(temp.c_str(), path.c_str()) != 0) e = ioError(errno);
        }
        unlink(temp.c_str());  // gone already after a successful rename
        return e;
    }
    bool sameFile(const SourceDesc& s, const std::string& p) override {
        struct stat a, b;
        return stat(posixPath(s.path).c_str(), &a) == 0 && stat(posixPath(p).c_str(), &b) == 0 && a.st_dev == b.st_dev && a.st_ino == b.st_ino;
    }
};

std::shared_ptr<IBackend> createMacBackend() { return std::make_shared<MacBackend>(); }

}  // namespace vid
