#include <sys/stat.h>

#include <cstdio>

#import "Mac.h"

namespace vid {

std::string utf8(NSString* s) { const char* c = s.UTF8String; return c ? c : ""; }

ErrorInfo fromNSError(NSError* error, const char* operation, int32_t fallback) {
    ErrorInfo e(fallback, operation);
    if (!error) return e;
    e.nativeDomain = utf8(error.domain);
    e.nativeCode = std::to_string(error.code);
    NSError* under = error.userInfo[NSUnderlyingErrorKey];
    // Apple's text is generic and has no path; the underlying numeric code helps to diagnose a parser failure.
    e.nativeMessage = utf8(error.localizedFailureReason ?: @"");
    if (under) e.nativeMessage += (e.nativeMessage.empty() ? "" : " ") + ("(" + utf8(under.domain) + " " + std::to_string(under.code) + ")");
    if ([error.domain isEqual:AVFoundationErrorDomain]) {
        switch (error.code) {
            case AVErrorFileFormatNotRecognized: e.code = kUnsupportedContainer; break;
            case AVErrorDecoderNotFound: case AVErrorIncompatibleAsset: e.code = kUnsupportedCodec; break;
            case AVErrorContentIsProtected: case AVErrorContentIsNotAuthorized: case AVErrorApplicationIsNotAuthorized: e.code = kUnsupported; break;
            case AVErrorOutOfMemory: e.code = kResourceLimit; break;
            case AVErrorServerIncorrectlyConfigured: e.code = kIO; break;
            case AVErrorOperationNotAllowed: e.code = kUnsupported; break;
            case AVErrorUnknown:
                if (under && [under.domain isEqual:NSURLErrorDomain]) return fromNSError(under, operation, kIO);
                break;
            default: break;
        }
    } else if ([error.domain isEqual:NSURLErrorDomain]) {
        e.code = error.code == NSURLErrorTimedOut ? kTimeout : error.code == NSURLErrorCancelled ? kCancelled : kIO;
        if (error.code == NSURLErrorFileDoesNotExist) e.code = kFileNotFound;
    } else if ([error.domain isEqual:NSCocoaErrorDomain]) {
        e.code = error.code == NSFileReadNoSuchFileError || error.code == NSFileNoSuchFileError ? kFileNotFound : kIO;
    } else if ([error.domain isEqual:NSPOSIXErrorDomain]) {
        e.code = error.code == ENOENT ? kFileNotFound : kIO;
    }
    return e;
}

// --- Blocking key loading, woken by cancellation ----------------------------------------------------

static bool load(id<AVAsynchronousKeyValueLoading> object, NSArray<NSString*>* keys, const Cancel& cancel, AVAsset* asset) {
    dispatch_semaphore_t done = dispatch_semaphore_create(0);
    int id = cancel->onCancel([done, asset] { [asset cancelLoading]; dispatch_semaphore_signal(done); });
    [object loadValuesAsynchronouslyForKeys:keys completionHandler:^{ dispatch_semaphore_signal(done); }];
    dispatch_semaphore_wait(done, DISPATCH_TIME_FOREVER);
    cancel->removeCallback(id);
    return !cancel->cancelled();
}

static std::string fourcc(FourCharCode c) {
    std::string s;
    for (int i = 3; i >= 0; --i) { char b = char(c >> (i * 8)); if (b >= 32 && b < 127) s += b; }
    return s;
}

static std::string codecName(FourCharCode c) {
    static const std::map<FourCharCode, const char*> names = {
        {'avc1', "h264"}, {'avc3', "h264"}, {'hvc1', "hevc"}, {'hev1', "hevc"}, {'dvh1', "hevc"}, {'dvhe', "hevc"}, {'av01', "av1"}, {'vp09', "vp9"},
        {'vp08', "vp8"}, {'apcn', "prores"}, {'apch', "prores"}, {'apcs', "prores"}, {'apco', "prores"}, {'ap4h', "prores"}, {'ap4x', "prores"},
        {'mp4v', "mpeg4"}, {'jpeg', "mjpeg"}, {'dmb1', "mjpeg"}, {'mp4a', "aac"}, {'aac ', "aac"}, {'aach', "aac"}, {'aacp', "aac"}, {'paac', "aac"}, {'.mp3', "mp3"},
        {'mp3 ', "mp3"}, {'lpcm', "pcm"}, {'sowt', "pcm"}, {'twos', "pcm"}, {'alac', "alac"}, {'flac', "flac"}, {'fLaC', "flac"}, {'opus', "opus"},
        {'Opus', "opus"}, {'ac-3', "ac3"}, {'ec-3', "eac3"}, {'tx3g', "tx3g"}, {'text', "text"}, {'wvtt', "webvtt"}, {'c608', "cea608"}, {'c708', "cea708"}};
    auto it = names.find(c);
    if (it != names.end()) return it->second;
    std::string s = fourcc(c);
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char x) { return char(tolower(x)); });
    return s.substr(0, s.find_last_not_of(' ') + 1);
}

static std::string language(NSString* code) {
    if (!code.length || [code isEqual:@"und"]) return "";
    return utf8([NSLocale canonicalLanguageIdentifierFromString:code] ?: code);
}

static std::string normalizedColor(CMFormatDescriptionRef f, CFStringRef key) {
    NSString* v = (__bridge NSString*)(CFStringRef)CMFormatDescriptionGetExtension(f, key);
    if (![v isKindOfClass:NSString.class]) return "";
    static NSDictionary* names = @{
        (__bridge NSString*)kCMFormatDescriptionColorPrimaries_ITU_R_709_2: @"bt709", (__bridge NSString*)kCMFormatDescriptionColorPrimaries_ITU_R_2020: @"bt2020",
        (__bridge NSString*)kCMFormatDescriptionColorPrimaries_P3_D65: @"p3-d65", (__bridge NSString*)kCMFormatDescriptionColorPrimaries_DCI_P3: @"p3-dci",
        (__bridge NSString*)kCMFormatDescriptionColorPrimaries_SMPTE_C: @"smpte-c", (__bridge NSString*)kCMFormatDescriptionColorPrimaries_EBU_3213: @"bt470bg",
        (__bridge NSString*)kCMFormatDescriptionTransferFunction_ITU_R_2100_HLG: @"hlg", (__bridge NSString*)kCMFormatDescriptionTransferFunction_SMPTE_ST_2084_PQ: @"pq",
        (__bridge NSString*)kCMFormatDescriptionTransferFunction_sRGB: @"srgb", (__bridge NSString*)kCMFormatDescriptionTransferFunction_Linear: @"linear"};
    return utf8(names[v] ?: v.lowercaseString);
}

// --- Metadata --------------------------------------------------------------------------------------

static std::string metadataKey(AVMetadataItem* item) {
    id key = item.key;
    if ([(NSObject*)key isKindOfClass:NSNumber.class]) {  // four characters; 0xA9 is the copyright sign in both Latin-1 and Mac Roman
        uint32_t n = ((NSNumber*)key).unsignedIntValue;
        unsigned char b[4] = {(unsigned char)(n >> 24), (unsigned char)(n >> 16), (unsigned char)(n >> 8), (unsigned char)n};
        return utf8([[NSString alloc] initWithBytes:b length:4 encoding:NSISOLatin1StringEncoding]);
    }
    return utf8([(NSObject*)key description]);
}

static std::string metadataFormat(AVMetadataItem* item) {
    NSString* k = item.keySpace;
    if ([k isEqual:AVMetadataKeySpaceiTunes]) return "itunes";
    if ([k isEqual:AVMetadataKeySpaceID3]) return "id3";
    if ([k isEqual:AVMetadataKeySpaceQuickTimeUserData] || [k isEqual:AVMetadataKeySpaceQuickTimeMetadata]) return "quicktime";
    if ([k isEqual:AVMetadataKeySpaceISOUserData]) return "iso";
    if ([k isEqual:@"vorb"]) return "vorbis";
    return utf8([k lowercaseString]);
}

static std::string metadataText(AVMetadataItem* item) {
    if (NSString* s = item.stringValue) return utf8(s);
    if (item.numberValue) return utf8(item.numberValue.stringValue);
    return "";
}

static void mapTag(Tags& t, const std::string& rawKey, const std::string& value, NSData* data) {
    std::string k = rawKey;
    std::transform(k.begin(), k.end(), k.begin(), [](unsigned char c) { return char(c < 128 ? tolower(c) : c); });
    static const std::map<std::string, std::string Tags::*> text = {
        {"©nam", &Tags::title}, {"tit2", &Tags::title}, {"tt2", &Tags::title}, {"title", &Tags::title}, {"com.apple.quicktime.title", &Tags::title}, {"com.apple.quicktime.displayname", &Tags::title},
        {"©art", &Tags::artist}, {"tpe1", &Tags::artist}, {"tp1", &Tags::artist}, {"artist", &Tags::artist}, {"com.apple.quicktime.artist", &Tags::artist},
        {"©alb", &Tags::album}, {"talb", &Tags::album}, {"tal", &Tags::album}, {"album", &Tags::album}, {"com.apple.quicktime.album", &Tags::album},
        {"aart", &Tags::albumArtist}, {"tpe2", &Tags::albumArtist}, {"tp2", &Tags::albumArtist}, {"albumartist", &Tags::albumArtist}, {"album_artist", &Tags::albumArtist},
        {"©wrt", &Tags::composer}, {"©com", &Tags::composer}, {"tcom", &Tags::composer}, {"tcm", &Tags::composer}, {"composer", &Tags::composer}, {"com.apple.quicktime.composer", &Tags::composer},
        {"©gen", &Tags::genre}, {"gnre", &Tags::genre}, {"tcon", &Tags::genre}, {"tco", &Tags::genre}, {"genre", &Tags::genre}, {"com.apple.quicktime.genre", &Tags::genre},
        {"©day", &Tags::date}, {"tdrc", &Tags::date}, {"tyer", &Tags::date}, {"tye", &Tags::date}, {"date", &Tags::date}, {"com.apple.quicktime.year", &Tags::date},
        {"©cmt", &Tags::comment}, {"comm", &Tags::comment}, {"com", &Tags::comment}, {"comment", &Tags::comment}, {"com.apple.quicktime.comment", &Tags::comment},
        {"desc", &Tags::description}, {"©des", &Tags::description}, {"tit3", &Tags::description}, {"description", &Tags::description}, {"com.apple.quicktime.description", &Tags::description},
        {"cprt", &Tags::copyright}, {"©cpy", &Tags::copyright}, {"tcop", &Tags::copyright}, {"copyright", &Tags::copyright}, {"com.apple.quicktime.copyright", &Tags::copyright},
        {"©too", &Tags::encoder}, {"©enc", &Tags::encoder}, {"tenc", &Tags::encoder}, {"encoder", &Tags::encoder}, {"com.apple.quicktime.encodedby", &Tags::encoder},
        {"com.apple.quicktime.creationdate", &Tags::creationDate}, {"creation_time", &Tags::creationDate},
        {"com.apple.quicktime.location.iso6709", &Tags::location}, {"©xyz", &Tags::location}, {"location", &Tags::location},
        {"©mak", &Tags::make}, {"com.apple.quicktime.make", &Tags::make}, {"©mod", &Tags::model}, {"com.apple.quicktime.model", &Tags::model},
        {"©swr", &Tags::software}, {"com.apple.quicktime.software", &Tags::software}};
    auto it = text.find(k);
    if (it != text.end()) { if ((t.*(it->second)).empty()) t.*(it->second) = value; return; }
    int32_t Tags::*number = k == "trkn" || k == "trck" || k == "trk" || k == "tracknumber" || k == "track" || k == "com.apple.quicktime.track" ? &Tags::track
                            : k == "disk" || k == "tpos" || k == "tpa" || k == "discnumber" || k == "disc" ? &Tags::disc : nullptr;
    if (!number || t.*number) return;
    if (data.length >= 4) { auto b = (const uint8_t*)data.bytes; t.*number = b[2] << 8 | b[3]; }  // itunes: 0 0 track total
    else t.*number = positiveNumerator(value);
}

static void readTags(AVAsset* asset, AVAssetTrack* video, Tags& t) {
    for (AVMetadataItem* m in asset.commonMetadata) {
        std::string v = metadataText(m);
        if (v.empty()) continue;
        NSString* k = m.commonKey;
        auto set = [&](NSString* key, std::string& to) { if ([k isEqual:key] && to.empty()) to = v; };
        set(AVMetadataCommonKeyTitle, t.title); set(AVMetadataCommonKeyArtist, t.artist); set(AVMetadataCommonKeyAlbumName, t.album);
        set(AVMetadataCommonKeyCopyrights, t.copyright); set(AVMetadataCommonKeyMake, t.make); set(AVMetadataCommonKeyModel, t.model);
        set(AVMetadataCommonKeyLocation, t.location);
    }
    auto pass = [&](NSArray<AVMetadataItem*>* items) {
        for (AVMetadataItem* m in items) {
            if ([m.keySpace isEqual:AVMetadataKeySpaceCommon]) continue;
            std::string key = metadataKey(m), value = metadataText(m);
            id v = m.value;
            NSData* data = [(NSObject*)v isKindOfClass:NSData.class] ? (NSData*)v : nil;
            mapTag(t, key, value, data);
            if (!value.empty() && !data) t.raw.push_back({key, value, metadataFormat(m), utf8(m.extendedLanguageTag ?: @"")});
        }
    };
    pass(asset.metadata);
    if (video) pass(video.metadata);
}

static void readArtwork(AVAsset* asset, Media& media) {
    NSMutableArray<AVMetadataItem*>* items = [NSMutableArray array];
    for (AVMetadataItem* m in [AVMetadataItem metadataItemsFromArray:asset.metadata withKey:nil keySpace:nil]) {
        bool art = [m.commonKey isEqual:AVMetadataCommonKeyArtwork] || [m.identifier isEqual:AVMetadataIdentifierID3MetadataAttachedPicture];
        if (!art) continue;
        NSString* type = [(NSObject*)m.extraAttributes[AVMetadataExtraAttributeInfoKey] description] ?: [m.extraAttributes[@"pictureType"] description];
        bool front = [type.lowercaseString containsString:@"front"];
        if (front) [items insertObject:m atIndex:0]; else [items addObject:m];
    }
    if (!items.count)
        for (AVMetadataItem* m in asset.commonMetadata) if ([m.commonKey isEqual:AVMetadataCommonKeyArtwork]) [items addObject:m];
    for (AVMetadataItem* m in items) {
        NSData* d = m.dataValue;
        if (!d && [(NSObject*)m.value isKindOfClass:NSDictionary.class]) d = ((NSDictionary*)m.value)[@"data"];
        if (!d.length) continue;
        if (d.length > size_t(kMaxArtworkBytes)) { media.artworkError = kResourceLimit; continue; }
        CGImageSourceRef src = CGImageSourceCreateWithData((__bridge CFDataRef)d, nullptr);
        if (!src) continue;
        NSString* uti = (__bridge NSString*)CGImageSourceGetType(src);
        NSDictionary* p = CFBridgingRelease(CGImageSourceCopyPropertiesAtIndex(src, 0, nullptr));
        SizeI ignored;
        int32_t err = p ? stillSize({[p[(id)kCGImagePropertyPixelWidth] intValue], [p[(id)kCGImagePropertyPixelHeight] intValue]}, 0, 0, ignored) : int32_t(kCaptureFailed);
        if (!err) {
            if ([uti isEqual:@"public.png"] || [uti isEqual:@"public.jpeg"]) {
                media.artwork.assign((const uint8_t*)d.bytes, (const uint8_t*)d.bytes + d.length);
            } else if (CGImageRef image = CGImageSourceCreateImageAtIndex(src, 0, nullptr)) {
                Image pixels;
                if (!drawImage(image, int32_t(CGImageGetWidth(image)), int32_t(CGImageGetHeight(image)), pixels)) encodeImage(pixels, @"public.png", media.artwork);
                CGImageRelease(image);
            }
        } else if (err == kResourceLimit) {
            media.artworkError = err;
        }
        CFRelease(src);
        if (!media.artwork.empty()) { media.artworkError = kOK; return; }
    }
}

// --- Inspection ------------------------------------------------------------------------------------

// Signature check only, so that a misleading extension is never reported. The OS does all parsing.
static std::string containerOf(NSString* path) {
    FILE* f = fopen(path.fileSystemRepresentation, "rb");
    if (!f) return "";
    unsigned char b[12] = {};
    size_t n = fread(b, 1, sizeof b, f);
    fclose(f);
    auto is = [&](size_t at, const char* s) { return n >= at + strlen(s) && !memcmp(b + at, s, strlen(s)); };
    if (is(4, "ftyp")) return is(8, "qt  ") ? "mov" : is(8, "M4A ") || is(8, "M4B ") ? "m4a" : "mp4";
    if (is(4, "moov") || is(4, "mdat") || is(4, "wide") || is(4, "free") || is(4, "skip")) return "mov";
    if (is(0, "RIFF") && is(8, "WAVE")) return "wav";
    if (is(0, "RIFF") && is(8, "AVI ")) return "avi";
    if (is(0, "ID3")) return "mp3";
    if (is(0, "fLaC")) return "flac";
    if (is(0, "FORM")) return "aiff";
    if (is(0, "caff")) return "caf";
    if (is(0, "OggS")) return "ogg";
    if (is(0, "\x1A\x45\xDF\xA3")) return "matroska";
    if (n > 1 && b[0] == 0xFF && (b[1] & 0xF6) == 0xF0) return "aac";
    if (n > 1 && b[0] == 0xFF && (b[1] & 0xE0) == 0xE0) return "mp3";
    return "";
}

static void addOptions(AVAsset* asset, AVMediaCharacteristic characteristic, TrackType type, MacReader& reader, Media& media) {
    AVMediaSelectionGroup* group = [asset mediaSelectionGroupForMediaCharacteristic:characteristic];
    if (!group) return;
    std::vector<Track*> same;
    for (auto& t : media.tracks) if (t.type == type) same.push_back(&t);
    bool stream = media.tracks.empty() || asset.tracks.count == 0;
    size_t n = 0;
    int32_t next = 1;
    for (auto& t : media.tracks) next = std::max(next, t.id + 1);
    for (AVMediaSelectionOption* o in group.options) {
        Track* match = nullptr;
        if (stream) {
            if ([o hasMediaCharacteristic:AVMediaCharacteristicContainsOnlyForcedSubtitles]) continue;
            Track t;
            t.id = next++;
            t.type = type;
            t.title = utf8(o.displayName);
            media.tracks.push_back(t);
            match = &media.tracks.back();
        } else {
            // File-based options carry the persistent track ID; otherwise only an unambiguous one-to-one order is accepted.
            NSNumber* id = [(NSObject*)o.propertyList isKindOfClass:NSDictionary.class] ? ((NSDictionary*)o.propertyList)[@"MediaSelectionOptionsPersistentID"] : nil;
            for (auto* t : same) if (id && t->id == id.intValue) match = t;
            if (!match && !id && same.size() == group.options.count) match = same[n];
        }
        ++n;
        if (!match) continue;
        match->switchable = true;
        match->isDefault = [o isEqual:group.defaultOption];
        match->isEnabled = match->isDefault && type == TrackType::Audio;
        if (match->language.empty()) match->language = language(o.extendedLanguageTag);
        reader.options[match->id] = o;
    }
    if (type == TrackType::Audio) {  // exactly one audible selection
        bool any = false;
        for (auto& t : media.tracks) if (t.type == type) { t.isEnabled = t.isEnabled && !any; any = any || t.isEnabled; }
        if (!any) for (auto& t : media.tracks) if (t.type == type && t.switchable) { t.isEnabled = true; break; }
    }
}

ErrorInfo openMacReader(const SourceDesc& source, const Cancel& cancel, std::shared_ptr<IReader>& out, Media& media) {
    @autoreleasepool {
        auto reader = std::make_shared<MacReader>();
        reader->remote = source.remote;
        NSURL* url = nil;
        NSString* text = [NSString stringWithUTF8String:source.path.c_str()];
        if (!text) return {kInvalidParameter, "open"};
        if (source.remote) {
            url = [NSURL URLWithString:text];
            if (!url.host.length) return {kInvalidParameter, "open"};
        } else {
            if (source.path[0] != '/') {
                url = CFBridgingRelease(CFURLCreateWithFileSystemPath(nullptr, (__bridge CFStringRef)text, kCFURLHFSPathStyle, false));
                if (!url.path.length) return {kFileNotFound, "open"};
            } else {
                url = [NSURL fileURLWithPath:text isDirectory:NO];
            }
            struct stat st;
            const char* p = url.fileSystemRepresentation;
            ErrorInfo e;
            if (stat(p, &st) != 0) e.code = errno == ENOENT || errno == ENOTDIR ? kFileNotFound : kIO;
            else if (!S_ISREG(st.st_mode)) e.code = kUnsupportedContainer;
            else if (access(p, R_OK) != 0) e.code = kIO;
            else if (st.st_size == 0) e.code = kUnsupportedContainer;
            if (e) { e.operation = "open"; if (e.code != kUnsupportedContainer) { e.nativeDomain = "errno"; e.nativeCode = std::to_string(errno); } return e; }
            media.info.container = containerOf(url.path);
        }
        AVURLAsset* asset = [AVURLAsset URLAssetWithURL:url options:@{AVURLAssetPreferPreciseDurationAndTimingKey: @(!source.remote),
                                                                     AVURLAssetReferenceRestrictionsKey: @(AVAssetReferenceRestrictionForbidAll)}];
        NSArray* keys = @[@"playable", @"readable", @"tracks", @"duration", @"hasProtectedContent", @"commonMetadata", @"metadata", @"preferredRate", @"preferredVolume",
                          @"availableChapterLocales", @"availableMediaCharacteristicsWithMediaSelectionOptions"];
        if (!load(asset, keys, cancel, asset)) return {kCancelled, "open"};
        NSError* error = nil;
        for (NSString* k in @[@"tracks", @"duration", @"playable"])
            if ([asset statusOfValueForKey:k error:&error] == AVKeyValueStatusFailed) return fromNSError(error, "open");
        if (asset.hasProtectedContent) return {kUnsupported, "open", "Protected media is not supported"};
        reader->asset = asset;
        MediaInfo& i = media.info;
        double duration = seconds(asset.duration);
        i.live = CMTIME_IS_INDEFINITE(asset.duration);
        i.duration = i.live ? -1 : duration;
        i.seekable = !i.live && duration > 0;
        i.preferredRate = asset.preferredRate > 0 ? asset.preferredRate : 1;
        i.preferredVolume = asset.preferredVolume;

        bool undecodable = false, usable = false;
        std::string missing;
        for (AVAssetTrack* t in asset.tracks) {
            if (!load(t, @[@"formatDescriptions", @"naturalSize", @"preferredTransform", @"nominalFrameRate", @"estimatedDataRate", @"languageCode", @"extendedLanguageTag",
                           @"segments", @"metadata", @"enabled", @"decodable", @"playable"], cancel, asset))
                return {kCancelled, "open"};
            Track x;
            x.id = t.trackID;
            CMFormatDescriptionRef f = (__bridge CMFormatDescriptionRef)t.formatDescriptions.firstObject;
            FourCharCode sub = f ? CMFormatDescriptionGetMediaSubType(f) : 0;
            x.codec = f ? codecName(sub) : "";
            x.language = language(t.extendedLanguageTag ?: t.languageCode);
            x.isDefault = x.isEnabled = t.enabled;
            for (AVMetadataItem* m in t.metadata) if ([m.commonKey isEqual:AVMetadataCommonKeyTitle] && x.title.empty()) x.title = metadataText(m);
            i.bitRate += t.estimatedDataRate;
            if ([t.mediaType isEqual:AVMediaTypeVideo] && f) {
                x.type = TrackType::Video;
                CGAffineTransform m = t.preferredTransform;
                CGSize shown = CMVideoFormatDescriptionGetPresentationDimensions(f, true, true);
                CGRect r = CGRectApplyAffineTransform(CGRectMake(0, 0, shown.width, shown.height), m);
                x.width = int32_t(std::lround(std::fabs(r.size.width)));
                x.height = int32_t(std::lround(std::fabs(r.size.height)));
                if (!t.decodable) { undecodable = true; missing = x.codec; }
                else usable = true;
                if (!reader->video || (!reader->video.enabled && t.enabled)) {
                    reader->video = t;
                    CMVideoDimensions d = CMVideoFormatDescriptionGetDimensions(f);
                    i.encodedWidth = d.width;
                    i.encodedHeight = d.height;
                    i.width = x.width;
                    i.height = x.height;
                    double sign = m.a * m.d - m.b * m.c < 0 ? -1 : 1;  // mirrored: undo the flip before reading the angle
                    int32_t angle = int32_t(std::lround(std::atan2(m.b * sign, m.a * sign) * 180 / M_PI));
                    i.rotation = (angle % 360 + 360) % 360;
                    i.frameRate = t.nominalFrameRate;
                    i.videoCodec = x.codec;
                    i.colorPrimaries = normalizedColor(f, kCMFormatDescriptionExtension_ColorPrimaries);
                    i.transferFunction = normalizedColor(f, kCMFormatDescriptionExtension_TransferFunction);
                    i.hdr = sub == 'dvh1' || sub == 'dvhe' ? "dolby-vision" : i.transferFunction == "hlg" ? "hlg" : i.transferFunction == "pq" ? "pq" : "";
                }
                i.hasVideo = true;
            } else if ([t.mediaType isEqual:AVMediaTypeAudio] && f) {
                x.type = TrackType::Audio;
                if (auto* a = CMAudioFormatDescriptionGetStreamBasicDescription(f)) { x.channels = int32_t(a->mChannelsPerFrame); x.sampleRate = a->mSampleRate; }
                if (!i.hasAudio || (t.enabled && i.audioCodec.empty())) i.audioCodec = x.codec;
                if (!t.decodable) { undecodable = true; if (missing.empty()) missing = x.codec; }
                else usable = true;
                i.hasAudio = true;
            } else if ([t.mediaType isEqual:AVMediaTypeSubtitle] || [t.mediaType isEqual:AVMediaTypeClosedCaption] || [t.mediaType isEqual:AVMediaTypeText]) {
                bool chapterText = [t.mediaType isEqual:AVMediaTypeText] && !t.enabled && asset.availableChapterLocales.count;
                if (chapterText) continue;
                x.type = TrackType::Subtitle;
                x.isEnabled = false;
            } else {
                continue;
            }
            media.tracks.push_back(x);
        }
        if (asset.tracks.count && !usable) {
            ErrorInfo e(undecodable ? kUnsupportedCodec : kUnsupportedContainer, "open");
            e.nativeMessage = missing;
            return e;
        }
        if (!asset.tracks.count && !(source.remote && asset.playable)) return {kUnsupportedContainer, "open"};
        if (source.remote && !asset.tracks.count) i.container = "hls";
        reader->hdr = !i.hdr.empty();
        for (auto& t : media.tracks) if (t.type == TrackType::Video) t.isEnabled = reader->video && t.id == reader->video.trackID;
        addOptions(asset, AVMediaCharacteristicAudible, TrackType::Audio, *reader, media);
        addOptions(asset, AVMediaCharacteristicLegible, TrackType::Subtitle, *reader, media);

        readTags(asset, reader->video, media.tags);
        readArtwork(asset, media);
        if (asset.availableChapterLocales.count) {
            NSArray* languages = [NSLocale.preferredLanguages arrayByAddingObjectsFromArray:[asset.availableChapterLocales valueForKey:@"localeIdentifier"]];
            for (AVTimedMetadataGroup* g in [asset chapterMetadataGroupsBestMatchingPreferredLanguages:languages]) {
                Chapter c;
                for (AVMetadataItem* m in g.items) if ([m.commonKey isEqual:AVMetadataCommonKeyTitle] && c.title.empty()) c.title = metadataText(m);
                c.start = std::max(0.0, seconds(g.timeRange.start));
                double end = seconds(CMTimeRangeGetEnd(g.timeRange));
                c.end = end > c.start ? end : -1;
                media.chapters.push_back(c);
            }
        }
        if (cancel->cancelled()) return {kCancelled, "open"};
        out = reader;
        return {};
    }
}

// --- Frames ----------------------------------------------------------------------------------------

CMTime MacReader::toTime(double s) const {
    int32_t scale = video ? video.naturalTimeScale : 0;
    if (scale > 0) {
        double n = std::round(s * scale);
        if (std::fabs(n / scale - s) <= 1e-6) return CMTimeMake(int64_t(n), scale);  // the caller means this tick
    }
    return CMTimeMake(int64_t(std::floor(s * 1e9)), 1000000000);
}

// Finds the sample shown at movie time t, moves by `steps` in presentation order and returns its movie time.
bool MacReader::locate(CMTime t, int32_t steps, CMTime& start, ErrorInfo& e) const {
    if (!video || !video.canProvideSampleCursors) { e = {kUnsupported, "step"}; return false; }
    AVAssetTrackSegment* segment = [video segmentForTrackTime:t];
    if (!segment || segment.empty) {  // after the last edit the last frame stays; before the first there is none
        AVAssetTrackSegment* last = nil;
        for (AVAssetTrackSegment* s in video.segments) if (!s.empty) last = s;
        if (!last || CMTimeCompare(t, CMTimeRangeGetEnd(last.timeMapping.target)) < 0) { e = {kCaptureFailed, "frame"}; return false; }
        segment = last;
        t = CMTimeSubtract(CMTimeRangeGetEnd(last.timeMapping.target), CMTimeMake(1, std::max<int32_t>(video.naturalTimeScale, 1)));
    }
    CMTimeMapping map = segment.timeMapping;
    CMTime mediaTime = CMTimeMapTimeFromRangeToRange(t, map.target, map.source);
    AVSampleCursor* c = [video makeSampleCursorWithPresentationTimeStamp:mediaTime];
    if (!c) { e = {kCaptureFailed, "frame"}; return false; }
    // Be explicit about "at or before": never trust the initial position.
    while (CMTimeCompare(c.presentationTimeStamp, mediaTime) > 0) if ([c stepInPresentationOrderByCount:-1] != -1) break;
    for (;;) {
        AVSampleCursor* n = [c copy];
        if ([n stepInPresentationOrderByCount:1] != 1 || CMTimeCompare(n.presentationTimeStamp, mediaTime) > 0) break;
        c = n;
    }
    if (steps && [c stepInPresentationOrderByCount:steps] != steps) { e = {kOutOfRange, "step"}; return false; }
    CMTime pts = c.presentationTimeStamp;
    if (steps && (CMTimeCompare(pts, map.source.start) < 0 || CMTimeCompare(pts, CMTimeRangeGetEnd(map.source)) >= 0)) {
        // The neighbour may belong to another edit. Only a single continuous edit is resolved exactly.
        e = {video.segments.count > 1 ? kUnsupported : kOutOfRange, "step"};
        for (AVAssetTrackSegment* s in video.segments) if (!s.empty && s != segment && CMTimeRangeContainsTime(s.timeMapping.source, pts)) { start = CMTimeMapTimeFromRangeToRange(pts, s.timeMapping.source, s.timeMapping.target); e = {}; return true; }
        if (video.segments.count <= 2) e.code = kOutOfRange;
        return false;
    }
    if (CMTimeCompare(pts, map.source.start) < 0) pts = map.source.start;  // a sample that began before the edit
    start = CMTimeMapTimeFromRangeToRange(pts, map.source, map.target);
    return true;
}

ErrorInfo MacReader::sampleTime(double from, int32_t steps, const Cancel&, double& out) {
    @autoreleasepool {
        CMTime t;
        ErrorInfo e;
        if (!locate(toTime(from), steps, t, e)) return e;
        out = seconds(t);
        return {};
    }
}

ErrorInfo drawImage(CGImageRef source, int32_t w, int32_t h, Image& out) {
    if (w <= 0 || h <= 0) return {kCaptureFailed, "frame"};
    size_t stride = (size_t(w) * 4 + 15) & ~size_t(15);
    if (w > kMaxAxis || h > kMaxAxis || int64_t(w) * h > kMaxPixels || int64_t(stride) * h > kMaxImageBytes) return {kResourceLimit, "frame"};
    out.pixels.assign(stride * size_t(h), 0);
    out.width = w;
    out.height = h;
    out.stride = stride;
    CGColorSpaceRef srgb = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    CGContextRef c = CGBitmapContextCreate(out.pixels.data(), size_t(w), size_t(h), 8, stride, srgb, uint32_t(kCGImageAlphaNoneSkipFirst) | uint32_t(kCGBitmapByteOrder32Little));
    CGColorSpaceRelease(srgb);
    if (!c) return {kCaptureFailed, "frame"};
    bool same = CGImageGetWidth(source) == size_t(w) && CGImageGetHeight(source) == size_t(h);
    CGContextSetInterpolationQuality(c, same ? kCGInterpolationNone : kCGInterpolationHigh);
    CGContextDrawImage(c, CGRectMake(0, 0, w, h), source);
    CGContextRelease(c);
    return {};
}

ErrorInfo MacReader::frame(const FrameRequest& q, const Cancel& cancel, Image& out) {
    @autoreleasepool {
        CMTime want = toTime(q.time);
        ErrorInfo e;
        bool exact = video && video.canProvideSampleCursors;
        if (exact && !locate(want, 0, want, e)) return e;
        if (!video) return {kUnsupported, "frame"};
        AVAssetImageGenerator* g = [AVAssetImageGenerator assetImageGeneratorWithAsset:asset];
        g.appliesPreferredTrackTransform = YES;
        g.apertureMode = AVAssetImageGeneratorApertureModeCleanAperture;
        g.requestedTimeToleranceBefore = g.requestedTimeToleranceAfter = kCMTimeZero;
        if (@available(macOS 15.0, *)) g.dynamicRangePolicy = AVAssetImageGeneratorDynamicRangePolicyForceSDR;
        __block CGImageRef image = nullptr;
        __block CMTime actual = kCMTimeInvalid;
        __block NSError* error = nil;
        __block AVAssetImageGeneratorResult result = AVAssetImageGeneratorFailed;
        dispatch_semaphore_t done = dispatch_semaphore_create(0);
        int id = cancel->onCancel([g] { [g cancelAllCGImageGeneration]; });
        [g generateCGImagesAsynchronouslyForTimes:@[[NSValue valueWithCMTime:want]]
                                completionHandler:^(CMTime, CGImageRef i, CMTime a, AVAssetImageGeneratorResult r, NSError* err) {
                                    image = i ? CGImageRetain(i) : nullptr;
                                    actual = a;
                                    result = r;
                                    error = err;
                                    dispatch_semaphore_signal(done);
                                }];
        dispatch_semaphore_wait(done, DISPATCH_TIME_FOREVER);
        cancel->removeCallback(id);
        if (cancel->cancelled() || result == AVAssetImageGeneratorCancelled) e = {kCancelled, "frame"};
        else if (!image) { e = fromNSError(error, "frame", kCaptureFailed); if (e.code == kBackend) e.code = kCaptureFailed; }
        // An approximate neighbour is not a success.
        else if (exact && std::fabs(seconds(actual) - seconds(want)) > 1e-4) { e = {kCaptureFailed, "frame"}; e.nativeMessage = "The requested sample was not returned"; }
        else e = drawImage(image, q.width, q.height, out);
        if (image) CGImageRelease(image);
        out.time = seconds(actual);
        return e;
    }
}

}  // namespace vid
