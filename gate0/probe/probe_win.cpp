// The Windows part of the throw-away plug-in: only VPROBE CAPTURE WINDOW, which the GUI tests of the product need.
#include <windows.h>
#include <wincodec.h>
#include <wrl/client.h>

#include <string>
#include <vector>

#include "4DPluginAPI.h"

using Microsoft::WRL::ComPtr;

static std::wstring className(HWND w) { wchar_t n[128] = {}; GetClassNameW(w, n, 128); return n; }
static bool isVideo(HWND w) { return className(w) == L"VIDVideoSurface"; }

struct Search { HWND parent = nullptr, full = nullptr, largest = nullptr; LONG area = 0; int videos = 0; };
static BOOL CALLBACK inside(HWND w, LPARAM p) {
    auto& s = *reinterpret_cast<Search*>(p);
    if (isVideo(w)) { ++s.videos; if (!s.parent && IsWindowVisible(GetParent(w))) s.parent = GetParent(w); }
    return TRUE;
}
static BOOL CALLBACK top(HWND w, LPARAM p) {
    auto& s = *reinterpret_cast<Search*>(p);
    DWORD process = 0;
    GetWindowThreadProcessId(w, &process);
    if (process != GetCurrentProcessId()) return TRUE;
    if (isVideo(w)) { s.full = w; return TRUE; }
    EnumChildWindows(w, inside, p);
    RECT r;
    if (IsWindowVisible(w) && GetWindowRect(w, &r) && (r.right - r.left) * (r.bottom - r.top) > s.area) { s.area = (r.right - r.left) * (r.bottom - r.top); s.largest = w; }
    return TRUE;
}

// The client area as the desktop composes it, so that swap chains are in the picture. Other windows are not.
static std::wstring save(HWND w, std::wstring path) {
    for (auto& c : path) if (c == L'/') c = L'\\';
    RECT r;
    GetClientRect(w, &r);
    HDC screen = GetDC(nullptr), dc = CreateCompatibleDC(screen);
    BITMAPINFO info = {};
    info.bmiHeader = {sizeof info.bmiHeader, r.right, -r.bottom, 1, 32, BI_RGB};
    void* bits = nullptr;
    HBITMAP bitmap = CreateDIBSection(screen, &info, DIB_RGB_COLORS, &bits, nullptr, 0);
    HGDIOBJ old = SelectObject(dc, bitmap);
    BOOL ok = PrintWindow(w, dc, PW_CLIENTONLY | 2 /* PW_RENDERFULLCONTENT */);
    GdiFlush();
    HRESULT hr = ok && bits ? S_OK : E_FAIL;
    ComPtr<IWICImagingFactory> f;
    ComPtr<IWICStream> out;
    ComPtr<IWICBitmapEncoder> encoder;
    ComPtr<IWICBitmapFrameEncode> frame;
    WICPixelFormatGUID format = GUID_WICPixelFormat32bppBGR;
    HRESULT com = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    if (SUCCEEDED(hr)) hr = CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&f));
    if (SUCCEEDED(hr)) hr = f->CreateStream(&out);
    if (SUCCEEDED(hr)) hr = out->InitializeFromFilename(path.c_str(), GENERIC_WRITE);
    if (SUCCEEDED(hr)) hr = f->CreateEncoder(GUID_ContainerFormatPng, nullptr, &encoder);
    if (SUCCEEDED(hr)) hr = encoder->Initialize(out.Get(), WICBitmapEncoderNoCache);
    if (SUCCEEDED(hr)) hr = encoder->CreateNewFrame(&frame, nullptr);
    if (SUCCEEDED(hr)) hr = frame->Initialize(nullptr);
    if (SUCCEEDED(hr)) hr = frame->SetSize(UINT(r.right), UINT(r.bottom));
    ComPtr<IWICBitmap> image;
    if (SUCCEEDED(hr)) hr = f->CreateBitmapFromMemory(UINT(r.right), UINT(r.bottom), format, UINT(r.right) * 4, UINT(r.right * r.bottom) * 4, static_cast<BYTE*>(bits), &image);
    if (SUCCEEDED(hr)) hr = frame->WriteSource(image.Get(), nullptr);
    if (SUCCEEDED(hr)) hr = frame->Commit();
    if (SUCCEEDED(hr)) hr = encoder->Commit();
    image.Reset(); frame.Reset(); encoder.Reset(); out.Reset(); f.Reset();
    if (SUCCEEDED(com)) CoUninitialize();
    SelectObject(dc, old);
    DeleteObject(bitmap);
    DeleteDC(dc);
    ReleaseDC(nullptr, screen);
    return SUCCEEDED(hr) ? L" saved " + std::to_wstring(r.right) + L"x" + std::to_wstring(r.bottom) : L" failed " + std::to_wstring(hr);
}

// 0: the window that holds the areas, otherwise the largest one. 1: the fullscreen window. 2000 and more: an Escape key for that window.
static std::wstring capture(int which, const std::wstring& path) {
    Search s;
    EnumWindows(top, reinterpret_cast<LPARAM>(&s));
    if (which >= 2000) {
        if (s.full) PostMessageW(s.full, WM_KEYDOWN, VK_ESCAPE, 0);
        return s.full ? L"Escape to the fullscreen window" : L"no fullscreen window";
    }
    HWND w = which == 1 ? s.full : s.parent ? s.parent : s.largest;
    if (!w) return L"no window, video windows=" + std::to_wstring(s.videos);
    return className(w) + L" foreground=" + std::to_wstring(GetAncestor(w, GA_ROOT) == GetForegroundWindow()) + L" dpi=" + std::to_wstring(GetDpiForWindow(w)) + L" video windows=" + std::to_wstring(s.videos) +
           (path.empty() ? L"" : save(w, path));
}

void PluginMain(PA_long32 selector, PA_PluginParameters p) {
    if (selector != 24) return;
    PA_Unistring* u = PA_GetStringParameter(p, 2);
    std::wstring r = capture(PA_GetLongParameter(p, 1), u && u->fString ? std::wstring(reinterpret_cast<wchar_t*>(u->fString), size_t(u->fLength)) : L"");
    PA_ReturnString(p, reinterpret_cast<PA_Unichar*>(r.data()));
}
