#include "Geometry.h"

#include <algorithm>

namespace vid {

RectD placePicture(DisplayMode mode, double aw, double ah, double pw, double ph) {
    if (aw <= 0 || ah <= 0 || pw <= 0 || ph <= 0) return {};
    double w = aw, h = ah;
    if (mode == DisplayMode::Fit || mode == DisplayMode::Fill) {
        double sx = aw / pw, sy = ah / ph, s = mode == DisplayMode::Fit ? std::min(sx, sy) : std::max(sx, sy);
        w = pw * s;
        h = ph * s;
    } else if (mode == DisplayMode::ActualSize) {
        w = pw;
        h = ph;
    }
    double l = std::round((aw - w) / 2), t = std::round((ah - h) / 2);
    return {l, t, std::max(1.0, std::round((aw + w) / 2) - l), std::max(1.0, std::round((ah + h) / 2) - t)};
}

int32_t stillSize(SizeI n, int32_t width, int32_t height, SizeI& out) {
    if (width < 0 || height < 0) return kInvalidParameter;
    if (n.w <= 0 || n.h <= 0) return kCaptureFailed;
    if (n.w > kMaxAxis || n.h > kMaxAxis || int64_t(n.w) * n.h > kMaxPixels) return kResourceLimit;
    double s = 1;
    if (width && height) s = std::min(double(width) / n.w, double(height) / n.h);
    else if (width) s = double(width) / n.w;
    else if (height) s = double(height) / n.h;
    double w = std::max(1.0, std::round(n.w * s)), h = std::max(1.0, std::round(n.h * s));
    if (width) w = std::min(w, double(width));
    if (height) h = std::min(h, double(height));
    if (w > kMaxAxis || h > kMaxAxis || w * h > double(kMaxPixels)) return kResourceLimit;
    out = {int32_t(w), int32_t(h)};
    return kOK;
}

}  // namespace vid
