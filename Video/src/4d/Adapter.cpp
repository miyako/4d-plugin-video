// The only file that touches 4D values: entry point, conversions, area events and callback delivery.
#include <atomic>
#include <cstring>
#include <thread>
#include <unordered_map>

#include "../core/Engine.h"
#include "Commands.gen.h"
#include "Host.h"

using namespace vid;

// --- Text ------------------------------------------------------------------------------------------

static std::u16string toUtf16(const std::string& s) {
    std::u16string out;
    out.reserve(s.size());
    for (size_t i = 0; i < s.size();) {
        auto b = (unsigned char)s[i];
        int n = b < 0x80 ? 1 : b >= 0xC2 && b < 0xE0 ? 2 : b >= 0xE0 && b < 0xF0 ? 3 : b >= 0xF0 && b < 0xF5 ? 4 : 0;
        uint32_t c = n == 1 ? b : n ? b & (0xFFu >> (n + 1)) : 0xFFFD;
        bool ok = n && i + size_t(n) <= s.size();
        for (int k = 1; ok && k < n; ++k) { auto x = (unsigned char)s[i + size_t(k)]; ok = (x & 0xC0) == 0x80; c = c << 6 | (x & 0x3F); }
        if (!ok || (c >= 0xD800 && c < 0xE000) || c > 0x10FFFF) { out += char16_t(0xFFFD); ++i; continue; }
        i += size_t(n);
        if (c >= 0x10000) { c -= 0x10000; out += char16_t(0xD800 + (c >> 10)); out += char16_t(0xDC00 + (c & 0x3FF)); }
        else if (c) out += char16_t(c);  // 4D text ends at a NUL
    }
    return out;
}

static std::string toUtf8(const PA_Unichar* s, size_t n) {
    std::string out;
    for (size_t i = 0; i < n; ++i) {
        uint32_t c = uint16_t(s[i]);
        if (c >= 0xD800 && c < 0xDC00 && i + 1 < n && uint16_t(s[i + 1]) >= 0xDC00 && uint16_t(s[i + 1]) < 0xE000) c = 0x10000 + ((c - 0xD800) << 10) + (uint16_t(s[++i]) - 0xDC00);
        else if (c >= 0xD800 && c < 0xE000) c = 0xFFFD;
        if (c < 0x80) out += char(c);
        else if (c < 0x800) { out += char(0xC0 | c >> 6); out += char(0x80 | (c & 63)); }
        else if (c < 0x10000) { out += char(0xE0 | c >> 12); out += char(0x80 | (c >> 6 & 63)); out += char(0x80 | (c & 63)); }
        else { out += char(0xF0 | c >> 18); out += char(0x80 | (c >> 12 & 63)); out += char(0x80 | (c >> 6 & 63)); out += char(0x80 | (c & 63)); }
    }
    return out;
}
static std::string toUtf8(PA_Unistring* u) { return u && u->fString ? toUtf8(u->fString, size_t(u->fLength)) : std::string(); }

struct Name {  // a temporary 4D string
    PA_Unistring u;
    explicit Name(const std::string& s) { auto t = toUtf16(s); u = PA_CreateUnistring(reinterpret_cast<PA_Unichar*>(t.data())); }
    ~Name() { PA_DisposeUnistring(&u); }
    Name(const Name&) = delete;
};

// --- Values ----------------------------------------------------------------------------------------

static PA_ObjectRef makeObject(const Object& o);
static PA_CollectionRef makeCollection(const Array& a);

static PA_Variable makeVariable(const Value& v) {
    PA_Variable out{};
    if (auto b = std::get_if<bool>(&v.v)) { out = PA_CreateVariable(eVK_Boolean); PA_SetBooleanVariable(&out, *b); }
    else if (auto d = std::get_if<double>(&v.v)) { out = PA_CreateVariable(eVK_Real); PA_SetRealVariable(&out, *d); }
    else if (auto s = std::get_if<std::string>(&v.v)) { out = PA_CreateVariable(eVK_Unistring); auto t = toUtf16(*s); PA_Unistring u = PA_CreateUnistring(reinterpret_cast<PA_Unichar*>(t.data())); PA_SetStringVariable(&out, &u); }
    else if (auto o = std::get_if<std::shared_ptr<Object>>(&v.v)) { out = PA_CreateVariable(eVK_Object); PA_SetObjectVariable(&out, makeObject(**o)); }
    else if (auto a = std::get_if<std::shared_ptr<Array>>(&v.v)) { out = PA_CreateVariable(eVK_Collection); PA_SetCollectionVariable(&out, makeCollection(**a)); }
    else out.fType = char(eVK_Null);
    return out;  // ownership passes to the object, collection or call that receives it
}
static PA_ObjectRef makeObject(const Object& o) {
    PA_ObjectRef r = PA_CreateObject();
    for (auto& [k, v] : o) { Name key(k); PA_SetObjectProperty(r, &key.u, makeVariable(v)); }
    return r;
}
static PA_CollectionRef makeCollection(const Array& a) {
    PA_CollectionRef r = PA_CreateCollection();
    for (size_t i = 0; i < a.size(); ++i) PA_SetCollectionElement(r, PA_long32(i), makeVariable(a[i]));
    return r;
}

// OB Get type. The SDK's PA_GetObjectPropertyType passes uninitialized variables; a stray filler byte then makes 4D take them for
// operators, which crashes 4D 21.2 on Windows.
static PA_VariableKind kindOf(PA_ObjectRef o, PA_Unistring* key) {
    PA_Variable args[2] = {};
    PA_SetObjectVariable(&args[0], o);
    PA_SetStringVariable(&args[1], key);
    return PA_VariableKind(PA_GetLongintVariable(PA_ExecuteCommandByID(1230, args, 2)));
}

// Option objects are flat. Any other value type becomes an empty Array, which the core rejects.
static Object readObject(PA_ObjectRef o) {
    Object out;
    PA_Variable in{};
    in.fType = char(eVK_Object);
    in.uValue.fObject = o;  // borrowed
    PA_Variable args[1] = {in};
    PA_Variable keys = PA_ExecuteCommandByID(1719, args, 1);  // OB Keys
    if (PA_GetVariableKind(keys) == eVK_Collection) {
        PA_CollectionRef c = PA_GetCollectionVariable(keys);
        for (PA_long32 i = 0, n = PA_GetCollectionLength(c); i < n; ++i) {
            PA_Variable k = PA_GetCollectionElement(c, i);
            PA_Unistring key = PA_GetStringVariable(k);
            std::string name = toUtf8(&key);
            Value v = Array{};
            switch (kindOf(o, &key)) {
                case eVK_Boolean: { PA_Variable x = PA_GetObjectProperty(o, &key); v = PA_GetBooleanVariable(x) != 0; break; }
                case eVK_Real: case eVK_Longint: case eVK_Integer: {
                    PA_Variable x = PA_GetObjectProperty(o, &key);
                    v = PA_GetVariableKind(x) == eVK_Real ? PA_GetRealVariable(x) : double(PA_GetLongintVariable(x));
                    break;
                }
                default: break;
            }
            out.push_back({name, v});
        }
    }
    PA_ClearVariable(&keys);
    return out;
}

// --- Commands --------------------------------------------------------------------------------------

static Engine* gEngine = nullptr;
static std::once_flag gOnce;
static Engine& engine() {
    std::call_once(gOnce, [] {
        host::pinModule();
        gEngine = new Engine({host::createBackend(), std::make_shared<WorkPool>(), [] { return std::chrono::duration<double>(SteadyClock::now().time_since_epoch()).count(); }});
    });
    return *gEngine;  // never deleted: shutdown() stops it, and late OS notifications find only expired references
}

static void command(PA_long32 selector, PA_PluginParameters p) {
    const cmd::Info& info = cmd::kCommands[selector - 2];
    std::vector<Arg> args(info.params);
    for (short i = 0; i < info.params; ++i) {
        Arg& a = args[size_t(i)];
        switch (cmd::kParams[selector - 2][i]) {
            case 'I': a.number = PA_GetLongParameter(p, short(i + 1)); break;
            case 'R': a.number = PA_GetDoubleParameter(p, short(i + 1)); break;
            case 'B': a.flag = *static_cast<char*>(reinterpret_cast<void**>(p->fParameters)[i]) != 0; break;
            case 'T': a.text = toUtf8(PA_GetStringParameter(p, short(i + 1))); break;
            case 'O': if (PA_ObjectRef o = PA_GetObjectParameter(p, short(i + 1))) a.object = readObject(o); break;
            default: break;
        }
    }
    Result r = engine().call(PA_GetCurrentProcessNumber(), selector, args);
    auto number = [&] { auto d = std::get_if<double>(&r.value.v); return d ? *d : 0.0; };
    switch (info.returns) {
        case 'R': PA_ReturnDouble(p, number()); break;
        case 'T': { auto t = toUtf16(std::get<std::string>(r.value.v)); PA_ReturnString(p, reinterpret_cast<PA_Unichar*>(t.data())); break; }
        case 'O': PA_ReturnObject(p, makeObject(*std::get<std::shared_ptr<Object>>(r.value.v))); break;
        case 'C': PA_ReturnCollection(p, makeCollection(*std::get<std::shared_ptr<Array>>(r.value.v))); break;
        case 'P': {
            if (r.picture.empty() && r.image.width) engine().env().backend->encode(r.image, false, r.picture);
            if (!r.picture.empty()) PA_ReturnPicture(p, PA_CreatePicture(r.picture.data(), PA_long32(r.picture.size())));
            break;
        }
        default: PA_ReturnLong(p, PA_long32(number())); break;  // E, I and B
    }
}

// --- Areas -----------------------------------------------------------------------------------------

struct Area {
    std::shared_ptr<Session> session;
    std::shared_ptr<IPlayer> player;
    void* window = nullptr;
    double scale = 1;
    PA_Rect rect{};
    RectD inner{};  // visible part of the containing (sub)form, in window coordinates
    short page = 0;
    bool shown = true;
    std::string name;
    std::thread::id owner = std::this_thread::get_id();
    std::atomic<bool> stale{false};  // drawn by another thread; the owner still has to place the surface
};
static std::mutex gAreasMutex;
static std::unordered_map<int32_t, std::shared_ptr<Area>> gAreas;  // only the owning 4D process changes an Area; see eAE_Update

static std::shared_ptr<Area> areaOf(PA_PluginParameters p) {
    std::lock_guard<std::mutex> l(gAreasMutex);
    auto it = gAreas.find(int32_t(reinterpret_cast<intptr_t>(PA_GetAreaReference(p))));
    return it == gAreas.end() ? nullptr : it->second;
}

static PA_Event* rawEvent(PA_PluginParameters p) { return reinterpret_cast<PA_Event**>(p->fParameters)[0]; }

// 4D's drawing port does not reveal how a subform clips its content. Commands run from an area event refer to the form that
// holds the area, so the object's form coordinates and the container size give the visible rectangle.
static void readClip(PA_PluginParameters p, Area& a) {
    a.inner = {};
    PA_Unistring* object = PA_GetAreaObjectName(p);
    if (!object || !object->fString) return;
    PA_Variable c[6];
    c[0] = PA_CreateVariable(eVK_Longint);
    PA_SetOperationVariable(&c[0], '*');
    c[1] = makeVariable(toUtf8(object));
    for (int i = 2; i < 6; ++i) c[i] = PA_CreateVariable(eVK_Longint);
    PA_Variable r = PA_ExecuteCommandByID(663, c, 6);  // OBJECT GET COORDINATES
    bool ok = PA_GetLastError() == eER_NoErr;
    PA_ClearVariable(&r);
    PA_Variable s[2] = {PA_CreateVariable(eVK_Longint), PA_CreateVariable(eVK_Longint)};
    r = PA_ExecuteCommandByID(1148, s, 2);  // OBJECT GET SUBFORM CONTAINER SIZE
    ok = ok && PA_GetLastError() == eER_NoErr;
    PA_ClearVariable(&r);
    if (ok) a.inner = {double(a.rect.fLeft - PA_GetLongintVariable(c[2])), double(a.rect.fTop - PA_GetLongintVariable(c[3])), double(PA_GetLongintVariable(s[0])), double(PA_GetLongintVariable(s[1]))};
    PA_ClearVariable(&c[1]);
}

static void layout(Area& a) {
    double l = a.rect.fLeft, t = a.rect.fTop, r = a.rect.fRight, b = a.rect.fBottom;
    Layout out;
    double k = a.scale;
    out.area = {l * k, t * k, std::max(0.0, r - l) * k, std::max(0.0, b - t) * k};
    if (a.inner.w > 0 && a.inner.h > 0) {
        l = std::max(l, a.inner.x); t = std::max(t, a.inner.y);
        r = std::min(r, a.inner.x + a.inner.w); b = std::min(b, a.inner.y + a.inner.h);
    }
    out.visible = {l * k, t * k, std::max(0.0, r - l) * k, std::max(0.0, b - t) * k};
    out.shown = a.shown && out.visible.w > 0 && out.visible.h > 0;
    a.session->setLayout(out);
}

static Settings readProperties(const PA_PluginProperties* p) {
    if (!p || !p->fAdvancedProperties || p->fAdvancedPropertiesSize <= 0) return {};
    std::string text(static_cast<const char*>(p->fAdvancedProperties), size_t(p->fAdvancedPropertiesSize));
    if (text.size() > 1 && text[1] == 0) text = toUtf8(reinterpret_cast<const PA_Unichar*>(p->fAdvancedProperties), size_t(p->fAdvancedPropertiesSize) / 2);
    text.erase(std::find(text.begin(), text.end(), '\0'), text.end());
    Value v;
    if (parseJson(text, v)) if (auto o = std::get_if<std::shared_ptr<Object>>(&v.v)) return Engine::settingsFromProperties(**o);
    return {};
}

static void create(PA_PluginParameters p) {
    if (PA_GetAreaReference(p)) return;  // a form area sends two initialization events
    // Read directly: PA_GetPluginProperties also marks the event as handled, which stops later mouse events.
    auto* props = reinterpret_cast<PA_PluginProperties*>(rawEvent(p)->fMessage);
    if (props && props->fPrintingMode) return;  // a print instance has no session, sound or decoding
    auto a = std::make_shared<Area>();
    a->session = engine().open(PA_GetCurrentProcessNumber(), false, readProperties(props));
    if (!a->session) return;
    a->rect = PA_GetAreaRect(p);
    a->page = props ? props->fPage : 0;
    PA_Unistring* name = PA_GetAreaObjectName(p);
    a->name = toUtf8(name);
    if (props) a->window = host::window(*props);
    if (a->window) {
        a->scale = host::scale(a->window);
        a->session->attachSurface(engine().env().backend->createSurface(a->window, a->session, a->session->player()));
    }
    {
        std::lock_guard<std::mutex> l(gAreasMutex);
        gAreas[a->session->id] = a;
    }
    PA_SetAreaReference(p, reinterpret_cast<void*>(intptr_t(a->session->id)));
}

static void destroy(PA_PluginParameters p) {
    auto token = int32_t(reinterpret_cast<intptr_t>(PA_GetAreaReference(p)));
    PA_SetAreaReference(p, nullptr);
    if (!token) return;
    {
        std::lock_guard<std::mutex> l(gAreasMutex);
        gAreas.erase(token);
    }
    engine().close(token);
}

static void deliver(const std::shared_ptr<Area>& a) {
    for (auto& [key, shift] : a->session->takeKeys()) engine().key(*a->session, key, shift);
    int32_t token = a->session->id;
    a->session->drain([token](const std::string& method, const Event& e) {
        auto name = toUtf16(method);
        PA_long32 id = PA_GetMethodID(reinterpret_cast<PA_Unichar*>(name.data()));
        if (!id) return false;
        PA_Variable args[3] = {PA_CreateVariable(eVK_Longint), makeVariable(e.name), makeVariable(e.info)};
        PA_SetLongintVariable(&args[0], token);
        PA_Variable r = PA_ExecuteMethodByID(id, args, 3);
        PA_ClearVariable(&r);
        for (auto& x : args) PA_ClearVariable(&x);
        return true;
    });
}

static bool keyDown(PA_PluginParameters p, Area& a) {
    PA_Unichar c = 0;
    PA_KeyCode code{};
    char alt = 0, ctrl = 0, shift = 0;
    PA_GetKey(p, &c, &code, &alt, &ctrl, &shift);
    if (alt || ctrl) return false;
    if (code == KEY_TAB) { if (shift) PA_GotoPreviousField(p); else PA_GotoNextField(p); return true; }
    if (code == KEY_LEFT) return engine().key(*a.session, Key::Left, shift);
    if (code == KEY_RIGHT) return engine().key(*a.session, Key::Right, shift);
    if (c == ' ') return engine().key(*a.session, Key::Space, shift);
    if (c == 'f' || c == 'F') return engine().key(*a.session, Key::F, shift);
    if (c == 'm' || c == 'M') return engine().key(*a.session, Key::M, shift);
    return false;
}

// One local file, as 4D itself reads it from the drag pasteboard.
static std::string droppedFile(int index) {
    PA_Variable n = PA_CreateVariable(eVK_Longint);
    PA_SetLongintVariable(&n, index);
    PA_Variable r = PA_ExecuteCommandByID(976, &n, 1);  // Get file from pasteboard
    std::string path;
    if (PA_GetLastError() == eER_NoErr && PA_GetVariableKind(r) == eVK_Unistring) { PA_Unistring u = PA_GetStringVariable(r); path = toUtf8(&u); }
    PA_ClearVariable(&r);
    return path;
}

static void areaEvent(PA_PluginParameters p) {
    PA_AreaEvent event = PA_GetAreaEvent(p);
    switch (event) {
        case eAE_InitAdvancedProperties: case eAE_InitArea: create(p); return;
        case eAE_Deinit: destroy(p); return;
        case eAE_AreAdvancedPropertiesEditable: PA_SetAdvancedPropertiesEditable(p, 0); return;
        case eAE_DesignInit: return;
        case eAE_DesignUpdate: {
            PA_PluginProperties props{};
            PA_GetPluginProperties(p, &props);
            host::poster(host::drawingContext(p, &props), PA_GetAreaRect(p), PA_GetAreaPortBounds(p), toUtf8(PA_GetAreaObjectName(p)));
            PA_CustomizeDesignMode(p);  // drawn; otherwise 4D adds its generic plug-in icon
            return;
        }
        default: break;
    }
    auto a = areaOf(p);
    if (!a) {  // printing, or no token was left
        if (event == eAE_Update || event == eAE_PrintBand) {
            PA_PluginProperties props{};
            PA_GetPluginProperties(p, &props);
            host::poster(host::drawingContext(p, &props), PA_GetAreaRect(p), PA_GetAreaPortBounds(p), "");
        } else {
            PA_DontTakeEvent(p);
        }
        return;
    }
    switch (event) {
        case eAE_Idle: {
            PA_Rect r = PA_GetAreaRect(p);
            if (a->stale.exchange(false) || std::memcmp(&r, &a->rect, sizeof r)) { a->rect = r; readClip(p, *a); layout(*a); }
            deliver(a);
            return;
        }
        case eAE_Update: {
            PA_Rect r = PA_GetAreaRect(p);
            host::fill(host::drawingContext(p, nullptr), r, PA_GetAreaPortBounds(p), a->session->settings().background);
            // With Liquid Glass (4D 21 R5) 4D draws forms on the system main thread, outside the form's process: no 4D
            // command may run here and the area belongs to another thread. Its next idle event places the surface.
            if (std::this_thread::get_id() != a->owner) { a->stale = true; return; }
            a->rect = r;
            readClip(p, *a);
            layout(*a);
            return;
        }
        case eAE_Scroll:
            a->rect = PA_GetAreaRect(p);
            readClip(p, *a);
            layout(*a);
            return;
        case eAE_ShowHide: a->shown = PA_IsAreaVisible(p) != 0; layout(*a); return;
        case eAE_PageChange: {
            short from = 0, to = 0;
            PA_GetPageChange(p, &from, &to);
            a->shown = a->page == 0 || to == 0 || a->page == to;
            layout(*a);
            return;
        }
        case eAE_IsFocusable: PA_SetAreaFocusable(p, a->session->settings().keyboardControl); return;
        case eAE_Select: PA_AcceptSelect(p, a->session->settings().keyboardControl); return;
        case eAE_KeyDown: case eAE_AutoKey: if (!keyDown(p, *a)) PA_DontTakeEvent(p); return;
        case eAE_AllowDrop: PA_AllowDrop(p, a->session->settings().acceptFileDrop && !droppedFile(1).empty() && droppedFile(2).empty()); return;
        case eAE_Drop: { std::string path = droppedFile(1); if (!path.empty()) a->session->dropped(path); return; }
        case eAE_TestPrintSize: case eAE_GetPrintSize: case eAE_Cursor: case eAE_Deselect: case eAE_EndExecutionCycle: case eAE_UpdateEditCommands: return;
        default: PA_DontTakeEvent(p); return;
    }
}

// --- Entry point -----------------------------------------------------------------------------------

void PluginMain(PA_long32 selector, PA_PluginParameters p) {
    try {
        if (selector == cmd::AreaEvents) areaEvent(p);
        else if (selector >= 2 && size_t(selector - 2) < std::size(cmd::kCommands)) command(selector, p);
        else if (selector == kDeinitPlugin || selector == kServerDeinitPlugin) { if (gEngine) gEngine->shutdown(); }
        else if (selector == kCloseProcess) { if (gEngine) gEngine->processClosed(PA_GetCurrentProcessNumber()); }
    } catch (...) {
        // No exception may cross into 4D. Engine::call converts command failures; this is the last line of defence.
    }
}
