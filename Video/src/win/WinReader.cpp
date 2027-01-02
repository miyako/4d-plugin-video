#include "Win.h"

#include <initguid.h>  // the property keys below are defined here
#include <propkey.h>
#include <propvarutil.h>
#include <shlobj_core.h>

#include <algorithm>
#include <cwctype>

namespace vid {

// --- Opening ----------------------------------------------------------------------------------------

// A media source that is shut down exactly once, also by a cancellation from another thread. Shutting it down makes a
// blocked ReadSample return, which is the only way to interrupt a synchronous reader.
struct Source {
    ComPtr<IMFMediaSource> media;
    std::atomic<bool> down{false};
    void shutdown() { if (media && !down.exchange(true)) media->Shutdown(); }
    ~Source() { shutdown(); }
};

struct ResolveDone : Microsoft::WRL::RuntimeClass<Microsoft::WRL::RuntimeClassFlags<Microsoft::WRL::ClassicCom>, IMFAsyncCallback> {
    std::mutex m;
    std::condition_variable cv;
    ComPtr<IMFAsyncResult> result;
    bool done = false;
    STDMETHODIMP GetParameters(DWORD*, DWORD*) override { return E_NOTIMPL; }
    STDMETHODIMP Invoke(IMFAsyncResult* r) override {
        { std::lock_guard<std::mutex> l(m); result = r; done = true; }
        cv.notify_all();
        return S_OK;
    }
    void wake() { { std::lock_guard<std::mutex> l(m); done = true; } cv.notify_all(); }
};

static ErrorInfo openSource(const SourceDesc& d, const Cancel& cancel, std::shared_ptr<Source>& out) {
    const MediaApi& api = mediaApi();
    ComPtr<IMFSourceResolver> resolver;
    HRESULT hr = api.CreateSourceResolver(&resolver);
    if (FAILED(hr)) return fromHResult(hr, "open");
    std::wstring name = wide(d.path);
    // Content decides the container, not the extension.
    DWORD flags = MF_RESOLUTION_MEDIASOURCE | MF_RESOLUTION_READ | MF_RESOLUTION_CONTENT_DOES_NOT_HAVE_TO_MATCH_EXTENSION_OR_MIME_TYPE;
    ComPtr<IUnknown> made, cookie;
    MF_OBJECT_TYPE type = MF_OBJECT_INVALID;
    if (!d.remote) {
        // A byte stream, because a URL resolver would read '#' and '%' in a file name as syntax.
        ComPtr<IMFByteStream> bytes;
        hr = api.CreateFile_(MF_ACCESSMODE_READ, MF_OPENMODE_FAIL_IF_NOT_EXIST, MF_FILEFLAGS_NONE, name.c_str(), &bytes);
        if (FAILED(hr)) return fromHResult(hr, "open", kIO);
        hr = resolver->CreateObjectFromByteStream(bytes.Get(), name.c_str(), flags, nullptr, &type, &made);
    } else {
        auto wait = Microsoft::WRL::Make<ResolveDone>();
        hr = resolver->BeginCreateObjectFromURL(name.c_str(), flags, nullptr, &cookie, wait.Get(), nullptr);
        if (SUCCEEDED(hr)) {
            int id = cancel->onCancel([wait] { wait->wake(); });
            ComPtr<IMFAsyncResult> result;
            {
                std::unique_lock<std::mutex> l(wait->m);
                wait->cv.wait(l, [&] { return wait->done; });
                result = wait->result;
            }
            cancel->removeCallback(id);
            if (!result) { resolver->CancelObjectCreation(cookie.Get()); return {kCancelled, "open"}; }
            hr = resolver->EndCreateObjectFromURL(result.Get(), &type, &made);
        }
    }
    auto s = std::make_shared<Source>();
    if (SUCCEEDED(hr)) hr = made.As(&s->media);
    if (FAILED(hr)) return fromHResult(hr, "open");
    out = std::move(s);
    return {};
}

ErrorInfo openMediaSource(const SourceDesc& d, const Cancel& cancel, ComPtr<IMFMediaSource>& out) {
    std::shared_ptr<Source> s;
    if (ErrorInfo e = openSource(d, cancel, s)) return e;
    s->down = true;  // no longer ours
    out = s->media;
    return {};
}

// A source reader of its own per operation: no shared position, and a cancelled one is simply dropped.
struct Opened {
    std::shared_ptr<Source> source;
    ComPtr<IMFSourceReader> reader;
    Cancel cancel;
    int callback = 0;
    ~Opened() {
        if (cancel && callback) cancel->removeCallback(callback);
        if (source) source->shutdown();  // closes the file now
        if (reader) releaseLater(std::move(reader));
    }
};

static ErrorInfo openReader(const SourceDesc& d, const Cancel& cancel, DWORD stream, bool decode, Opened& o) {
    if (ErrorInfo e = openSource(d, cancel, o.source)) return e;
    const MediaApi& api = mediaApi();
    ComPtr<IMFAttributes> a;
    HRESULT hr = api.CreateAttributes(&a, 2);
    if (SUCCEEDED(hr) && decode) hr = a->SetUINT32(MF_SOURCE_READER_ENABLE_ADVANCED_VIDEO_PROCESSING, TRUE);
    if (SUCCEEDED(hr)) hr = api.CreateSourceReader(o.source->media.Get(), a.Get(), &o.reader);
    if (SUCCEEDED(hr)) hr = o.reader->SetStreamSelection(DWORD(MF_SOURCE_READER_ALL_STREAMS), FALSE);
    if (SUCCEEDED(hr)) hr = o.reader->SetStreamSelection(stream, TRUE);
    if (FAILED(hr)) return fromHResult(hr, "frame");
    std::weak_ptr<Source> weak = o.source;
    o.cancel = cancel;
    o.callback = cancel->onCancel([weak] { if (auto s = weak.lock()) s->shutdown(); });
    return cancel->cancelled() ? ErrorInfo(kCancelled, "frame") : ErrorInfo();
}

static HRESULT seekTo(IMFSourceReader* r, double t, double length) {
    if (length >= 0) t = std::min(t, length - 0.001);  // the last pictures can start later than that, see WinReader::origin
    PROPVARIANT v;
    PropVariantInit(&v);
    v.vt = VT_I8;
    v.hVal.QuadPart = ticks(std::max(0.0, t));
    return r->SetCurrentPosition(GUID_NULL, v);  // lands on the key frame at or before t
}

// By default the video processor resamples a stream with a variable frame rate to a constant one, which drops and retimes pictures.
static void keepFrameTimes(IMFSourceReader* r, DWORD stream) {
    ComPtr<IMFSourceReaderEx> ex;
    if (FAILED(r->QueryInterface(IID_PPV_ARGS(&ex)))) return;
    for (DWORD k = 0;; ++k) {
        GUID category = GUID_NULL;
        ComPtr<IMFTransform> t;
        ComPtr<IMFAttributes> a;
        if (FAILED(ex->GetTransformForStream(stream, k, &category, &t))) return;
        if (category == MFT_CATEGORY_VIDEO_PROCESSOR && SUCCEEDED(t->GetAttributes(&a)) && a) a->SetUINT32(MF_XVP_DISABLE_FRC, TRUE);
    }
}

// --- Frames -----------------------------------------------------------------------------------------

struct Shape { UINT32 w = 0, h = 0; LONG stride = 0; MFVideoArea aperture = {}; UINT32 parN = 1, parD = 1, rotation = 0; };

static ErrorInfo shapeOf(IMFSourceReader* r, DWORD stream, Shape& s) {
    ComPtr<IMFMediaType> t;
    HRESULT hr = r->GetCurrentMediaType(stream, &t);
    if (SUCCEEDED(hr)) hr = MFGetAttributeSize(t.Get(), MF_MT_FRAME_SIZE, &s.w, &s.h);
    if (FAILED(hr)) return fromHResult(hr, "frame", kCaptureFailed);
    if (FAILED(MFGetAttributeRatio(t.Get(), MF_MT_PIXEL_ASPECT_RATIO, &s.parN, &s.parD)) || !s.parN || !s.parD) s.parN = s.parD = 1;
    UINT32 stride = 0;
    s.stride = SUCCEEDED(t->GetUINT32(MF_MT_DEFAULT_STRIDE, &stride)) ? LONG(INT32(stride)) : LONG(s.w * 4);
    s.rotation = MFGetAttributeUINT32(t.Get(), MF_MT_VIDEO_ROTATION, 0);  // still present: the processor has not applied it
    if (FAILED(t->GetBlob(MF_MT_MINIMUM_DISPLAY_APERTURE, reinterpret_cast<UINT8*>(&s.aperture), sizeof s.aperture, nullptr)) || s.aperture.Area.cx <= 0 || s.aperture.Area.cy <= 0) {
        s.aperture = {};
        s.aperture.Area = {LONG(s.w), LONG(s.h)};
    }
    return {};
}

static ErrorInfo copySample(IMFSample* sample, const Shape& s, int32_t w, int32_t h, Image& out) {
    ComPtr<IMFMediaBuffer> buffer;
    HRESULT hr = sample->ConvertToContiguousBuffer(&buffer);
    if (FAILED(hr)) return fromHResult(hr, "frame", kCaptureFailed);
    // Prefer the 2D view: its pitch is the real one, and negative for a bottom-up picture.
    ComPtr<IMF2DBuffer> two;
    BYTE* first = nullptr;
    LONG pitch = 0;
    DWORD length = 0;
    bool is2D = SUCCEEDED(buffer.As(&two)) && SUCCEEDED(two->Lock2D(&first, &pitch));
    if (!is2D) {
        hr = buffer->Lock(&first, nullptr, &length);
        if (FAILED(hr)) return fromHResult(hr, "frame", kCaptureFailed);
        pitch = s.stride;
        if (size_t(std::abs(pitch)) * s.h > length || size_t(std::abs(pitch)) < size_t(s.w) * 4) { buffer->Unlock(); return {kCaptureFailed, "frame"}; }
        if (pitch < 0) first += size_t(-pitch) * (s.h - 1);
    }
    std::vector<uint8_t> packed(size_t(s.w) * 4 * s.h);
    for (UINT32 y = 0; y < s.h; ++y) memcpy(packed.data() + size_t(s.w) * 4 * y, first + ptrdiff_t(pitch) * ptrdiff_t(y), size_t(s.w) * 4);
    if (is2D) two->Unlock2D(); else buffer->Unlock();

    ComPtr<IWICImagingFactory> f;
    if (ErrorInfo e = wicFactory(f)) return e;
    ComPtr<IWICBitmap> bitmap;
    ComPtr<IWICBitmapClipper> clip;
    ComPtr<IWICBitmapFlipRotator> turn;
    hr = f->CreateBitmapFromMemory(s.w, s.h, GUID_WICPixelFormat32bppBGR, s.w * 4, UINT(packed.size()), packed.data(), &bitmap);
    WICRect crop = {INT(s.aperture.OffsetX.value), INT(s.aperture.OffsetY.value), INT(s.aperture.Area.cx), INT(s.aperture.Area.cy)};
    if (SUCCEEDED(hr)) hr = f->CreateBitmapClipper(&clip);
    if (SUCCEEDED(hr)) hr = clip->Initialize(bitmap.Get(), &crop);
    if (SUCCEEDED(hr)) hr = f->CreateBitmapFlipRotator(&turn);
    // MF_MT_VIDEO_ROTATION counts counterclockwise degrees that the content was turned; turning clockwise by it makes it upright.
    if (SUCCEEDED(hr)) hr = turn->Initialize(clip.Get(), s.rotation == 90 ? WICBitmapTransformRotate90 : s.rotation == 180 ? WICBitmapTransformRotate180 : s.rotation == 270 ? WICBitmapTransformRotate270 : WICBitmapTransformRotate0);
    if (FAILED(hr)) return fromHResult(hr, "frame", kCaptureFailed);
    return scaleBitmap(f.Get(), turn.Get(), w, h, out);  // also applies the pixel aspect ratio, since w x h is the display shape
}

ErrorInfo WinReader::frame(const FrameRequest& q, const Cancel& cancel, Image& out) {
    if (videoStream == DWORD(-1)) return {kCaptureFailed, "frame"};
    if (hdr) return {kUnsupported, "frame"};  // no verified tone mapping: an error instead of washed-out colors
    ErrorInfo e;
    inMta([&] {
        Opened o;
        e = openReader(source, cancel, videoStream, true, o);
        if (e) return;
        ComPtr<IMFMediaType> want;
        HRESULT hr = mediaApi().CreateMediaType(&want);
        if (SUCCEEDED(hr)) hr = want->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video);
        if (SUCCEEDED(hr)) hr = want->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_RGB32);
        if (SUCCEEDED(hr)) hr = o.reader->SetCurrentMediaType(videoStream, nullptr, want.Get());
        if (FAILED(hr)) { e = fromHResult(hr, "frame"); return; }
        keepFrameTimes(o.reader.Get(), videoStream);
        Shape shape;
        e = shapeOf(o.reader.Get(), videoStream, shape);
        if (e) return;
        hr = seekTo(o.reader.Get(), q.time + origin, length);
        // Keep the last sample that starts at or before the time. Durations are not trusted: the next sample decides.
        ComPtr<IMFSample> shown;
        LONGLONG shownAt = 0;
        const LONGLONG target = ticks(q.time + origin) + 10;  // one microsecond for rounding
        while (SUCCEEDED(hr)) {
            if (cancel->cancelled()) { e = {kCancelled, "frame"}; return; }
            DWORD flags = 0;
            LONGLONG at = 0;
            ComPtr<IMFSample> sample;
            hr = o.reader->ReadSample(videoStream, 0, nullptr, &flags, &at, &sample);
            if (FAILED(hr) || (flags & MF_SOURCE_READERF_ERROR)) break;
            if ((flags & MF_SOURCE_READERF_CURRENTMEDIATYPECHANGED) && !shown) { e = shapeOf(o.reader.Get(), videoStream, shape); if (e) return; }
            if (sample) {
                if (at > target) break;
                shown = sample;
                shownAt = at;
            }
            if (flags & MF_SOURCE_READERF_ENDOFSTREAM) break;
        }
        if (cancel->cancelled()) { e = {kCancelled, "frame"}; return; }
        if (!shown) { e = FAILED(hr) ? fromHResult(hr, "frame") : ErrorInfo(kCaptureFailed, "frame"); return; }
        e = copySample(shown.Get(), shape, q.width, q.height, out);
        out.time = std::max(0.0, seconds(shownAt) - origin);
    });
    return e;
}

// Reads compressed samples only, so nothing is decoded. They arrive in decoding order and are sorted here.
ErrorInfo WinReader::sampleTime(double from, int32_t steps, const Cancel& cancel, double& out) {
    if (videoStream == DWORD(-1)) return {kUnsupported, "step"};
    ErrorInfo e;
    inMta([&] {
        constexpr int kReorder = 32;         // no supported codec delays output by more pictures
        constexpr size_t kMost = 200000;
        const LONGLONG target = ticks(from + origin) + 10;
        for (double back = 2;; back *= 4) {
            Opened o;
            e = openReader(source, cancel, videoStream, false, o);
            if (e) return;
            double start = std::max(0.0, from + origin - (steps < 0 ? back : 0));
            HRESULT hr = seekTo(o.reader.Get(), start, length);
            std::vector<LONGLONG> times;
            int beyond = 0;
            bool end = false;
            while (SUCCEEDED(hr) && times.size() < kMost && beyond < std::max(steps, 0) + kReorder) {
                if (cancel->cancelled()) { e = {kCancelled, "step"}; return; }
                DWORD flags = 0;
                LONGLONG at = 0;
                ComPtr<IMFSample> sample;
                hr = o.reader->ReadSample(videoStream, 0, nullptr, &flags, &at, &sample);
                if (FAILED(hr)) break;
                if (sample) { times.push_back(at); if (at > target) ++beyond; }
                if (flags & (MF_SOURCE_READERF_ENDOFSTREAM | MF_SOURCE_READERF_ERROR)) { end = true; break; }
            }
            if (cancel->cancelled()) { e = {kCancelled, "step"}; return; }
            if (FAILED(hr)) { e = fromHResult(hr, "step"); return; }
            if (times.size() >= kMost && !end) { e = {kResourceLimit, "step"}; return; }
            std::sort(times.begin(), times.end());
            times.erase(std::unique(times.begin(), times.end()), times.end());
            ptrdiff_t index = std::upper_bound(times.begin(), times.end(), target) - times.begin() - 1;
            if ((index < 0 || index + steps < 0) && start > 0) continue;  // an earlier key frame is needed
            if (index < 0) { e = {kCaptureFailed, "step"}; return; }
            index += steps;
            if (index < 0 || index >= ptrdiff_t(times.size())) { e = {kOutOfRange, "step"}; return; }
            out = std::max(0.0, seconds(times[size_t(index)]) - origin);
            return;
        }
    });
    return e;
}

// --- Inspection -------------------------------------------------------------------------------------

static std::string codecOf(const GUID& g) {
    static const struct { const GUID* id; const char* name; } names[] = {
        {&MFVideoFormat_H264, "h264"}, {&MFVideoFormat_H264_ES, "h264"}, {&MFVideoFormat_HEVC, "hevc"}, {&MFVideoFormat_HEVC_ES, "hevc"}, {&MFVideoFormat_AV1, "av1"},
        {&MFVideoFormat_VP90, "vp9"}, {&MFVideoFormat_VP80, "vp8"}, {&MFVideoFormat_MP4V, "mpeg4"}, {&MFVideoFormat_MJPG, "mjpeg"}, {&MFVideoFormat_WMV3, "wmv3"},
        {&MFVideoFormat_WVC1, "vc1"}, {&MFVideoFormat_MPEG2, "mpeg2"}, {&MFAudioFormat_AAC, "aac"}, {&MFAudioFormat_MP3, "mp3"}, {&MFAudioFormat_PCM, "pcm"}, {&MFAudioFormat_Float, "pcm"},
        {&MFAudioFormat_ALAC, "alac"}, {&MFAudioFormat_FLAC, "flac"}, {&MFAudioFormat_Opus, "opus"}, {&MFAudioFormat_Dolby_AC3, "ac3"}, {&MFAudioFormat_Dolby_DDPlus, "eac3"},
        {&MFAudioFormat_WMAudioV8, "wma"}, {&MFAudioFormat_WMAudioV9, "wma"}, {&MFAudioFormat_WMAudio_Lossless, "wma"}, {&MFAudioFormat_MPEG, "mp2"}};
    for (auto& n : names) if (*n.id == g) return n.name;
    std::string s;  // most subtypes carry a four-character code in the first field
    for (int i = 0; i < 4; ++i) { char c = char(g.Data1 >> (8 * i)); if (c > 32 && c < 127) s += char(std::tolower(static_cast<unsigned char>(c))); }
    return s;
}

static std::string textOf(IPropertyStore* store, const PROPERTYKEY& key) {
    PROPVARIANT v;
    PropVariantInit(&v);
    std::string s;
    if (store && SUCCEEDED(store->GetValue(key, &v)) && v.vt != VT_EMPTY) {
        if (v.vt == VT_LPWSTR) s = narrow(v.pwszVal);
        else if (v.vt == (VT_VECTOR | VT_LPWSTR)) for (ULONG i = 0; i < v.calpwstr.cElems; ++i) s += (i ? "; " : "") + narrow(v.calpwstr.pElems[i]);
        else if (v.vt == VT_UI4) s = std::to_string(v.ulVal);
        else if (v.vt == VT_I4) s = std::to_string(v.lVal);
        else if (v.vt == VT_BSTR) s = narrow(v.bstrVal);
        else if (v.vt == VT_FILETIME) {
            SYSTEMTIME t;
            char b[32];
            if (FileTimeToSystemTime(&v.filetime, &t)) { std::snprintf(b, sizeof b, "%04u-%02u-%02uT%02u:%02u:%02uZ", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond); s = b; }
        }
    }
    PropVariantClear(&v);
    return s;
}

static std::vector<uint8_t> trimToPicture(std::vector<uint8_t> b) {
    static const uint8_t png[] = {0x89, 'P', 'N', 'G'}, jpeg[] = {0xFF, 0xD8, 0xFF};
    auto end = b.begin() + ptrdiff_t(std::min<size_t>(b.size(), 64));
    auto at = std::min(std::search(b.begin(), end, std::begin(png), std::end(png)), std::search(b.begin(), end, std::begin(jpeg), std::end(jpeg)));
    if (at == end) return {};
    b.erase(b.begin(), at);
    return b;
}

// Local files: the shell's property handler. Otherwise the media source's own store, but never for MP4 and its relatives: there
// MFGetService waits forever once the process has used the shell's MP4 handler, which any file dialog of the host does.
static void readTags(const SourceDesc& d, IMFMediaSource* media, Media& m) {
    ComPtr<IPropertyStore> p;
    if (d.remote || FAILED(SHGetPropertyStoreFromParsingName(wide(d.path).c_str(), nullptr, GPS_DEFAULT, IID_PPV_ARGS(&p))))
        if (m.info.container == "mp4" || m.info.container == "mov" || m.info.container == "m4a" || FAILED(mediaApi().GetService(media, MF_PROPERTY_HANDLER_SERVICE, IID_PPV_ARGS(&p)))) return;
    Tags& t = m.tags;
    std::string track, disc;
    const struct { const PROPERTYKEY* key; const char* name; std::string* to; } fields[] = {
        {&PKEY_Title, "System.Title", &t.title}, {&PKEY_Music_Artist, "System.Music.Artist", &t.artist}, {&PKEY_Music_AlbumTitle, "System.Music.AlbumTitle", &t.album},
        {&PKEY_Music_AlbumArtist, "System.Music.AlbumArtist", &t.albumArtist}, {&PKEY_Music_Composer, "System.Music.Composer", &t.composer}, {&PKEY_Music_Genre, "System.Music.Genre", &t.genre},
        {&PKEY_Music_TrackNumber, "System.Music.TrackNumber", &track}, {&PKEY_Music_PartOfSet, "System.Music.PartOfSet", &disc}, {&PKEY_Media_DateReleased, "System.Media.DateReleased", &t.date},
        {&PKEY_Comment, "System.Comment", &t.comment}, {&PKEY_Copyright, "System.Copyright", &t.copyright}, {&PKEY_Media_EncodedBy, "System.Media.EncodedBy", &t.encoder},
        {&PKEY_Media_DateEncoded, "System.Media.DateEncoded", &t.creationDate}, {&PKEY_ApplicationName, "System.ApplicationName", &t.software}};
    for (auto& f : fields) {
        *f.to = textOf(p.Get(), *f.key);
        if (!f.to->empty()) t.raw.push_back({f.name, *f.to, "windows.property", ""});
    }
    auto orElse = [&](std::string& to, const PROPERTYKEY& key, const char* name) {
        if (to.empty() && !(to = textOf(p.Get(), key)).empty()) t.raw.push_back({name, to, "windows.property", ""});
    };
    orElse(t.date, PKEY_Media_Year, "System.Media.Year");
    orElse(t.encoder, PKEY_Media_EncodingSettings, "System.Media.EncodingSettings");
    t.track = positiveNumerator(track);
    t.disc = positiveNumerator(disc);

    // The embedded cover is published as a thumbnail stream. For a video without one the shell makes a bitmap of some frame:
    // that is not artwork, so only the formats that files embed are accepted. ID3 covers can be preceded by a stray byte.
    PROPVARIANT v;
    PropVariantInit(&v);
    if (SUCCEEDED(p->GetValue(PKEY_ThumbnailStream, &v)) && v.vt == VT_STREAM && v.pStream) {
        STATSTG st = {};
        if (SUCCEEDED(v.pStream->Stat(&st, STATFLAG_NONAME)) && st.cbSize.QuadPart > 0) {
            if (st.cbSize.QuadPart > ULONGLONG(kMaxArtworkBytes)) m.artworkError = kResourceLimit;
            else {
                std::vector<uint8_t> bytes(size_t(st.cbSize.QuadPart));
                ULONG got = 0;
                LARGE_INTEGER zero = {};
                v.pStream->Seek(zero, STREAM_SEEK_SET, nullptr);
                if (SUCCEEDED(v.pStream->Read(bytes.data(), ULONG(bytes.size()), &got)) && got == bytes.size()) m.artwork = trimToPicture(std::move(bytes));
            }
        }
    }
    PropVariantClear(&v);
}

static std::string containerOf(IMFPresentationDescriptor* pd, const SourceDesc& d) {
    static const std::map<std::string, std::string> names = {{"video/mp4", "mp4"}, {"audio/mp4", "m4a"}, {"audio/mpeg", "mp3"}, {"audio/mp3", "mp3"}, {"audio/wav", "wav"}, {"audio/x-wav", "wav"},
        {"video/x-ms-wmv", "asf"}, {"audio/x-ms-wma", "asf"}, {"video/x-ms-asf", "asf"}, {"video/avi", "avi"}, {"video/x-msvideo", "avi"}, {"video/x-matroska", "mkv"}, {"video/webm", "webm"},
        {"audio/aac", "adts"}, {"audio/vnd.dlna.adts", "adts"}, {"audio/flac", "flac"}, {"audio/x-flac", "flac"}, {"video/mpeg", "mpeg"}, {"video/vnd.dlna.mpeg-tts", "mpegts"}, {"video/quicktime", "mov"}};
    wchar_t* mime = nullptr;
    UINT32 n = 0;
    std::string s;
    if (SUCCEEDED(pd->GetAllocatedString(MF_PD_MIME_TYPE, &mime, &n))) s = narrow(mime, int(n));
    CoTaskMemFree(mime);
    auto it = names.find(s);
    if (it != names.end()) return it->second;
    (void)d;
    return "";  // unknown rather than guessed from the extension
}

ErrorInfo openWinReader(const SourceDesc& d, const Cancel& cancel, std::shared_ptr<IReader>& out, Media& m) {
    if (!d.remote) {
        DWORD a = GetFileAttributesW(wide(d.path).c_str());
        if (a == INVALID_FILE_ATTRIBUTES) return fromHResult(HRESULT_FROM_WIN32(GetLastError()), "open", kIO);
        if (a & FILE_ATTRIBUTE_DIRECTORY) return {kIO, "open"};
    }
    std::shared_ptr<Source> source;
    if (ErrorInfo e = openSource(d, cancel, source)) return e;
    if (cancel->cancelled()) return {kCancelled, "open"};
    ComPtr<IMFPresentationDescriptor> pd;
    HRESULT hr = source->media->CreatePresentationDescriptor(&pd);
    DWORD count = 0, traits = 0;
    if (SUCCEEDED(hr)) hr = pd->GetStreamDescriptorCount(&count);
    if (FAILED(hr)) return fromHResult(hr, "open");
    auto r = std::make_shared<WinReader>();
    r->source = d;
    MediaInfo& i = m.info;
    i.container = containerOf(pd.Get(), d);
    UINT64 duration = 0;
    i.duration = SUCCEEDED(pd->GetUINT64(MF_PD_DURATION, &duration)) && duration ? seconds(LONGLONG(duration)) : -1;
    r->length = i.duration;
    i.live = d.remote && i.duration < 0;
    source->media->GetCharacteristics(&traits);
    i.seekable = (traits & MFMEDIASOURCE_CAN_SEEK) && i.duration >= 0;
    HRESULT decoding = E_FAIL;  // of the first picture, or of the first sound when there is none
    bool decoder = false;
    DWORD firstAudio = 0;
    // Whether a stream can be decoded: decode its first sample. Accepting the type proves only that a decoder exists, not
    // that it knows this profile. A remote stream is not decoded for this; its first samples are only read.
    auto tryFirst = [&](DWORD n, const GUID& major, const GUID& wanted) {
        Opened o;
        ComPtr<IMFMediaType> w;
        if (openReader(d, cancel, n, !d.remote && major == MFMediaType_Video, o)) return;
        if (!d.remote) {
            decoding = mediaApi().CreateMediaType(&w);
            if (SUCCEEDED(decoding)) decoding = w->SetGUID(MF_MT_MAJOR_TYPE, major);
            if (SUCCEEDED(decoding)) decoding = w->SetGUID(MF_MT_SUBTYPE, wanted);
            if (SUCCEEDED(decoding)) decoding = o.reader->SetCurrentMediaType(n, nullptr, w.Get());
            if (FAILED(decoding)) return;
        }
        decoder = true;
        double first = -1;
        for (int k = 0; k < (d.remote ? 4 : 1);) {  // undecoded samples can precede the first picture in order
            DWORD flags = 0;
            LONGLONG at = 0;
            ComPtr<IMFSample> sample;
            decoding = o.reader->ReadSample(n, 0, nullptr, &flags, &at, &sample);
            if (FAILED(decoding) || (flags & (MF_SOURCE_READERF_ENDOFSTREAM | MF_SOURCE_READERF_ERROR))) break;
            if (sample) { ++k; first = first < 0 ? seconds(at) : std::min(first, seconds(at)); }
        }
        if (first >= 0 && major == MFMediaType_Video && (i.container == "mp4" || i.container == "mov")) r->origin = first;
    };
    for (DWORD n = 0; n < count; ++n) {
        BOOL selected = FALSE;
        ComPtr<IMFStreamDescriptor> sd;
        ComPtr<IMFMediaTypeHandler> handler;
        ComPtr<IMFMediaType> type;
        GUID major = GUID_NULL, sub = GUID_NULL;
        if (FAILED(pd->GetStreamDescriptorByIndex(n, &selected, &sd)) || FAILED(sd->GetMediaTypeHandler(&handler)) || FAILED(handler->GetMajorType(&major))) continue;
        if (FAILED(handler->GetCurrentMediaType(&type)) && FAILED(handler->GetMediaTypeByIndex(0, &type))) continue;
        type->GetGUID(MF_MT_SUBTYPE, &sub);
        Track t;
        t.id = int32_t(n) + 1;
        t.codec = codecOf(sub);
        t.isDefault = t.isEnabled = selected != FALSE;
        wchar_t* text = nullptr;
        UINT32 length = 0;
        if (SUCCEEDED(sd->GetAllocatedString(MF_SD_LANGUAGE, &text, &length))) t.language = narrow(text, int(length));
        CoTaskMemFree(text);
        text = nullptr;
        if (SUCCEEDED(sd->GetAllocatedString(MF_SD_STREAM_NAME, &text, &length))) t.title = narrow(text, int(length));
        CoTaskMemFree(text);
        if (t.language == "und") t.language.clear();
        UINT32 rate = MFGetAttributeUINT32(type.Get(), MF_MT_AVG_BITRATE, 0);
        if (major == MFMediaType_Video) {
            UINT32 w = 0, h = 0, pn = 1, pd_ = 1, fn = 0, fd = 1;
            MFGetAttributeSize(type.Get(), MF_MT_FRAME_SIZE, &w, &h);
            MFVideoArea area = {};
            if (SUCCEEDED(type->GetBlob(MF_MT_MINIMUM_DISPLAY_APERTURE, reinterpret_cast<UINT8*>(&area), sizeof area, nullptr)) && area.Area.cx > 0 && area.Area.cy > 0) { w = UINT32(area.Area.cx); h = UINT32(area.Area.cy); }
            if (FAILED(MFGetAttributeRatio(type.Get(), MF_MT_PIXEL_ASPECT_RATIO, &pn, &pd_)) || !pn || !pd_) pn = pd_ = 1;
            t.type = TrackType::Video;
            t.width = int32_t(w);
            t.height = int32_t(h);
            if (!i.hasVideo) {
                i.hasVideo = true;
                r->videoStream = n;
                i.videoCodec = t.codec;
                i.encodedWidth = r->encodedW = t.width;
                i.encodedHeight = r->encodedH = t.height;
                i.rotation = r->rotation = int32_t(MFGetAttributeUINT32(type.Get(), MF_MT_VIDEO_ROTATION, 0) % 360);
                SizeI shown = {int32_t(std::lround(double(w) * pn / pd_)), int32_t(h)};
                if (i.rotation % 180) std::swap(shown.w, shown.h);
                r->natural = shown;
                i.width = shown.w;
                i.height = shown.h;
                if (SUCCEEDED(MFGetAttributeRatio(type.Get(), MF_MT_FRAME_RATE, &fn, &fd)) && fd) i.frameRate = r->frameRate = double(fn) / fd;
                switch (MFGetAttributeUINT32(type.Get(), MF_MT_VIDEO_PRIMARIES, 0)) {
                    case MFVideoPrimaries_BT709: i.colorPrimaries = "bt709"; break;
                    case MFVideoPrimaries_BT2020: i.colorPrimaries = "bt2020"; break;
                    case MFVideoPrimaries_DCI_P3: i.colorPrimaries = "p3-d65"; break;
                    case MFVideoPrimaries_SMPTE170M: case MFVideoPrimaries_SMPTE_C: i.colorPrimaries = "smpte-c"; break;
                    case MFVideoPrimaries_BT470_2_SysBG: i.colorPrimaries = "bt470bg"; break;
                    default: break;
                }
                switch (MFGetAttributeUINT32(type.Get(), MF_MT_TRANSFER_FUNCTION, 0)) {
                    case MFVideoTransFunc_709: i.transferFunction = "bt709"; break;
                    case MFVideoTransFunc_sRGB: i.transferFunction = "srgb"; break;
                    case MFVideoTransFunc_2084: i.transferFunction = "pq"; i.hdr = "pq"; break;
                    case MFVideoTransFunc_HLG: i.transferFunction = "hlg"; i.hdr = "hlg"; break;
                    default: break;
                }
                r->hdr = !i.hdr.empty();
                tryFirst(n, major, MFVideoFormat_RGB32);
            }
        } else if (major == MFMediaType_Audio) {
            t.type = TrackType::Audio;
            t.channels = int32_t(MFGetAttributeUINT32(type.Get(), MF_MT_AUDIO_NUM_CHANNELS, 0));
            t.sampleRate = MFGetAttributeUINT32(type.Get(), MF_MT_AUDIO_SAMPLES_PER_SECOND, 0);
            t.switchable = true;
            if (!rate) rate = MFGetAttributeUINT32(type.Get(), MF_MT_AUDIO_AVG_BYTES_PER_SECOND, 0) * 8;
            r->audioStreams[t.id] = n;
            if (!i.hasAudio) { i.hasAudio = true; i.audioCodec = t.codec; firstAudio = n; }
        } else {
            continue;  // subtitles and data streams are not presented by the media engine
        }
        i.bitRate += rate;
        m.tracks.push_back(std::move(t));
    }
    if (!i.hasVideo && i.hasAudio) tryFirst(firstAudio, MFMediaType_Audio, MFAudioFormat_PCM);
    if (cancel->cancelled()) return {kCancelled, "open"};
    if (!i.hasVideo && !i.hasAudio) return {kUnsupportedCodec, "open"};
    if (FAILED(decoding) && !d.remote) {
        if (decoder) return fromHResult(decoding, "open", kUnsupportedCodec);  // for example a profile that the decoder refuses
        // These three decoders come from the Microsoft Store; anything else has no known remedy.
        bool store = i.videoCodec == "hevc" || i.videoCodec == "av1" || i.videoCodec == "vp9";
        ErrorInfo e = fromHResult(decoding, "open", kUnsupportedCodec);
        e.code = i.hasVideo && store ? kCodecMissing : kUnsupportedCodec;
        return e;
    }
    m.chaptersKnown = false;  // Media Foundation does not expose chapters
    m.canReverse = m.canFastReverse = m.canSlowReverse = m.canFast = m.canSlow = false;  // the player answers these
    readTags(d, source->media.Get(), m);
    out = std::move(r);
    return {};
}

}  // namespace vid
