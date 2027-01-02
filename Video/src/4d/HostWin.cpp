#include "../win/Win.h"
#include "Host.h"

#include <algorithm>

namespace vid::host {

static const int kAnchor = 0;

// 4D's interface thread owns its windows. PA_RunInMainProcess runs the function there and returns afterwards.
static void onWindowThread(HWND window, std::function<void()> fn) {
    if (GetWindowThreadProcessId(window, nullptr) == GetCurrentThreadId()) { fn(); return; }
    PA_RunInMainProcess([](void* f) { (*static_cast<std::function<void()>*>(f))(); }, &fn);
}

std::shared_ptr<IBackend> createBackend() { return createWinBackend(onWindowThread); }

void pinModule() {
    HMODULE m = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN, reinterpret_cast<LPCWSTR>(&kAnchor), &m);
}

void* window(const PA_PluginProperties& p) { return p.fWinHWND; }

double scale(void* window) {
    UINT dpi = window ? GetDpiForWindow(static_cast<HWND>(window)) : 0;
    return dpi ? dpi / 96.0 : 1;
}

void* drawingContext(PA_PluginParameters params, const PA_PluginProperties* p) {
    if (p) return p->fWinHDC;
    return reinterpret_cast<void*>(reinterpret_cast<PA_Event**>(params->fParameters)[0]->fMessage);  // eAE_Update
}

static COLORREF color(uint32_t rgb) { return RGB(rgb >> 16 & 255, rgb >> 8 & 255, rgb & 255); }

void fill(void* context, PA_Rect a, PA_Rect, uint32_t rgb) {
    auto dc = static_cast<HDC>(context);
    if (!dc) return;
    RECT r = {a.fLeft, a.fTop, a.fRight, a.fBottom};
    HBRUSH b = CreateSolidBrush(color(rgb));
    FillRect(dc, &r, b);
    DeleteObject(b);
}

void poster(void* context, PA_Rect a, PA_Rect port, const std::string& name) {
    auto dc = static_cast<HDC>(context);
    if (!dc) return;
    int saved = SaveDC(dc);
    IntersectClipRect(dc, a.fLeft, a.fTop, a.fRight, a.fBottom);
    fill(context, a, port, 0xE6E6E6);
    int w = a.fRight - a.fLeft, h = a.fBottom - a.fTop;
    // Guides for 16:9 and 4:3 pictures, as "fit" places them.
    HPEN dashed = CreatePen(PS_DOT, 1, color(0xADADAD)), solid = CreatePen(PS_SOLID, 1, color(0xADADAD));
    SelectObject(dc, GetStockObject(NULL_BRUSH));
    SetBkMode(dc, TRANSPARENT);
    SelectObject(dc, dashed);
    for (double ratio : {16.0 / 9, 4.0 / 3}) {
        RectD g = placePicture(DisplayMode::Fit, w, h, ratio * 900, 900);
        Rectangle(dc, a.fLeft + int(g.x), a.fTop + int(g.y), a.fLeft + int(g.x + g.w), a.fTop + int(g.y + g.h));
    }
    SelectObject(dc, solid);
    Rectangle(dc, a.fLeft, a.fTop, a.fRight, a.fBottom);
    HBRUSH mark = CreateSolidBrush(color(0xADADAD));
    SelectObject(dc, mark);
    int s = int((std::min)(w, h) * 0.12), x = a.fLeft + w / 2, y = a.fTop + h / 2;
    POINT play[] = {{x - s * 4 / 5, y - s}, {x + s, y}, {x - s * 4 / 5, y + s}};
    Polygon(dc, play, 3);
    // 4D's context is already scaled for the screen; a stock font would be scaled twice.
    HFONT font = CreateFontW(-12, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
    SelectObject(dc, font);
    SetTextColor(dc, color(0x404040));
    std::wstring text = L"Video  " + wide(name);
    TextOutW(dc, a.fLeft + 6, a.fTop + 5, text.c_str(), int(text.size()));
    RestoreDC(dc, saved);
    DeleteObject(font);
    DeleteObject(mark);
    DeleteObject(dashed);
    DeleteObject(solid);
}

}  // namespace vid::host
