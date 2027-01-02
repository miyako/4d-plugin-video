#include <dlfcn.h>

#import "../mac/Mac.h"
#include "Host.h"

namespace vid::host {

std::shared_ptr<IBackend> createBackend() { return createMacBackend(); }

void pinModule() {
    Dl_info i;
    if (dladdr(reinterpret_cast<const void*>(&pinModule), &i) && i.dli_fname) dlopen(i.dli_fname, RTLD_NOLOAD | RTLD_NODELETE | RTLD_LAZY);
}

void* window(const PA_PluginProperties& p) { return p.fMacWindow; }
double scale(void*) { return 1; }

void* drawingContext(PA_PluginParameters params, const PA_PluginProperties* p) {
    if (p) return p->fMacPort;
    return reinterpret_cast<void*>(reinterpret_cast<PA_Event**>(params->fParameters)[0]->fMessage);  // eAE_Update
}

// 4D hands over a context with its origin at the top or at the bottom, depending on the caller.
static CGRect place(CGContextRef c, PA_Rect a, PA_Rect port) {
    CGRect r = CGRectMake(a.fLeft, a.fTop, a.fRight - a.fLeft, a.fBottom - a.fTop);
    if (CGContextGetCTM(c).d > 0) r.origin.y = (port.fBottom - port.fTop) - CGRectGetMaxY(r);
    return r;
}

void fill(void* context, PA_Rect a, PA_Rect port, uint32_t rgb) {
    auto c = static_cast<CGContextRef>(context);
    if (!c) return;
    CGContextSaveGState(c);
    CGContextSetRGBFillColor(c, (rgb >> 16 & 255) / 255.0, (rgb >> 8 & 255) / 255.0, (rgb & 255) / 255.0, 1);
    CGContextFillRect(c, place(c, a, port));
    CGContextRestoreGState(c);
}

void poster(void* context, PA_Rect a, PA_Rect port, const std::string& name) {
    auto c = static_cast<CGContextRef>(context);
    if (!c) return;
    @autoreleasepool {
        CGContextSaveGState(c);
        CGRect r = place(c, a, port);
        bool up = CGContextGetCTM(c).d > 0;
        CGContextClipToRect(c, r);
        bool dark = [[NSApp.effectiveAppearance bestMatchFromAppearancesWithNames:@[NSAppearanceNameAqua, NSAppearanceNameDarkAqua]] isEqual:NSAppearanceNameDarkAqua];
        CGFloat back = dark ? 0.16 : 0.90, line = dark ? 0.38 : 0.68, ink = dark ? 0.85 : 0.25;
        CGContextSetGrayFillColor(c, back, 1);
        CGContextFillRect(c, r);
        // Guides for 16:9 and 4:3 pictures, as "fit" places them.
        CGContextSetGrayStrokeColor(c, line, 1);
        CGFloat dash[] = {4, 3};
        CGContextSetLineDash(c, 0, dash, 2);
        for (double ratio : {16.0 / 9, 4.0 / 3}) {
            RectD g = placePicture(DisplayMode::Fit, r.size.width, r.size.height, ratio * 900, 900);
            CGContextStrokeRect(c, CGRectInset(CGRectMake(r.origin.x + g.x, r.origin.y + g.y, g.w, g.h), 0.5, 0.5));
        }
        CGContextSetLineDash(c, 0, nullptr, 0);
        CGContextStrokeRect(c, CGRectInset(r, 0.5, 0.5));
        double s = std::min(r.size.width, r.size.height) * 0.12, x = CGRectGetMidX(r), y = CGRectGetMidY(r);
        CGContextSetGrayFillColor(c, line, 1);
        CGContextMoveToPoint(c, x - s * 0.8, y - s);
        CGContextAddLineToPoint(c, x + s, y);
        CGContextAddLineToPoint(c, x - s * 0.8, y + s);
        CGContextFillPath(c);
        NSString* text = [@"Video  " stringByAppendingString:@(name.c_str()) ?: @""];
        NSDictionary* look = @{NSFontAttributeName: [NSFont systemFontOfSize:11], NSForegroundColorAttributeName: [NSColor colorWithWhite:ink alpha:1]};
        NSGraphicsContext* old = NSGraphicsContext.currentContext;
        NSGraphicsContext.currentContext = [NSGraphicsContext graphicsContextWithCGContext:c flipped:!up];
        [text drawAtPoint:NSMakePoint(r.origin.x + 6, up ? CGRectGetMaxY(r) - 20 : r.origin.y + 5) withAttributes:look];
        NSGraphicsContext.currentContext = old;
        CGContextRestoreGState(c);
    }
}

}  // namespace vid::host
