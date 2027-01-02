// Gate 0 throw-away probe: SDK round trips and native surface hosting. Not production code.
#include "4DPluginAPI.h"
#include <map>
#include <string>
#include <cstdio>
#include <mutex>
#include <dlfcn.h>
#include <objc/runtime.h>
#import <AppKit/AppKit.h>
#import <AVFoundation/AVFoundation.h>
#import <QuartzCore/QuartzCore.h>

static FILE* gTrace = stderr;
#define T(...) do { std::fprintf(gTrace, __VA_ARGS__); std::fputc('\n', gTrace); std::fflush(gTrace); } while (0)

static NSString* ns(PA_Unistring* u) {
    return u && u->fString ? [NSString stringWithCharacters:u->fString length:NSUInteger(u->fLength)] : @"";
}
static std::u16string u16(NSString* s) {
    std::u16string r(s.length, 0);
    [s getCharacters:(unichar*)r.data() range:NSMakeRange(0, s.length)];
    return r;
}
static PA_Unistring mk(NSString* s) { auto r = u16(s); return PA_CreateUnistring((PA_Unichar*)r.c_str()); }
static void retT(PA_PluginParameters p, NSString* s) { auto r = u16(s); PA_ReturnString(p, (PA_Unichar*)r.c_str()); }

@interface ProbeView : NSView
@end
@implementation ProbeView
- (BOOL)isFlipped { return YES; }
- (NSView*)hitTest:(NSPoint)p { return nil; }
@end

struct Area {
    int id; PA_Rect rect{}; ProbeView* clip = nil; AVPlayerLayer* layer = nil; AVPlayer* player = nil;
    NSWindow* window = nil; std::string method; int idle = 0; bool visible = true; int proc = 0; int page = 0; CGRect seen = CGRectNull;  NSWindow* fs = nil;
};
static std::map<int, Area*> gAreas;
static char kContainer;  // one flipped, full-size, click-through view per window holds every area surface
static int gNext = 100;

static void setProp(PA_ObjectRef o, NSString* k, PA_Variable v) {
    PA_Unistring key = mk(k); PA_SetObjectProperty(o, &key, v); PA_DisposeUnistring(&key);
}
static PA_Variable vReal(double d) { PA_Variable v = PA_CreateVariable(eVK_Real); PA_SetRealVariable(&v, d); return v; }
static PA_Variable vBool(bool d) { PA_Variable v = PA_CreateVariable(eVK_Boolean); PA_SetBooleanVariable(&v, d); return v; }
static PA_Variable vText(NSString* s) { PA_Variable v = PA_CreateVariable(eVK_Unistring); PA_Unistring u = mk(s); PA_SetStringVariable(&v, &u); return v; }
static PA_Variable vNull() { PA_Variable v{}; v.fType = (char)eVK_Null; return v; }
static PA_Variable vColl(PA_CollectionRef c) { PA_Variable v = PA_CreateVariable(eVK_Collection); PA_SetCollectionVariable(&v, c); return v; }
static PA_Variable vObj(PA_ObjectRef c) { PA_Variable v = PA_CreateVariable(eVK_Object); PA_SetObjectVariable(&v, c); return v; }

static PA_CollectionRef makeColl() {
    PA_CollectionRef c = PA_CreateCollection();
    PA_ObjectRef o = PA_CreateObject();
    setProp(o, @"id", vReal(2)); setProp(o, @"language", vText(@"ja"));
    PA_SetCollectionElement(c, 0, vObj(o));
    PA_SetCollectionElement(c, 1, vText(@"東京🎬"));
    return c;
}
static NSData* png() {
    NSBitmapImageRep* r = [[NSBitmapImageRep alloc] initWithBitmapDataPlanes:nil pixelsWide:31 pixelsHigh:17 bitsPerSample:8
        samplesPerPixel:4 hasAlpha:YES isPlanar:NO colorSpaceName:NSDeviceRGBColorSpace bytesPerRow:0 bitsPerPixel:0];
    return [r representationUsingType:NSBitmapImageFileTypePNG properties:@{}];
}
static void dumpView(NSView* v, int depth, NSMutableString* out) {
    [out appendFormat:@"%*s%@ frame=%@ flipped=%d layer=%@ hidden=%d\n", depth * 2, "", NSStringFromClass(v.class),
        NSStringFromRect(v.frame), v.isFlipped, v.layer ? NSStringFromClass(v.layer.class) : @"-", v.hidden];
    if (depth < 8) for (NSView* s in v.subviews) dumpView(s, depth + 1, out);
}
// dispatch_sync to the main queue deadlocks 4D's GUI: commands run on a 4D process thread the main thread may be waiting for.
static void onMain(void (^b)(void)) {
    if (NSThread.isMainThread) { b(); return; }
    PA_RunInMainProcess([](void* q) { @autoreleasepool { T("in main process: isMainThread=%d", NSThread.isMainThread); ((__bridge void (^)(void))q)(); } }, (__bridge void*)b);
}

static void layout(Area* a) {
    if (!a->clip) return;
    PA_Rect r = a->rect;
    CGRect full = CGRectMake(r.fLeft, r.fTop, r.fRight - r.fLeft, r.fBottom - r.fTop);
    CGRect vis = CGRectIsNull(a->seen) ? full : CGRectIntersection(full, a->seen);
    if (CGRectIsNull(vis)) vis = CGRectZero;
    bool show = a->visible && !CGRectIsEmpty(vis);
    onMain(^{
        [CATransaction begin]; [CATransaction setDisableActions:YES];
        a->clip.frame = vis;                                                     // what may be seen
        a->layer.frame = CGRectOffset(full, -vis.origin.x, -vis.origin.y);       // the whole area, never rescaled
        a->clip.hidden = !show;
        [CATransaction commit];
    });
}

static NSString* windowRoutes(void* propsWindow) {
    PA_Variable r = PA_ExecuteCommandByID(827, nullptr, 0);  // Current form window
    PA_long32 ref = PA_GetVariableKind(r) == eVK_Longint ? PA_GetLongintVariable(r) : (PA_long32)PA_GetRealVariable(r);
    sLONG_PTR viaForm = PA_GetWindowPtr((PA_WindowRef)(intptr_t)ref), viaProps = PA_GetWindowPtr(propsWindow), hwnd = PA_GetHWND(propsWindow);
    PA_WindowRef foc = PA_GetWindowFocused(); sLONG_PTR viaFocus = foc ? PA_GetWindowPtr(foc) : 0;
    __block NSMutableString* m = [NSMutableString stringWithFormat:@"kind=%d formwindow=%d props=%p | ptr via form=%p props=%p hwnd=%p focus(%p)=%p |", PA_GetVariableKind(r), ref, propsWindow, (void*)viaForm, (void*)viaProps, (void*)hwnd, foc, (void*)viaFocus];
    onMain(^{ for (NSWindow* w in NSApp.windows) if (w.visible) [m appendFormat:@" %p:%@:'%@'%s", w, NSStringFromClass(w.class), w.title, w.keyWindow ? "*" : ""]; });
    return m;
}
static std::map<int, void*> gPropsWindow;
// 4D commands executed from an area event run in the context of the (sub)form that holds the area.
static CGRect gVisible;
static NSString* geometry(PA_PluginParameters p) {
    PA_Variable a[6]; for (auto& v : a) v = PA_CreateVariable(eVK_Longint);
    PA_Variable op = PA_CreateVariable(eVK_Longint); PA_SetOperationVariable(&op, '*');
    PA_Variable nm = PA_CreateVariable(eVK_Unistring); PA_Unistring u = mk(ns(PA_GetAreaObjectName(p))); PA_SetStringVariable(&nm, &u);
    PA_Variable c[6] = {op, nm, a[0], a[1], a[2], a[3]};
    PA_Variable r = PA_ExecuteCommandByID(663, c, 6); int e1 = PA_GetLastError(); PA_ClearVariable(&r);   // OBJECT GET COORDINATES
    PA_Variable s2[2] = {a[4], a[5]};
    r = PA_ExecuteCommandByID(1148, s2, 2); int e2 = PA_GetLastError(); PA_ClearVariable(&r);  // OBJECT GET SUBFORM CONTAINER SIZE
    PA_Rect ar = PA_GetAreaRect(p);
    gVisible = CGRectMake(ar.fLeft - PA_GetLongintVariable(c[2]), ar.fTop - PA_GetLongintVariable(c[3]), PA_GetLongintVariable(s2[0]), PA_GetLongintVariable(s2[1]));
    return [NSString stringWithFormat:@"coords=%d,%d,%d,%d(err %d kind %d) container=%dx%d(err %d)", PA_GetLongintVariable(c[2]), PA_GetLongintVariable(c[3]), PA_GetLongintVariable(c[4]), PA_GetLongintVariable(c[5]), e1, c[2].fType,
        PA_GetLongintVariable(s2[0]), PA_GetLongintVariable(s2[1]), e2];
}
static void areaEvent(PA_PluginParameters p) {
    PA_AreaEvent e = PA_GetAreaEvent(p);
    PA_Event* ev = ((PA_Event**)p->fParameters)[0];
    int id = int((intptr_t)PA_GetAreaReference(p));
    PA_Rect r = PA_GetAreaRect(p);
    auto it = gAreas.find(id);
    Area* a = it == gAreas.end() ? nullptr : it->second;
    if ((e != eAE_Idle || (a && a->idle < 2)) && e != eAE_Cursor)
        T("event %d ref=%d what=%d msg=%p whereV=%d whereH=%d mods=%x rect=%d,%d,%d,%d main=%d proc=%d name=%s obj=%s", e, id, ev->fWhat, (void*)ev->fMessage, ev->fWhereV,
          ev->fWhereH, ev->fModifiers, r.fLeft, r.fTop, r.fRight, r.fBottom, NSThread.isMainThread, PA_GetCurrentProcessNumber(),
          ns(PA_GetAreaName(p)).UTF8String, ns(PA_GetAreaObjectName(p)).UTF8String);
    switch (e) {
        case eAE_InitArea: case eAE_InitAdvancedProperties: {
            auto* pr = (PA_PluginProperties*)ev->fMessage;
            if (pr) T("  props page=%d pageMode=%d printing=%d macWindow=%p macPort=%p adv=%p/%d", pr->fPage, pr->fPageMode, pr->fPrintingMode, pr->fMacWindow,
                      pr->fMacPort, pr->fAdvancedProperties, pr->fAdvancedPropertiesSize);
            if (a) return;
            a = new Area; a->id = ++gNext; a->rect = r; a->proc = PA_GetCurrentProcessNumber(); a->page = pr ? pr->fPage : 0; gAreas[a->id] = a;
            if (pr && pr->fMacWindow) {
                sLONG_PTR w = PA_GetWindowPtr(pr->fMacWindow);
                T("  PA_GetWindowPtr(props.fMacWindow)=%p err=%d class=%s", (void*)w, PA_GetLastError(), w ? NSStringFromClass([(__bridge NSObject*)(void*)w class]).UTF8String : "-");
                a->window = w ? (__bridge NSWindow*)(void*)w : nil;
            }
            PA_SetAreaReference(p, (void*)(intptr_t)a->id); gPropsWindow[a->id] = pr ? pr->fMacWindow : nullptr;
            T("  area %d created key=%p", a->id, NSApp.keyWindow);
            return;
        }
        case eAE_Deinit:
            if (a) {
                onMain(^{ [a->player pause]; [a->layer removeFromSuperlayer]; a->layer.player = nil; [a->clip removeFromSuperview]; T("  surfaces left=%lu", (unsigned long)[(NSView*)objc_getAssociatedObject(a->window, &kContainer) subviews].count); });
                gAreas.erase(a->id); delete a; PA_SetAreaReference(p, nullptr);
            }
            return;
        case eAE_IsFocusable: PA_SetAreaFocusable(p, 1); return;
        case eAE_Scroll: if (a) { a->rect = r; T("  scroll geometry %s", geometry(p).UTF8String); a->seen = gVisible; layout(a); } return;
        case eAE_ShowHide: case eAE_PageChange:
            if (a) { short from = 0, to = 0; if (e == eAE_PageChange) { PA_GetPageChange(p, &from, &to); a->visible = a->page == 0 || a->page == to || to == 0; } else a->visible = PA_IsAreaVisible(p); T("  from=%d to=%d current=%d areaPage=%d visible=%d", from, to, PA_GetCurrentPage(), a->page, a->visible); layout(a); } return;
        case eAE_Update:
            if (a) { PA_Rect b = PA_GetAreaPortBounds(p); T("  port=%d,%d,%d,%d err=%d", b.fLeft, b.fTop, b.fRight, b.fBottom, PA_GetLastError()); a->rect = r;
                if (CGContextRef ctx = (CGContextRef)ev->fMessage) {
                    CGRect c = CGContextGetClipBoundingBox(ctx); CGAffineTransform m = CGContextGetCTM(ctx);
                    T("  clip=%s ctm=%.1f,%.1f,%.1f,%.1f current page=%d", NSStringFromRect(c).UTF8String, m.a, m.d, m.tx, m.ty, PA_GetCurrentPage());
                }
                T("  geometry %s", geometry(p).UTF8String); a->seen = gVisible;
                layout(a); }
            return;
        case eAE_Idle:
            if (a && ++a->idle == 5 && !a->method.empty()) {
                auto n = u16(@(a->method.c_str()));
                PA_long32 mid = PA_GetMethodID((PA_Unichar*)n.c_str());
                PA_ObjectRef info = PA_CreateObject();
                setProp(info, @"time", vReal(1.25)); setProp(info, @"fatal", vBool(false));
                PA_Variable args[3] = {PA_CreateVariable(eVK_Longint), vText(@"ready"), vObj(info)};
                PA_SetLongintVariable(&args[0], a->id);
                int keep = a->id;
                PA_Variable res = PA_ExecuteMethodByID(mid, args, 3);
                T("callback id=%d err=%d alive=%d", mid, PA_GetLastError(), (int)gAreas.count(keep));
                PA_ClearVariable(&res); for (auto& x : args) PA_ClearVariable(&x);
            }
            return;
        default: return;
    }
}

extern "C" void PluginMain(PA_long32 s, PA_PluginParameters p) {
    @autoreleasepool {
        void** raw = (void**)p->fParameters;
        switch (s) {
            case kInitPlugin: case kDeinitPlugin: case kServerInitPlugin: case kServerDeinitPlugin: case kCreateProcess: case kCloseProcess:
                T("plugin selector %d main=%d proc=%d", s, NSThread.isMainThread, PA_GetCurrentProcessNumber()); return;
            case 1: areaEvent(p); return;
            case 2: PA_ReturnLong(p, PA_GetLongParameter(p, 1)); return;
            case 3: case 4: case 5: T("real %d in=%g", s, PA_GetDoubleParameter(p, 1)); PA_ReturnDouble(p, PA_GetDoubleParameter(p, 1)); return;
            case 6: { char b = *(char*)raw[0]; T("bool raw=%02x %02x %02x %02x", ((uint8_t*)raw[0])[0], ((uint8_t*)raw[0])[1], ((uint8_t*)raw[0])[2], ((uint8_t*)raw[0])[3]);
                void* slot = *(void**)p->fResult; T("bool result slot=%p -> %p", p->fResult, slot); if ((uintptr_t)slot > 0xffff) *(char*)slot = b; else *(char*)p->fResult = b; return; }
            case 7: T("boolL raw=%08x", PA_GetLongParameter(p, 1)); PA_ReturnLong(p, PA_GetLongParameter(p, 1)); return;
            case 8: retT(p, ns(PA_GetStringParameter(p, 1))); return;
            case 9: {
                PA_ObjectRef o = PA_GetObjectParameter(p, 1);
                NSMutableString* m = [NSMutableString string];
                if (!o) { retT(p, @"<null object>"); return; }
                for (NSString* k in @[ @"b", @"r", @"i", @"t", @"n", @"o", @"c", @"missing" ]) {
                    PA_Unistring key = mk(k);
                    PA_VariableKind kind = PA_GetObjectPropertyType(o, &key);
                    PA_Variable v = PA_GetObjectProperty(o, &key);
                    [m appendFormat:@"%@:type=%d,var=%d,err=%d ", k, kind, (int)(unsigned char)v.fType, PA_GetLastError()];
                    PA_DisposeUnistring(&key);
                }
                PA_Variable v{}; v.fType = (char)eVK_Object; v.uValue.fObject = o;
                PA_Variable keys{}; PA_Variable args[1] = {v};
                keys = PA_ExecuteCommandByID(1719, args, 1);  // OB Keys
                [m appendFormat:@"| OB Keys type=%d err=%d", (int)keys.fType, PA_GetLastError()];
                if (keys.fType == eVK_Collection) {
                    PA_CollectionRef kc = PA_GetCollectionVariable(keys);
                    for (int i = 0; i < PA_GetCollectionLength(kc); ++i) { PA_Variable e = PA_GetCollectionElement(kc, i); PA_Unistring u = PA_GetStringVariable(e); [m appendFormat:@" %@", ns(&u)]; }
                }
                retT(p, m); return;
            }
            case 10: {
                PA_ObjectRef o = PA_CreateObject();
                setProp(o, @"title", vText(@"東京🎬")); setProp(o, @"duration", vReal(83.42)); setProp(o, @"live", vBool(true));
                setProp(o, @"hardwareDecoding", vNull()); T("set null err=%d", PA_GetLastError());
                setProp(o, @"raw", vColl(makeColl()));
                PA_ReturnObject(p, o); return;
            }
            case 11: PA_ReturnCollection(p, makeColl()); return;
            case 12: { NSData* d = png(); PA_ReturnPicture(p, PA_CreatePicture((void*)d.bytes, (PA_long32)d.length)); return; }
            case 13: {
                NSMutableString* m = [NSMutableString string];
                for (int i = 0; i < 6; ++i) [m appendFormat:@"%p ", raw[i]];
                [m appendFormat:@"| L=%d R=%g L3=%d L4=%d T=%p J=%p | thread main=%d proc=%d", raw[0] ? *(int*)raw[0] : -999, raw[1] ? *(double*)raw[1] : -999.0,
                    raw[2] ? *(int*)raw[2] : -999, raw[3] ? *(int*)raw[3] : -999, raw[4] ? (void*)((PA_Unistring*)raw[4])->fString : nullptr, raw[5] ? *(void**)raw[5] : nullptr, NSThread.isMainThread, PA_GetCurrentProcessNumber()];
                for (int i = 0; i < 6; ++i) { [m appendFormat:@"\n   slot%d:", i + 1]; for (int k = -16; k < 20; ++k) [m appendFormat:@"%s%02x", k == 0 ? " | " : " ", ((uint8_t*)raw[i])[k]]; }
                retT(p, m); return;
            }
            case 15: { NSString* f = ns(PA_GetStringParameter(p, 1)); if (FILE* x = std::fopen(f.UTF8String, "w")) gTrace = x; PA_ReturnLong(p, 0); return; }
        }
        if (s == 24) {  // capture a visible window of this process: 0 the frontmost large one, 1 the plug-in's fullscreen window
            int which = PA_GetLongParameter(p, 1); NSString* path = ns(PA_GetStringParameter(p, 2));
            __block NSMutableString* m = [NSMutableString string];
            onMain(^{
                [CATransaction flush];
                NSWindow* pick = nil;
                for (NSWindow* w in NSApp.orderedWindows) { bool full = [NSStringFromClass(w.class) containsString:@"VIDFullscreen"]; if (w.visible && w.frame.size.width > 300 && full == (which == 1) && !pick) pick = w; }
                if (which >= 1000) {  // a key press delivered to this process's window only: 1000 + key code; 2000 + for the fullscreen window
                    bool toFull = which >= 2000; NSWindow* target = nil;
                    for (NSWindow* w in NSApp.orderedWindows) if (w.visible && w.frame.size.width > 300 && [NSStringFromClass(w.class) containsString:@"VIDFullscreen"] == toFull && !target) target = w;
                    for (NSEventType type : {NSEventTypeKeyDown, NSEventTypeKeyUp})
                        [target sendEvent:[NSEvent keyEventWithType:type location:NSZeroPoint modifierFlags:0 timestamp:NSProcessInfo.processInfo.systemUptime windowNumber:target.windowNumber context:nil
                            characters:path charactersIgnoringModifiers:path isARepeat:NO keyCode:(unsigned short)(which % 1000)]];
                    [m appendFormat:@"key %d to %@ responder %@", which % 1000, NSStringFromClass(target.class), NSStringFromClass(target.firstResponder.class)];
                    return;
                }
                [m appendFormat:@"%@ key=%d scale=%.1f vidviews=", NSStringFromClass(pick.class), pick.keyWindow, pick.backingScaleFactor];
                int roots = 0; for (NSWindow* w in NSApp.windows) for (NSView* v in w.contentView.subviews) if ([NSStringFromClass(v.class) isEqual:@"VIDRootView"]) ++roots;
                [m appendFormat:@"%d", roots];
                if (!path.length || !pick) return;
                using Fn = CGImageRef (*)(CGRect, uint32_t, CGWindowID, uint32_t);
                static Fn fn = (Fn)dlsym(RTLD_DEFAULT, "CGWindowListCreateImage");
                CGImageRef img = fn ? fn(CGRectNull, kCGWindowListOptionIncludingWindow, (CGWindowID)pick.windowNumber, kCGWindowImageBoundsIgnoreFraming) : nullptr;
                if (img) { NSBitmapImageRep* rep = [[NSBitmapImageRep alloc] initWithCGImage:img]; [[rep representationUsingType:NSBitmapImageFileTypePNG properties:@{}] writeToFile:path atomically:YES]; 
                    // Look for the burned-in 12-bit frame number: the first row that reads as 12 clean black or white cells inside a picture.
                    [m appendFormat:@" saved %ldx%ld", (long)rep.pixelsWide, (long)rep.pixelsHigh];
                    CGImageRelease(img); }
            });
            retT(p, m); return;
        }
        if (s == 22 || s == 23) {  // typed-variable parameters: documented PA_GetVariableParameter / PA_GetVariableKind
            PA_Variable v = PA_GetVariableParameter(p, 2); int k = PA_GetVariableKind(v);
            retT(p, [NSString stringWithFormat:@"kind=%d real=%g long=%d", k, k == eVK_Real ? PA_GetRealVariable(v) : -1.0, k == eVK_Longint ? PA_GetLongintVariable(v) : -1]); return;
        }
        // commands on an area
        int id = PA_GetLongParameter(p, 1);
        auto it = gAreas.find(id);
        if (it == gAreas.end()) { if (s == 16 || s == 20) retT(p, @"no area"); else PA_ReturnLong(p, 1); return; }
        Area* a = it->second;
        T("command %d area=%d main=%d proc=%d ownerproc=%d", s, id, NSThread.isMainThread, PA_GetCurrentProcessNumber(), a->proc);
        switch (s) {
            case 14: a->method = ns(PA_GetStringParameter(p, 2)).UTF8String; a->idle = 0; PA_ReturnLong(p, 0); return;
            case 16: {
                T("routes %s", windowRoutes(gPropsWindow[id]).UTF8String);
                __block NSMutableString* m = [NSMutableString string];
                onMain(^{ for (NSWindow* w in NSApp.windows) if (w.visible) { [m appendFormat:@"WINDOW %p %@ '%@' scale=%.1f first=%@ content=%@\n", w, NSStringFromClass(w.class), w.title, w.backingScaleFactor, NSStringFromClass(w.firstResponder.class), NSStringFromRect(w.contentView.frame)]; dumpView(w.contentView, 1, m); } });
                retT(p, m); return;
            }
            case 17: {
                NSString* path = ns(PA_GetStringParameter(p, 2));
                onMain(^{
                    NSWindow* w = nil; for (NSWindow* x in NSApp.windows) if ((__bridge void*)x == gPropsWindow[id]) w = x; if (!w) return;
                    a->window = w;
                    a->clip = [[ProbeView alloc] initWithFrame:NSMakeRect(0, 0, 10, 10)];
                    a->clip.wantsLayer = YES; a->clip.layer.masksToBounds = YES; a->clip.layer.backgroundColor = NSColor.blackColor.CGColor;
                    a->player = [AVPlayer playerWithURL:[NSURL fileURLWithPath:path]];
                    a->layer = [AVPlayerLayer playerLayerWithPlayer:a->player];
                    [a->clip.layer addSublayer:a->layer];
                    ProbeView* box = objc_getAssociatedObject(w, &kContainer);
                    if (!box) { box = [[ProbeView alloc] initWithFrame:w.contentView.bounds]; box.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
                        box.wantsLayer = YES; [w.contentView addSubview:box]; objc_setAssociatedObject(w, &kContainer, box, OBJC_ASSOCIATION_RETAIN); }
                    [box addSubview:a->clip];
                    layout(a);
                    [a->player play];
                });
                PA_ReturnLong(p, 0); return;
            }
            case 18: {
                NSString* path = ns(PA_GetStringParameter(p, 2));
                __block int err = 1;
                onMain(^{
                    [CATransaction flush];
// Own-window capture needs no screen recording permission; the SDK header hides the symbol.
                    using Fn = CGImageRef (*)(CGRect, uint32_t, CGWindowID, uint32_t);
                    static Fn fn = (Fn)dlsym(RTLD_DEFAULT, "CGWindowListCreateImage");
                    CGImageRef img = fn ? fn(CGRectNull, kCGWindowListOptionIncludingWindow, (CGWindowID)a->window.windowNumber, kCGWindowImageBoundsIgnoreFraming) : nullptr;
                    if (img) { NSBitmapImageRep* rep = [[NSBitmapImageRep alloc] initWithCGImage:img];
                        err = [[rep representationUsingType:NSBitmapImageFileTypePNG properties:@{}] writeToFile:path atomically:YES] ? 0 : 2; CGImageRelease(img); }
                });
                PA_ReturnLong(p, err); return;
            }
            case 19: a->visible = PA_GetLongParameter(p, 2) != 0; onMain(^{ layout(a); }); PA_ReturnLong(p, 0); return;
            case 20: {
                __block NSString* m = @"";
                onMain(^{ m = [NSString stringWithFormat:@"time=%.3f tcs=%ld ready=%d rect=%d,%d,%d,%d clip=%@ hidden=%d win=%p", CMTimeGetSeconds(a->player.currentTime), (long)a->player.timeControlStatus,
                    a->layer.readyForDisplay, a->rect.fLeft, a->rect.fTop, a->rect.fRight, a->rect.fBottom, NSStringFromRect(a->clip.frame), a->clip.hidden, a->window]; });
                retT(p, m); return;
            }
            case 21: {
                int what = PA_GetLongParameter(p, 2);
                onMain(^{
                    if (what == 1) [a->window miniaturize:nil]; else if (what == 2) [a->window deminiaturize:nil];
                    else if (what >= 10) {  // a wheel event inside the subform, delivered only to this window
                        CGEventRef e = CGEventCreateScrollWheelEvent(nullptr, kCGScrollEventUnitPixel, 1, -(what - 10));
                        NSPoint sp = [a->window convertPointToScreen:NSMakePoint(560, 160)];
                        CGEventSetLocation(e, CGPointMake(sp.x, NSScreen.screens[0].frame.size.height - sp.y));
                        CGEventSetIntegerValueField(e, kCGMouseEventWindowUnderMousePointer, a->window.windowNumber);
                        NSEvent* n = nil;
                        CGEventSetIntegerValueField(e, (CGEventField)92, a->window.windowNumber); n = [NSEvent eventWithCGEvent:e]; CFRelease(e);
                        T("wheel window=%p loc=%s", n.window, NSStringFromPoint(n.locationInWindow).UTF8String); [NSApp sendEvent:n];
                    }
                });
                PA_ReturnLong(p, 0); return;
            }
            default: PA_ReturnLong(p, 11); return;
        }
    }
}
