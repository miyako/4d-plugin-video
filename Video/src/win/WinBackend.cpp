#include <initguid.h>  // this file holds the GUIDs that the import libraries do not

#include "Win.h"

#include <nserror.h>
#include <combaseapi.h>
#include <objbase.h>

#include <cstdio>

namespace vid {

std::wstring wide(const std::string& s) {
    int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), int(s.size()), nullptr, 0);
    std::wstring w(size_t(n), L'\0');
    if (n) MultiByteToWideChar(CP_UTF8, 0, s.data(), int(s.size()), w.data(), n);
    return w;
}

std::string narrow(const wchar_t* t, int length) {
    if (!t) return "";
    if (length < 0) length = int(wcslen(t));
    int n = WideCharToMultiByte(CP_UTF8, 0, t, length, nullptr, 0, nullptr, nullptr);
    std::string s(size_t(n), '\0');
    if (n) WideCharToMultiByte(CP_UTF8, 0, t, length, s.data(), n, nullptr, nullptr);
    return s;
}

ErrorInfo fromHResult(HRESULT hr, const char* operation, int32_t fallback) {
    ErrorInfo e(fallback, operation);
    char text[16];
    std::snprintf(text, sizeof text, "0x%08lX", static_cast<unsigned long>(hr));
    e.nativeDomain = "HRESULT";
    e.nativeCode = text;
    switch (hr) {
        case HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND): case HRESULT_FROM_WIN32(ERROR_PATH_NOT_FOUND): case HRESULT_FROM_WIN32(ERROR_INVALID_NAME): case NS_E_FILE_NOT_FOUND: e.code = kFileNotFound; break;
        case E_ACCESSDENIED: case HRESULT_FROM_WIN32(ERROR_SHARING_VIOLATION): case HRESULT_FROM_WIN32(ERROR_BAD_NETPATH): case HRESULT_FROM_WIN32(ERROR_BAD_NET_NAME):
        case NS_E_SERVER_NOT_FOUND: case NS_E_REFUSED_BY_SERVER: case MF_E_NET_NOCONNECTION: case MF_E_NET_READ: case MF_E_NET_RESOURCE_GONE: case MF_E_NET_SERVER_ACCESSDENIED: case MF_E_NET_SERVER_UNAVAILABLE: e.code = kIO; break;
        case MF_E_NET_TIMEOUT: e.code = kTimeout; break;
        case MF_E_UNSUPPORTED_BYTESTREAM_TYPE: case MF_E_UNSUPPORTED_SCHEME: case MF_E_INVALID_FILE_FORMAT: e.code = kUnsupportedContainer; break;
        case MF_E_TOPO_CODEC_NOT_FOUND: case MF_E_INVALIDMEDIATYPE: case MF_E_UNSUPPORTED_FORMAT: e.code = kUnsupportedCodec; break;
        case E_OUTOFMEMORY: e.code = kResourceLimit; break;
        case E_ABORT: case MF_E_OPERATION_CANCELLED: case MF_E_SHUTDOWN: e.code = kCancelled; break;
        default: break;
    }
    return e;
}

const MediaApi& mediaApi() {
    static const MediaApi api = [] {
        MediaApi a;
        auto library = [&](const wchar_t* name) {
            HMODULE m = LoadLibraryExW(name, nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
            if (!m && SUCCEEDED(a.error)) a.error = HRESULT_FROM_WIN32(GetLastError());
            return m;  // kept for the life of the process: OS callbacks can still be running in it
        };
        auto get = [&](HMODULE m, const char* name, auto& f) {
            f = m ? reinterpret_cast<std::remove_reference_t<decltype(f)>>(reinterpret_cast<void*>(GetProcAddress(m, name))) : nullptr;
            if (!f && SUCCEEDED(a.error)) a.error = HRESULT_FROM_WIN32(ERROR_PROC_NOT_FOUND);
        };
        HMODULE plat = library(L"mfplat.dll"), mf = library(L"mf.dll"), rw = library(L"mfreadwrite.dll"), d3d = library(L"d3d11.dll"), d2d = library(L"d2d1.dll");
        get(plat, "MFStartup", a.Startup);
        get(plat, "MFShutdown", a.Shutdown);
        get(plat, "MFCreateAttributes", a.CreateAttributes);
        get(plat, "MFCreateMediaType", a.CreateMediaType);
        get(plat, "MFCreateSourceResolver", a.CreateSourceResolver);
        get(plat, "MFCreateFile", a.CreateFile_);
        get(plat, "MFCreateDXGIDeviceManager", a.CreateDXGIDeviceManager);
        get(plat, "MFTEnumEx", a.EnumTransforms);
        get(plat, "MFCreatePresentationDescriptor", a.CreatePresentationDescriptor);
        get(plat, "MFCreateAsyncResult", a.CreateAsyncResult);
        get(plat, "MFInvokeCallback", a.InvokeCallback);
        get(rw, "MFCreateSourceReaderFromMediaSource", a.CreateSourceReader);
        get(d3d, "D3D11CreateDevice", a.CreateDevice);
        get(d2d, "D2D1CreateFactory", a.CreateD2DFactory);
        get(mf, "MFGetService", a.GetService);
        a.ok = SUCCEEDED(a.error);
        return a;
    }();
    return api;
}

// Shared by the owner thread and releaseLater; nothing waits here while no owner runs.
static std::mutex gLateMutex;
static std::condition_variable gLateWake;
static std::vector<ComPtr<IUnknown>> gLate;
static bool gLateOpen = false;

void releaseLater(ComPtr<IUnknown> object) {
    {
        std::lock_guard<std::mutex> l(gLateMutex);
        if (gLateOpen && gLate.size() < 4) { gLate.push_back(std::move(object)); gLateWake.notify_all(); return; }
    }
    object.Reset();  // too many wait already: the caller pays, so that decoders do not pile up
}

std::atomic<int> gFaults{0};

bool hasSoundDevice() {
    if (gFaults & kFaultNoSound) return false;
    ComPtr<IMMDeviceEnumerator> all;
    ComPtr<IMMDeviceCollection> active;
    UINT n = 0;
    HRESULT hr = CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&all));
    if (SUCCEEDED(hr)) hr = all->EnumAudioEndpoints(eRender, DEVICE_STATE_ACTIVE, &active);
    if (SUCCEEDED(hr)) hr = active->GetCount(&n);
    return SUCCEEDED(hr) && n > 0;  // it also fails when the audio service does not run
}

void inMta(const std::function<void()>& fn) {
    APTTYPE type;
    APTTYPEQUALIFIER qualifier;
    if (SUCCEEDED(CoGetApartmentType(&type, &qualifier)) && type == APTTYPE_MTA) { fn(); return; }
    std::thread([&] {
        HRESULT hr = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
        fn();
        if (SUCCEEDED(hr)) CoUninitialize();
    }).join();
}

ErrorInfo wicFactory(ComPtr<IWICImagingFactory>& f) {
    HRESULT hr = CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&f));
    return FAILED(hr) ? fromHResult(hr, "capture", kCaptureFailed) : ErrorInfo();
}

ErrorInfo scaleBitmap(IWICImagingFactory* f, IWICBitmapSource* source, int32_t w, int32_t h, Image& out) {
    UINT sw = 0, sh = 0;
    HRESULT hr = source->GetSize(&sw, &sh);
    ComPtr<IWICBitmapSource> s = source;
    ComPtr<IWICBitmapScaler> scaler;
    ComPtr<IWICFormatConverter> converter;
    if (SUCCEEDED(hr) && (sw != UINT(w) || sh != UINT(h))) {
        hr = f->CreateBitmapScaler(&scaler);
        if (SUCCEEDED(hr)) hr = scaler->Initialize(source, UINT(w), UINT(h), WICBitmapInterpolationModeFant);
        s = scaler;
    }
    if (SUCCEEDED(hr)) hr = f->CreateFormatConverter(&converter);
    if (SUCCEEDED(hr)) hr = converter->Initialize(s.Get(), GUID_WICPixelFormat32bppBGR, WICBitmapDitherTypeNone, nullptr, 0, WICBitmapPaletteTypeCustom);
    if (FAILED(hr)) return fromHResult(hr, "capture", kCaptureFailed);
    out.width = w;
    out.height = h;
    out.stride = size_t(w) * 4;
    out.pixels.resize(out.stride * size_t(h));
    hr = converter->CopyPixels(nullptr, UINT(out.stride), UINT(out.pixels.size()), out.pixels.data());
    if (FAILED(hr)) return fromHResult(hr, "capture", kCaptureFailed);
    for (size_t i = 3; i < out.pixels.size(); i += 4) out.pixels[i] = 255;
    return {};
}

static ErrorInfo encodeWic(const Image& image, bool jpeg, std::vector<uint8_t>& out) {
    ComPtr<IWICImagingFactory> f;
    if (ErrorInfo e = wicFactory(f)) return e;
    ComPtr<IWICBitmap> bitmap;
    ComPtr<IStream> stream;
    ComPtr<IWICBitmapEncoder> encoder;
    ComPtr<IWICBitmapFrameEncode> frame;
    ComPtr<IPropertyBag2> options;
    HRESULT hr = f->CreateBitmapFromMemory(UINT(image.width), UINT(image.height), GUID_WICPixelFormat32bppBGR, UINT(image.stride), UINT(image.pixels.size()),
                                           const_cast<BYTE*>(image.pixels.data()), &bitmap);
    if (SUCCEEDED(hr)) hr = CreateStreamOnHGlobal(nullptr, TRUE, &stream);
    if (SUCCEEDED(hr)) hr = f->CreateEncoder(jpeg ? GUID_ContainerFormatJpeg : GUID_ContainerFormatPng, nullptr, &encoder);
    if (SUCCEEDED(hr)) hr = encoder->Initialize(stream.Get(), WICBitmapEncoderNoCache);
    if (SUCCEEDED(hr)) hr = encoder->CreateNewFrame(&frame, &options);
    if (SUCCEEDED(hr) && jpeg) {
        PROPBAG2 name = {};
        name.pstrName = const_cast<LPOLESTR>(L"ImageQuality");
        VARIANT v;
        VariantInit(&v);
        v.vt = VT_R4;
        v.fltVal = 0.9f;
        hr = options->Write(1, &name, &v);
    }
    if (SUCCEEDED(hr)) hr = frame->Initialize(options.Get());
    if (SUCCEEDED(hr)) hr = frame->SetSize(UINT(image.width), UINT(image.height));
    WICPixelFormatGUID format = GUID_WICPixelFormat24bppBGR;
    if (SUCCEEDED(hr)) hr = frame->SetPixelFormat(&format);
    if (SUCCEEDED(hr)) hr = frame->WriteSource(bitmap.Get(), nullptr);  // converts
    if (SUCCEEDED(hr)) hr = frame->Commit();
    if (SUCCEEDED(hr)) hr = encoder->Commit();
    STATSTG st = {};
    if (SUCCEEDED(hr)) hr = stream->Stat(&st, STATFLAG_NONAME);
    HGLOBAL memory = nullptr;
    if (SUCCEEDED(hr)) hr = GetHGlobalFromStream(stream.Get(), &memory);
    if (FAILED(hr)) return fromHResult(hr, "encode", kCaptureFailed);
    auto* bytes = static_cast<const uint8_t*>(GlobalLock(memory));
    if (!bytes) return {kCaptureFailed, "encode"};
    out.assign(bytes, bytes + size_t(st.cbSize.QuadPart));
    GlobalUnlock(memory);
    return {};
}

static ErrorInfo decodeWic(const std::vector<uint8_t>& bytes, int32_t w, int32_t h, Image& out) {
    ComPtr<IWICImagingFactory> f;
    if (ErrorInfo e = wicFactory(f)) return e;
    ComPtr<IWICStream> stream;
    ComPtr<IWICBitmapDecoder> decoder;
    ComPtr<IWICBitmapFrameDecode> frame;
    HRESULT hr = f->CreateStream(&stream);
    if (SUCCEEDED(hr)) hr = stream->InitializeFromMemory(const_cast<BYTE*>(bytes.data()), DWORD(bytes.size()));
    if (SUCCEEDED(hr)) hr = f->CreateDecoderFromStream(stream.Get(), nullptr, WICDecodeMetadataCacheOnDemand, &decoder);
    if (SUCCEEDED(hr)) hr = decoder->GetFrame(0, &frame);
    UINT iw = 0, ih = 0;
    if (SUCCEEDED(hr)) hr = frame->GetSize(&iw, &ih);
    if (FAILED(hr)) return fromHResult(hr, "artwork", kCaptureFailed);
    if (!iw || !ih || iw > UINT(kMaxAxis) || ih > UINT(kMaxAxis)) return {kResourceLimit, "artwork"};
    SizeI size;
    if (int32_t code = stillSize({int32_t(iw), int32_t(ih)}, w, h, size)) return {code, "artwork"};
    return scaleBitmap(f.Get(), frame.Get(), size.w, size.h, out);
}

// One spelling for every API: backslashes, no "..", and the long form beyond MAX_PATH, which 4D's manifest does not enable.
static std::string fullPath(const std::string& path) {
    std::wstring in = wide(path), out(32768, L'\0');
    if (in.compare(0, 4, L"\\\\?\\") == 0) return path;
    DWORD n = GetFullPathNameW(in.c_str(), DWORD(out.size()), out.data(), nullptr);
    if (!n || n >= out.size()) return path;
    out.resize(n);
    if (n >= MAX_PATH - 12) out = out.compare(0, 2, L"\\\\") == 0 ? L"\\\\?\\UNC\\" + out.substr(2) : L"\\\\?\\" + out;
    return narrow(out.c_str(), int(out.size()));
}

static ErrorInfo destinationError() {  // whatever the reason, a destination that cannot be written is kIO
    ErrorInfo e = fromHResult(HRESULT_FROM_WIN32(GetLastError()), "capture", kIO);
    e.code = kIO;
    return e;
}

static HANDLE openForIdentity(const std::string& path) {
    return CreateFileW(wide(fullPath(path)).c_str(), FILE_READ_ATTRIBUTES, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, nullptr);
}

class WinBackend : public IBackend {
public:
    explicit WinBackend(OnWindowThread run) : run_(std::move(run)) {
        // This thread owns COM and Media Foundation for the life of the plug-in; 4D's threads are never initialized by it.
        owner_ = std::thread([this] {
            HRESULT com = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
            const MediaApi& api = mediaApi();
            HRESULT mf = api.ok ? api.Startup(MF_VERSION, MFSTARTUP_FULL) : api.error;
            {
                std::lock_guard<std::mutex> l(m_);
                started_ = mf;
                ready_ = true;
                cv_.notify_all();
            }
            for (std::unique_lock<std::mutex> l(gLateMutex);;) {
                gLateOpen = !stop_;
                gLateWake.wait(l, [this] { return stop_ || !gLate.empty(); });
                if (gLate.empty()) break;
                ComPtr<IUnknown> one = std::move(gLate.back());
                gLate.pop_back();
                l.unlock();
                one.Reset();
                l.lock();
            }
            if (SUCCEEDED(mf) && api.ok) api.Shutdown();
            if (SUCCEEDED(com)) CoUninitialize();
        });
    }
    ~WinBackend() override { shutdown(); }
    void shutdown() override {
        { std::lock_guard<std::mutex> l(gLateMutex); stop_ = true; gLateOpen = false; }
        gLateWake.notify_all();
        if (owner_.joinable()) owner_.join();
    }
    PathStyle pathStyle() const override { return PathStyle::Windows; }

    Capabilities capabilities() override {
        Capabilities c;
        c.platform = "windows";
        c.backend = "mediafoundation";
        c.available = c.fullscreen = c.headless = SUCCEEDED(started());
        c.chapters = false;  // Media Foundation does not publish them
        c.trackSelection = true;
        for (const char* k : {"h264", "hevc", "av1", "vp9"}) c.hardwareDecode[k] = std::nullopt;
        c.hardwareDecode["prores"] = false;
        if (c.available) inMta([&] { probe(c); });
        else c.missingExtensions = {"Media Feature Pack"};
        return c;
    }

    ErrorInfo openReader(const SourceDesc& given, const Cancel& c, std::shared_ptr<IReader>& r, Media& m) override {
        if (HRESULT hr = started(); FAILED(hr)) return fromHResult(hr, "open", kCodecMissing);
        SourceDesc s = given;
        if (!s.remote) s.path = fullPath(s.path);
        ErrorInfo e;
        inMta([&] { e = openWinReader(s, c, r, m); });
        return e;
    }
    std::shared_ptr<IPlayer> createPlayer(std::weak_ptr<IPlayerSink> s) override { started(); return createWinPlayer(std::move(s)); }
    std::shared_ptr<ISurface> createSurface(void* w, std::weak_ptr<IPlayerSink> s, std::shared_ptr<IPlayer> p) override {
        return w ? createWinSurface(static_cast<HWND>(w), std::move(s), std::move(p), run_) : nullptr;
    }
    ErrorInfo encode(const Image& i, bool jpeg, std::vector<uint8_t>& out) override {
        ErrorInfo e;
        inMta([&] { e = encodeWic(i, jpeg, out); });
        return e;
    }
    ErrorInfo decode(const std::vector<uint8_t>& b, int32_t w, int32_t h, Image& out) override {
        ErrorInfo e;
        inMta([&] { e = decodeWic(b, w, h, out); });
        return e;
    }
    ErrorInfo publish(const std::string& target, const std::vector<uint8_t>& bytes, const std::function<bool()>& commit) override {
        std::wstring path = wide(fullPath(target));
        if (GetFileAttributesW(path.c_str()) != INVALID_FILE_ATTRIBUTES) { SetLastError(ERROR_FILE_EXISTS); return destinationError(); }
        GUID id;
        wchar_t name[40];
        if (FAILED(CoCreateGuid(&id)) || !StringFromGUID2(id, name, 40)) return {kIO, "capture"};
        std::wstring temp = path.substr(0, path.find_last_of(L"\\/") + 1) + L".vid-" + name + L".tmp";
        HANDLE f = CreateFileW(temp.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (f == INVALID_HANDLE_VALUE) return destinationError();
        ErrorInfo e;
        for (size_t at = 0; at < bytes.size() && !e;) {
            DWORD n = 0;
            if (!WriteFile(f, bytes.data() + at, DWORD(std::min<size_t>(bytes.size() - at, 1 << 20)), &n, nullptr) || !n) e = destinationError();
            at += n;
        }
        if (!CloseHandle(f) && !e) e = destinationError();
        if (!e && !commit()) e = {kCancelled, "capture"};
        // Without MOVEFILE_REPLACE_EXISTING the rename fails when the name was taken meanwhile.
        if (!e && !MoveFileExW(temp.c_str(), path.c_str(), 0)) e = destinationError();
        if (e) DeleteFileW(temp.c_str());
        return e;
    }
    bool sameFile(const SourceDesc& s, const std::string& p) override {
        HANDLE a = openForIdentity(s.path), b = openForIdentity(p);
        BY_HANDLE_FILE_INFORMATION x, y;
        bool same = a != INVALID_HANDLE_VALUE && b != INVALID_HANDLE_VALUE && GetFileInformationByHandle(a, &x) && GetFileInformationByHandle(b, &y) &&
                    x.dwVolumeSerialNumber == y.dwVolumeSerialNumber && x.nFileIndexHigh == y.nFileIndexHigh && x.nFileIndexLow == y.nFileIndexLow;
        if (a != INVALID_HANDLE_VALUE) CloseHandle(a);
        if (b != INVALID_HANDLE_VALUE) CloseHandle(b);
        return same;
    }

private:
    HRESULT started() {
        std::unique_lock<std::mutex> l(m_);
        cv_.wait(l, [this] { return ready_; });
        return started_;
    }
    static void probe(Capabilities& c) {
        const MediaApi& api = mediaApi();
        // Whether any decoder is registered: the store extensions for HEVC, AV1 and VP9 register one.
        struct { GUID subtype; const char* extension; } decoders[] = {
            {MFVideoFormat_HEVC, "HEVC Video Extensions"}, {MFVideoFormat_AV1, "AV1 Video Extension"}, {MFVideoFormat_VP90, "VP9 Video Extensions"}};
        for (auto& d : decoders) {
            MFT_REGISTER_TYPE_INFO in = {MFMediaType_Video, d.subtype};
            IMFActivate** list = nullptr;
            UINT32 n = 0;
            HRESULT hr = api.EnumTransforms(MFT_CATEGORY_VIDEO_DECODER, MFT_ENUM_FLAG_SYNCMFT | MFT_ENUM_FLAG_ASYNCMFT | MFT_ENUM_FLAG_HARDWARE | MFT_ENUM_FLAG_SORTANDFILTER, &in, nullptr, &list, &n);
            for (UINT32 i = 0; i < n; ++i) list[i]->Release();
            CoTaskMemFree(list);
            if (SUCCEEDED(hr) && !n) c.missingExtensions.push_back(d.extension);
        }
        // What the default adapter's driver offers for 8-bit 4:2:0 at 1080p; not proof of what a given stream uses.
        ComPtr<ID3D11Device> device;
        ComPtr<ID3D11VideoDevice> video;
        if (FAILED(api.CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, D3D11_CREATE_DEVICE_VIDEO_SUPPORT, nullptr, 0, D3D11_SDK_VERSION, &device, nullptr, nullptr)) || FAILED(device.As(&video))) return;
        struct { const char* name; GUID profile; } profiles[] = {
            {"h264", D3D11_DECODER_PROFILE_H264_VLD_NOFGT}, {"hevc", D3D11_DECODER_PROFILE_HEVC_VLD_MAIN}, {"av1", D3D11_DECODER_PROFILE_AV1_VLD_PROFILE0}, {"vp9", D3D11_DECODER_PROFILE_VP9_VLD_PROFILE0}};
        for (auto& p : profiles) {
            BOOL yes = FALSE;
            if (SUCCEEDED(video->CheckVideoDecoderFormat(&p.profile, DXGI_FORMAT_NV12, &yes))) c.hardwareDecode[p.name] = yes != FALSE;
        }
    }

    OnWindowThread run_;
    std::thread owner_;
    std::mutex m_;
    std::condition_variable cv_;
    HRESULT started_ = E_FAIL;
    bool ready_ = false, stop_ = false;
};

std::shared_ptr<IBackend> createWinBackend(OnWindowThread run) { return std::make_shared<WinBackend>(std::move(run)); }

}  // namespace vid
