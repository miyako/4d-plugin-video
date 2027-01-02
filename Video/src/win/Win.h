// Media Foundation backend. See docs/GATE0-HOSTING.md for what was verified and where.
#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <d2d1_1.h>
#include <d3d11_1.h>
#include <dxgi1_3.h>
#include <mfapi.h>
#include <mferror.h>
#include <mfidl.h>
#include <mfmediaengine.h>
#include <mfreadwrite.h>
#include <mmdeviceapi.h>
#include <propsys.h>
#include <wincodec.h>
#include <wrl/client.h>
#include <wrl/implements.h>

#include <atomic>

#include "../core/Backend.h"

namespace vid {
using Microsoft::WRL::ComPtr;

// Every media entry point is resolved at run time, so that Windows without the media components (an "N" edition, Server Core)
// still loads the plug-in and reports kCodecMissing or "available": false.
struct MediaApi {
    bool ok = false;
    HRESULT error = S_OK;
    decltype(&::MFStartup) Startup = nullptr;
    decltype(&::MFShutdown) Shutdown = nullptr;
    decltype(&::MFCreateAttributes) CreateAttributes = nullptr;
    decltype(&::MFCreateMediaType) CreateMediaType = nullptr;
    decltype(&::MFCreateSourceResolver) CreateSourceResolver = nullptr;
    decltype(&::MFCreateFile) CreateFile_ = nullptr;
    decltype(&::MFCreateDXGIDeviceManager) CreateDXGIDeviceManager = nullptr;
    decltype(&::MFTEnumEx) EnumTransforms = nullptr;
    decltype(&::MFCreateSourceReaderFromMediaSource) CreateSourceReader = nullptr;
    decltype(&::MFGetService) GetService = nullptr;
    decltype(&::MFCreatePresentationDescriptor) CreatePresentationDescriptor = nullptr;
    decltype(&::MFCreateAsyncResult) CreateAsyncResult = nullptr;
    decltype(&::MFInvokeCallback) InvokeCallback = nullptr;
    decltype(&::D3D11CreateDevice) CreateDevice = nullptr;
    HRESULT(WINAPI* CreateD2DFactory)(D2D1_FACTORY_TYPE, REFIID, const D2D1_FACTORY_OPTIONS*, void**) = nullptr;
};
const MediaApi& mediaApi();

std::wstring wide(const std::string& utf8);
std::string narrow(const wchar_t* text, int length = -1);
ErrorInfo fromHResult(HRESULT hr, const char* operation, int32_t fallback = kBackend);

// Runs fn in a multithreaded apartment. The backend's own thread keeps the process MTA alive, so that pool workers are in it
// already; a caller whose thread is a single-threaded apartment (4D's) is never changed: a short-lived thread does the work.
void inMta(const std::function<void()>& fn);
// Releases an object on the backend's own thread. Windows' HEVC decoder sometimes takes exactly one second to close.
void releaseLater(ComPtr<IUnknown> object);

// Whether sound can be played at all. Servers and remote desktops often have no playback device.
bool hasSoundDevice();

inline double seconds(LONGLONG hundredNanoseconds) { return double(hundredNanoseconds) / 1e7; }
inline LONGLONG ticks(double seconds) { return LONGLONG(std::llround(seconds * 1e7)); }

struct WinReader : IReader {
    SourceDesc source;
    bool hdr = false;
    // Media Foundation ignores the edit list of an MP4 or MOV file, so the first picture of a stream with reordered pictures starts late
    // (67 ms at 30 fps). This is that start: published time = Media Foundation's time - origin. Audio shares the shift, so sync is unchanged.
    double origin = 0;
    double length = -1;                         // as Media Foundation gives it; it refuses to seek further
    double frameRate = 0;                       // nominal; 0 when unknown
    DWORD videoStream = DWORD(-1);              // index in the presentation descriptor
    std::map<int32_t, DWORD> audioStreams;      // published track ID -> stream index
    int32_t encodedW = 0, encodedH = 0, rotation = 0;
    SizeI natural;
    ErrorInfo frame(const FrameRequest&, const Cancel&, Image& out) override;
    ErrorInfo sampleTime(double from, int32_t steps, const Cancel&, double& out) override;
};

ErrorInfo openMediaSource(const SourceDesc&, const Cancel&, ComPtr<IMFMediaSource>&);  // the caller shuts it down
constexpr DWORD kNoStream = DWORD(-1);
ComPtr<IMFMediaSource> withOneAudio(ComPtr<IMFMediaSource>, DWORD audioStream);  // kNoStream: no sound
ComPtr<IUnknown> extensionFor(ComPtr<IMFMediaSource>);  // for MF_MEDIA_ENGINE_EXTENSION
ErrorInfo openWinReader(const SourceDesc&, const Cancel&, std::shared_ptr<IReader>&, Media&);
// Copies BGRA pixels, scaled to exactly width x height.
ErrorInfo scaleBitmap(IWICImagingFactory*, IWICBitmapSource*, int32_t width, int32_t height, Image& out);
ErrorInfo wicFactory(ComPtr<IWICImagingFactory>&);

// Calls fn on the thread that owns `window`, waiting for it. Supplied by the host.
using OnWindowThread = std::function<void(HWND window, std::function<void()> fn)>;
std::shared_ptr<IPlayer> createWinPlayer(std::weak_ptr<IPlayerSink>);
void loseDevice(const std::shared_ptr<IPlayer>&);  // for tests: acts as if the graphics device had been removed
// For tests: conditions of other computers. Never set by the plug-in.
enum Fault { kFaultNoSound = 1, kFaultSlowRestore = 2 };  // no playback device; a restored engine is slow with its first picture
extern std::atomic<int> gFaults;
std::shared_ptr<ISurface> createWinSurface(HWND host, std::weak_ptr<IPlayerSink>, std::shared_ptr<IPlayer>, const OnWindowThread&);
std::shared_ptr<IBackend> createWinBackend(OnWindowThread);

}  // namespace vid
