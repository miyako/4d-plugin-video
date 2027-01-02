// Display and capture geometry, in whatever unit the caller uses (physical pixels for display).
#pragma once
#include "Types.h"

namespace vid {
struct RectD { double x = 0, y = 0, w = 0, h = 0; };
struct SizeI { int32_t w = 0, h = 0; };
// Where the oriented picture goes inside an area of the given size. Edges are rounded consistently.
RectD placePicture(DisplayMode mode, double areaW, double areaH, double pictureW, double pictureH);
// Output size of a still: 0,0 natural; one dimension proportional; two dimensions fit inside the box.
int32_t stillSize(SizeI natural, int32_t width, int32_t height, SizeI& out);
}  // namespace vid
