// Generated from commands.json by tools/gen_bindings.py. Do not edit.
#pragma once
#include <cstdint>

namespace vid::cmd {

enum Selector : int32_t {
    AreaEvents = 1,
    NewOffscreenArea = 2,
    DeleteOffscreenArea = 3,
    SetSource = 4,
    Clear = 5,
    GetSource = 6,
    ProbeFile = 7,
    GetMediaInfo = 8,
    GetCapabilities = 9,
    GetVersion = 10,
    Play = 11,
    Pause = 12,
    Stop = 13,
    Seek = 14,
    GetTime = 15,
    GetDuration = 16,
    StepFrame = 17,
    SetRate = 18,
    GetRate = 19,
    SetLoop = 20,
    GetLoop = 21,
    SetRange = 22,
    ClearRange = 23,
    GetState = 24,
    GetBufferedEnd = 25,
    SetVolume = 26,
    GetVolume = 27,
    SetMuted = 28,
    GetMuted = 29,
    SetDisplayMode = 30,
    GetDisplayMode = 31,
    SetBackgroundColor = 32,
    SetFullscreen = 33,
    GetFullscreen = 34,
    GetTracks = 35,
    SelectTrack = 36,
    GetSelectedTrack = 37,
    SetSubtitlesVisible = 38,
    GetSubtitlesVisible = 39,
    GetChapters = 40,
    SeekToChapter = 41,
    GetTags = 42,
    GetFileTags = 43,
    GetArtwork = 44,
    GetPicture = 45,
    GetFilePicture = 46,
    CaptureToFile = 47,
    SetEventMethod = 48,
    GetEventMethod = 49,
    GetLastError = 50,
    GetErrorText = 51,
};

// Parameter types, in order: I Integer, R Real, B Boolean, T Text, O Object.
inline constexpr const char* kParams[] = {
    "",
    "I",
    "ITO",
    "I",
    "I",
    "TO",
    "I",
    "",
    "",
    "IR",
    "I",
    "I",
    "IRR",
    "I",
    "I",
    "II",
    "IR",
    "I",
    "IB",
    "I",
    "IRR",
    "I",
    "I",
    "I",
    "IR",
    "I",
    "IB",
    "I",
    "II",
    "I",
    "II",
    "IB",
    "I",
    "I",
    "III",
    "II",
    "IB",
    "I",
    "I",
    "II",
    "I",
    "T",
    "I",
    "IRII",
    "TRII",
    "ITRT",
    "ITR",
    "I",
    "I",
    "I",
};

enum class Scope : uint8_t { None, Form, Offscreen, Any };
struct Info { const char* name; char returns; Scope scope; uint8_t params; };

// Indexed by selector - 2.
inline constexpr Info kCommands[] = {
    {"VID New offscreen area", 'I', Scope::None, 0},
    {"VID DELETE OFFSCREEN AREA", 'E', Scope::Offscreen, 1},
    {"VID SET SOURCE", 'E', Scope::Any, 3},
    {"VID CLEAR", 'E', Scope::Any, 1},
    {"VID Get source", 'T', Scope::Any, 1},
    {"VID Probe file", 'O', Scope::None, 2},
    {"VID Get media info", 'O', Scope::Any, 1},
    {"VID Get capabilities", 'O', Scope::None, 0},
    {"VID Get version", 'T', Scope::None, 0},
    {"VID PLAY", 'E', Scope::Form, 2},
    {"VID PAUSE", 'E', Scope::Form, 1},
    {"VID STOP", 'E', Scope::Form, 1},
    {"VID SEEK", 'E', Scope::Any, 3},
    {"VID Get time", 'R', Scope::Any, 1},
    {"VID Get duration", 'R', Scope::Any, 1},
    {"VID STEP FRAME", 'E', Scope::Any, 2},
    {"VID SET RATE", 'E', Scope::Form, 2},
    {"VID Get rate", 'R', Scope::Form, 1},
    {"VID SET LOOP", 'E', Scope::Form, 2},
    {"VID Get loop", 'B', Scope::Form, 1},
    {"VID SET RANGE", 'E', Scope::Form, 3},
    {"VID CLEAR RANGE", 'E', Scope::Form, 1},
    {"VID Get state", 'I', Scope::Any, 1},
    {"VID Get buffered end", 'R', Scope::Any, 1},
    {"VID SET VOLUME", 'E', Scope::Form, 2},
    {"VID Get volume", 'R', Scope::Form, 1},
    {"VID SET MUTED", 'E', Scope::Form, 2},
    {"VID Get muted", 'B', Scope::Form, 1},
    {"VID SET DISPLAY MODE", 'E', Scope::Form, 2},
    {"VID Get display mode", 'I', Scope::Form, 1},
    {"VID SET BACKGROUND COLOR", 'E', Scope::Form, 2},
    {"VID SET FULLSCREEN", 'E', Scope::Form, 2},
    {"VID Get fullscreen", 'B', Scope::Form, 1},
    {"VID Get tracks", 'C', Scope::Any, 1},
    {"VID SELECT TRACK", 'E', Scope::Any, 3},
    {"VID Get selected track", 'I', Scope::Any, 2},
    {"VID SET SUBTITLES VISIBLE", 'E', Scope::Form, 2},
    {"VID Get subtitles visible", 'B', Scope::Form, 1},
    {"VID Get chapters", 'C', Scope::Any, 1},
    {"VID SEEK TO CHAPTER", 'E', Scope::Any, 2},
    {"VID Get tags", 'O', Scope::Any, 1},
    {"VID Get file tags", 'O', Scope::None, 1},
    {"VID Get artwork", 'P', Scope::Any, 1},
    {"VID Get picture", 'P', Scope::Any, 4},
    {"VID Get file picture", 'P', Scope::None, 4},
    {"VID CAPTURE TO FILE", 'E', Scope::Any, 4},
    {"VID SET EVENT METHOD", 'E', Scope::Form, 3},
    {"VID Get event method", 'T', Scope::Form, 1},
    {"VID Get last error", 'O', Scope::Any, 1},
    {"VID Get error text", 'T', Scope::None, 1},
};

// X-macro over every command; the dispatch table does not link unless each one is implemented.
#define VID_COMMANDS(X) \
    X(NewOffscreenArea) \
    X(DeleteOffscreenArea) \
    X(SetSource) \
    X(Clear) \
    X(GetSource) \
    X(ProbeFile) \
    X(GetMediaInfo) \
    X(GetCapabilities) \
    X(GetVersion) \
    X(Play) \
    X(Pause) \
    X(Stop) \
    X(Seek) \
    X(GetTime) \
    X(GetDuration) \
    X(StepFrame) \
    X(SetRate) \
    X(GetRate) \
    X(SetLoop) \
    X(GetLoop) \
    X(SetRange) \
    X(ClearRange) \
    X(GetState) \
    X(GetBufferedEnd) \
    X(SetVolume) \
    X(GetVolume) \
    X(SetMuted) \
    X(GetMuted) \
    X(SetDisplayMode) \
    X(GetDisplayMode) \
    X(SetBackgroundColor) \
    X(SetFullscreen) \
    X(GetFullscreen) \
    X(GetTracks) \
    X(SelectTrack) \
    X(GetSelectedTrack) \
    X(SetSubtitlesVisible) \
    X(GetSubtitlesVisible) \
    X(GetChapters) \
    X(SeekToChapter) \
    X(GetTags) \
    X(GetFileTags) \
    X(GetArtwork) \
    X(GetPicture) \
    X(GetFilePicture) \
    X(CaptureToFile) \
    X(SetEventMethod) \
    X(GetEventMethod) \
    X(GetLastError) \
    X(GetErrorText) \

}  // namespace vid::cmd
