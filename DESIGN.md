# 4D Video — implementation specification

**Target:** `4d-plugin-Video` · **Area:** `Video` · **Commands:** `VID` · **Release:** 1.0

Build the conceptual successor to QT Container 1.2 (TN 06-17), not a QuickTime compatibility layer. A developer places a video area on a 4D form, binds a variable, and drives it from ordinary 4D controls. The same application can catalogue media and generate thumbnails on a worker without opening a window, changing playback or making sound.

This document is the standalone handoff. It supersedes the proposal sketches and archived inventory where they differ. **Start with Gate 0, not the command wrappers.** The design specifies required behavior; it does not claim that any host integration, codec, SDK capability or performance result has already been verified.

## 1. Product decisions

| Decision | Reason and consequence |
|---|---|
| AVFoundation on macOS; Media Foundation on Windows | Use system playback, audio clocks, decoders and GPU composition. Ship no media runtime. Accept differences in format coverage; measure and expose them. |
| One portable C++ core, two native adapters | State transitions, error codes, time units, metadata normalization and test expectations must not diverge. No native handles in the public API. |
| Native presentation, independent extraction | Never convert every playback frame to a 4D Picture. Never seek the visible player to make a thumbnail and then try to restore it. |
| 4D controls outside the video surface | No native controller mismatch or requirement to draw buttons over a child window. Supply a reusable component and accessible sample controls. |
| Named commands, structured results, Unicode | Keep form and offscreen workflows, not QuickTime ticks, selector numbers, parallel arrays, four-character-only tags or 8-bit volume. No `QT`, `VP`, `VD` or `VC` aliases. |
| Asynchronous form load; bounded synchronous helpers | A slow URL must not freeze a form. A batch worker must be able to process one file, read a result and dispose deterministically. |

**Required baseline on both desktop platforms:** local seekable SDR MP4 (H.264 8-bit 4:2:0 + AAC on machines with the native media components), MP3 with tags/art and PCM WAV. Include simultaneous independent areas, transport, A–B loop, display modes, fullscreen, events, metadata, current and timed capture, and headless file inspection. Support progressive HTTPS MP4 on desktop. Test macOS HLS live and VOD. Windows without Media Foundation must still load the plug-in and report an actionable failure.

**Conditional features:** additional containers/codecs, native subtitle and alternative track selection, chapters, reverse, high rates, precise stepping on unusual streams, HDR conversion and streaming capture. Implement where the backend provides the necessary information; return a documented error otherwise. No silent approximation. An unsupported result is not a substitute for implementing baseline behavior.

**Not in v1:** recording, editing, transcoding, camera input, playlists, Blob input, DRM playback, external subtitles, RTSP, casting, picture-in-picture, selectable audio devices, seamless looping, arbitrary backend options or a second player engine. No QuickTime installation, browser, standalone player process or hidden desktop window.

## 2. Gate 0 — prove the host contract first

Start from [4d-plugin-template](https://github.com/miyako/4d-plugin-template). Compare area lifecycle, graphics and packaging with [4d-plugin-4D-Chart](https://github.com/miyako/4d-plugin-4D-Chart). Pin template revision, SDK, compilers, supported 4D builds and OS deployment targets in `docs/GATE0-HOSTING.md`. Use the actual headers and examples; proposal event names and `PA_*` snippets are not binding API declarations.

Build a minimal plug-in and a real 4D test form on **both** platforms. Use one local numbered MP4 with sound, two areas on different pages, a scrolling container, a neighboring button, an overlapping object and a modal dialog. Only scaffolding, temporary test entry points and the following experiments precede production API work:

1. Identify the documented host window/view, area rectangle, visible region, backing scale, owner process, private data lifetime and bound variable mechanism. Record actual SDK symbols, selectors, event sequence, coordinate units and ownership. Never guess an `NSView` from a drawing port or treat a transient HDC as an HWND.
2. Install a clipped native surface. Play continuously without a 4D timer driving frames. Resize, scroll partially out of view, cover/uncover, hide/show, switch pages, minimize, restore, change monitors, toggle fullscreen and close during load and playback. Test Retina and non-Retina; Windows 100%, 150%, 200% and mixed DPI. Measure overlay behavior, focus, tab order, hit testing and recovery after device loss.
3. Prove the SDK can round-trip a signed 32-bit token, Unicode text, Boolean, optional arguments, Object with nested Collection, Collection return and PNG-backed Picture. Confirm who owns each result after return. Exercise interpreted and compiled methods. Verify name/selector limits, a callable event method on the owning 4D process and preemptive command declaration granularity.
4. Prove one worker can return a Picture without waiting on the form's UI thread or requiring a logged-in GUI. Test 4D Server separately. Record actual printing, preview and form screenshot behavior, including Windows Direct2D versus legacy printing if available.

**Exit:** commit the probe form, reproducible steps, recordings or annotated screenshots, and written decisions. Native hosting must not leave video over hidden pages, controls or unrelated windows. Audio must stop on close. If clipping fails, prototype a windowless latest-frame renderer in the 4D draw path and measure its cost. If it cannot meet the baseline, stop and report the failing case. Do not substitute a floating window, silently narrow the form layouts, or add a public render-mode switch. If Object/Collection support fails, propose a single JSON-text ABI with identical schemas and a component adapter **before** freezing selectors; never ship incompatible platform signatures.

### 2.1 Decisions from the macOS host proof

Evidence and status are in `docs/GATE0-HOSTING.md`. Gate 0 is **not** passed while 4D Server, printing and mixed displays are unverified, so selectors stay provisional. These findings override the text below where they differ:

- **Boolean results are Integer 0 or 1.** 4D 21.3 types a Boolean plug-in result as Real.
- **Omitted equals 0.** 4D passes 0 or empty for an omitted argument and nothing reveals it. So `SEEK` tolerance defaults to 0 (exact), `PLAY` rate 0 means the remembered speed, and the `SET EVENT METHOD` interval defaults to 0 (no `time` events).
- **`VID current time` (−1)** asks `Get picture` and `CAPTURE TO FILE` for the current frame. An omitted time is 0, the first frame.
- **Token:** read it with `OBJECT Get value("video")` in On Load. 4D does not fill an expression source such as `Form.video`.
- **Design properties** are the `customProperties` object of the form JSON.
- **Overlap:** native video draws above 4D objects that overlap the area.
- **Playing** is reported when the media clock moves, about 0.1 to 0.25 s after the request.
- **Windows** offers no chapters, subtitles, HLS, mirror flag or HDR stills through Media Foundation. They return error 11 or 4, or are documented as missing.

## 3. Code boundaries and ownership

```text
commands.json             public inventory, stable IDs, scopes and types
contracts/                result schemas and portable example fixtures
src/4d/                   entry point, area events, conversions, callback delivery
src/core/                 registry, session, transport, event queue, tags, errors
src/mac/                  Objective-C++ player, surface, inspector, extractor
src/win/                  C++ player, surface, inspector, extractor
tests/                    fake backend, contract tests, native integration tests
Component/                cs.VideoPlayer and controls
Samples/                  4D project, reproducible fixtures, capture references
docs/                     gate evidence, format matrix, English/Japanese manuals
```

Use the template's CMake and resource conventions. Keep the dependency direction `4D adapter → core → backend interfaces`; platform factories provide implementations. Only `src/4d` touches SDK values. Use RAII for native resources and explicit ownership for asynchronous operations. An exception must not cross a C, SDK or native callback boundary.

| Unit | Responsibilities |
|---|---|
| `AreaRegistry` | Map opaque tokens to strong session references. Under a short lock validate token and owner, acquire reference or remove entry, then unlock. Never call a backend, wait, destroy a player or invoke 4D under that lock. |
| `Session` | Serialize commands and completions; own settings, generation, operation IDs, transport intent, error, immutable snapshot and pending events. Enforce rules below once. |
| `IPlayer` | Open/cancel/close, play/pause, seek/step, apply speed/audio/track, publish clock, buffering, end and failure observations. No 4D types. |
| `ISurface` | Attach, re-layout, clip, show/hide, fullscreen, present, retain last presentation timestamp, detach. No media state machine. |
| `IInspector` / `IExtractor` | Independently read streams, tags, artwork and timestamped frames. Inputs are owned source descriptors, selected track, deadline and cancellation token. Return plain values or owned image bytes with actual timestamp. |
| `EventBridge` | Accept immutable notifications, coalesce, wake owner through a verified SDK mechanism, deliver outside locks. Never retain a `PA_PluginParameters` or borrowed form pointer across calls. |

### 3.1 Lifetime and concurrency

- Allocate positive signed 32-bit IDs for both area kinds from one namespace. Never cast pointers to integers. Do not reuse a token during the plug-in lifetime; fail allocation on exhaustion. Store the association in area private data. Verify how to publish it to the bound variable at Gate 0. A closed form's number cannot address another area.
- Form commands run only in the owning form process. 4D process affinity is distinct from OS UI-thread affinity. Route UI changes to the owning native thread. Workers never call 4D; copy inputs before scheduling and construct SDK results only on a permitted calling thread.
- Offscreen sessions have no view, HWND, audio output, callback or autonomous clock. They are silent inspection and frame cursors, not hidden players. Serialize operations per session; separate sessions can proceed concurrently. Keep inspection and capture independent of the main run loop. Use a bounded worker pool and cancelable queue; include queue time in deadlines.
- Every load, clear and teardown advances a 64-bit generation. Stamp operations with `(area, generation, operationId)`. Native callbacks hold weak references. Check generation on receipt, at commit and again before delivery. A new seek supersedes an outstanding one; do not label an old completion with the latest ID. For native events without request IDs, serialize one in flight and retain only the newest pending target.
- On close: mark closing and unregister first; invalidate generation and callback subscription; silence output, cancel work, detach observers and timers, exit fullscreen, detach the surface on its owner, release native objects after in-flight users finish. Never wait on work that needs the calling thread. On plug-in unload stop admission, quiesce callbacks/workers before unloading code and balance platform initialization. No detached thread may outlive the module.

### 3.2 Native implementations

**macOS.** Use AVURLAsset with asynchronous key loading, AVPlayerItem and AVPlayer. Install an AVPlayerLayer in a plug-in-owned clipped NSView or layer container on the main thread. Do not replace the host's root layer. Handle flipped coordinates, backing scale and implicit animations explicitly. Observe item status, time-control status, loaded ranges, end and failure; remove each observer token from its actual owner. Use boundary observers/native end times for ranges and periodic observations for snapshots. Use AVAsset metadata and media selection groups. Use AVAssetImageGenerator with preferred transform and zero tolerances for timed stills, checking actual time; use AVAssetReader when sample intervals must be resolved. AVPlayerItemVideoOutput may supply a current buffer; do not consume the same frame repeatedly or assume it remains available after pause.

**Windows.** Initialize COM on an owned MTA thread; do not change 4D's apartment. Balance successful COM initialization and MFStartup/MFShutdown outside loader lock and MF callbacks. Resolve optional media dependencies so missing components do not prevent plug-in loading. Create a clipped child HWND on its window thread. Use IMFMediaEngine with an IMFMediaEngineNotify sink, video-capable D3D11 device, protected multithread access, IMFDXGIDeviceManager and compatible BGRA output/swap chain. The engine owns sound and sync. Pace a presentation worker by refresh/frame latency; call OnVideoStreamTick and transfer only new frames on `S_OK`. Redraw cached content on exposure or resize. Do not busy-spin, read back every texture or render from a 4D idle event.

Release back-buffer references before resize. On device removal stop presenting, rebuild device/manager/swap chain once and restore source, position, tracks and intent if still current. Otherwise enter Error. Use an independent IMFSourceReader for extraction, presentation descriptors and property stores for inspection, WIC for image encoding. A GPU surface must be copied to a compatible staging resource before CPU mapping; honor row pitch, stride, pixel format and orientation.

**Acceleration.** Prefer VideoToolbox and D3D11/DXVA via the native stack, allow native software fallback. Device support, decoder availability and actual use on a stream are different facts. Never infer active hardware decode from a chip name, device creation or successful playback. Report unknown when direct evidence is unavailable. Measure with platform profiling tools at Gate 1.

## 4. Area behavior and interaction

| Host phase | Required behavior |
|---|---|
| Design/edit | Draw a neutral theme-aware poster, area name and aspect guides. No player, file access, sound or network. Version serialized properties; default missing fields safely. |
| Runtime init | Create token and empty session, read properties, attach surface when host is valid. No implicit source. |
| Layout/update | Recompute full destination and visible clip on resize, scroll, page/visibility or DPI change. Clip the full layout, **do not rescale to the visible fragment**. Redraw background/poster as needed. |
| Hidden or zero size | Hide the surface and suspend unnecessary presentation. Preserve playback intent and clock; audio continues until paused, cleared or closed. Repaint at current time on reveal. |
| Focus/input | Respect 4D focus traversal and modal windows. No global key hooks. Do not intercept input intended for neighboring controls. |
| Print/preview | Use an already available poster if supported, never start playback or synchronously decode in a print callback. Supported portable print path: capture into a Picture field before printing. Document actual host limits. |
| Deinit | Apply teardown in §3.1 even if loading failed or init was partial. Never destroy host-owned views/windows. |

Persist `autoplay=false`, `loop=false`, `muted=false`, `volume=1`, `displayMode=0`, `backgroundColor=0x000000`, `keyboardControl=false`, `acceptFileDrop=false`. Runtime setters never rewrite the form definition. When enabled and focused: Space toggles, arrows seek ±5 seconds within limits, Shift+arrows step ±1 frame, F toggles fullscreen, M toggles mute. Escape always exits plug-in fullscreen. Accept one local file drop only when opted in; publish `dropFile` and let 4D decide whether to load it.

Calculate geometry in physical pixels using the oriented clean aperture and pixel aspect ratio. Center all modes. `VID display fit` (0) uses the smaller scale and background bars; `fill` (1) uses the larger scale and crops; `stretch` (2) uses independent axes; `actual size` (3) maps one square display pixel to one backing pixel and clips. Use `VID display ` as the prefix for all four constants. Round edges consistently. Fullscreen temporarily presents the same session on the area's monitor, not the whole 4D application; restore parent, latest bounds and focus on exit, monitor loss or close. No restart or duplicate audio.

## 5. Public contract — 50 commands

Use the exact names below, all prefixed `VID`. `I` = signed 32-bit 4D Integer/Longint, `R` = Real, `B` = Boolean, `T` = Text, `O` = Object, `C` = Collection, `P` = Picture, `E` = Integer status. `a` is always `I`. Brackets denote optional positional arguments, not arrays. Dimensions are supplied together. All times, tolerances, deadlines and intervals are **Real seconds**, not milliseconds. Reject nonfinite numbers, invalid enums, wrong types and unknown options with 2.

After Gate 0 create `commands.json` from these rows. Preserve compatible existing IDs if starting from a repository; otherwise assign permanent unique selectors in table order outside reserved SDK/area selectors. Store name, selector, parameters, optionality, return, scope, blocking behavior and thread declaration. Include constants, properties, events and errors. Generate or mechanically check the manifest, dispatch table, constants, manual and component signatures. CI rejects duplicates, renumbering, unimplemented entries or drift. The inventory becomes authoritative for syntax once reconciled; change it and this specification together.

### 5.1 Lifetime and source

| Command | Result | Contract |
|---|---|---|
| `VID New offscreen area()` | I | Positive token, 0 on failure. |
| `VID DELETE OFFSCREEN AREA(a)` | E | Offscreen only. Cancel and invalidate. A second delete returns 1. |
| `VID SET SOURCE(a; source:T [; options:O])` | E | Validate, replace, then open. Form returns acceptance; offscreen waits by default. |
| `VID CLEAR(a)` | E | Cancel and unload, clear media/range/art, return Empty. Idempotent. Keep settings and subscription. |
| `VID Get source(a)` | T | Original accepted input, including during load or failure; empty after clear. Treat as sensitive. |
| `VID Probe file(source:T [; options:O])` | O | Synchronous, no area or audio. Return MediaInfo. Parsing alone is not proof of playback. |
| `VID Get media info(a)` | O | Snapshot for current tracks. |
| `VID Get capabilities()` | O | Runtime platform and backend facts, not a universal codec guarantee. |
| `VID Get version()` | T | Plug-in version from `VERSION`. |

Accept an absolute native Unicode path (including drive letters and UNC where allowed), or an absolute HTTP(S) URL. Recognize paths before URI schemes; construct file URLs via OS APIs, not concatenation. Do not impose a legacy 255-character limit. Reject empty input, embedded NUL, embedded URL credentials, relative paths and other schemes. Use platform TLS policy without exceptions. Prefer HTTPS; plain HTTP can fail under host policy. No custom authentication, certificate prompts or automatic codec installs.

`SET SOURCE` options:

| Key | Default and validation |
|---|---|
| `autoplay:B` | Form design default; only this load. Offscreen true is unsupported. |
| `loop:B`, `muted:B`, `volume:R`, `rate:R` | Current session settings, initially design values and rate 1. Overrides update runtime settings on acceptance. Rate here must be positive. Offscreen accepts only defaults for playback-only options. |
| `startTime:R` | 0, nonnegative. For live omit to join native live edge. Validate against duration/seekability before `ready`. |
| `wait:B` | False on form; true offscreen. Form true returns 11, never block the UI for load. Offscreen false requires polling state. |
| `timeout:R` | 15; allowed `(0,120]`. Monotonic load deadline including initial positioning. Also the bound for each subsequent extraction on this source. |

`Probe file` accepts `timeout` only. File helpers without options use 15 seconds. A timeout invalidates the operation, signals cancellation and returns 12; late results cannot update state or publish files. Never implement deadlines by sleeping inside an SDK or UI event. Validate syntax before disrupting the previous source. After acceptance discard the old playback, range, cached frames and tracks. An open failure does not resurrect old media.

### 5.2 Transport

| Command | Result | Contract |
|---|---|---|
| `VID PLAY(a [; rate:R])` | E | Start/resume at supplied speed; 0 or omitted uses the remembered speed; replay from range start after forward end. |
| `VID PAUSE(a)` | E | Hold current position and remember speed. Idempotent. |
| `VID STOP(a)` | E | Pause, cancel pending play and seek to range start or 0. For nonseekable live, pause at current point. |
| `VID SEEK(a; seconds:R [; tolerance:R])` | E | Absolute time, tolerance ≥0. Zero (or omitted) requires exact sample positioning. |
| `VID Get time(a)` | R | Last confirmed media clock, not a speculative target. |
| `VID Get duration(a)` | R | Full asset duration, −1 if unknown/live. |
| `VID STEP FRAME(a; frames:I)` | E | Nonzero signed count; pause and move by presentation samples, not nominal fps. |
| `VID SET RATE(a; rate:R)` | E | Zero pauses. Nonzero updates remembered speed and applies immediately if playing; does not start a paused player. |
| `VID Get rate(a)` | R | Actual advancing rate; 0 when not advancing. |
| `VID SET LOOP(a; loop:B)` | E | Repeat the range or entire seekable item. |
| `VID Get loop(a)` | I | Current setting, 0 or 1. |
| `VID SET RANGE(a; start:R; end:R)` | E | Seekable finite asset; `0 ≤ start < end ≤ duration`. Move to start if outside. |
| `VID CLEAR RANGE(a)` | E | Restore full timeline without repositioning. |
| `VID Get state(a)` | I | State constants in §6. |
| `VID Get buffered end(a)` | R | End of contiguous loaded interval containing current time; local ready file = duration; unknown = −1. |

Baseline positive speeds 0.5, 1 and 2 for the reference MP4; request other magnitudes from 0.25 through 4 only if supported. Negative rates require native reverse support, starting from the last in-range frame if at the beginning. Reject invalid magnitudes with 2 and unavailable rates with 11, leaving previous settings intact. Prefer pitch correction where available. Never emulate reverse by periodically seeking.

Use the active interval `[start,end)` for playback. Reject out-of-range requests with 8 rather than silently clamping; a transport seek exactly to end parks on the last frame with clock at end, paused. An explicit seek does not synthesize natural completion. The sample slider clamps its input. Step across variable-rate samples by timestamp; return 11 if not exact, 8 if crossing a boundary. Offscreen supports cursor seek, step, time and duration without advancing. Playback, audio, loop/range, display, fullscreen and event commands on offscreen areas return 11 or their failure sentinel.

### 5.3 Audio and display

| Command | Result | Contract |
|---|---|---|
| `VID SET VOLUME(a; volume:R)` | E | Linear player gain 0 through 1, never system volume. |
| `VID Get volume(a)` | R | Stored gain, even while muted. |
| `VID SET MUTED(a; muted:B)` | E | Mute independently of gain. |
| `VID Get muted(a)` | I | Current mute flag, 0 or 1. |
| `VID SET DISPLAY MODE(a; mode:I)` | E | Apply §4 layout without a reload. |
| `VID Get display mode(a)` | I | Current mode. |
| `VID SET BACKGROUND COLOR(a; color:I)` | E | `0x00RRGGBB`, no alpha. Repaint immediately. |
| `VID SET FULLSCREEN(a; fullscreen:B)` | E | Request transition; idempotent. |
| `VID Get fullscreen(a)` | I | Confirmed mode, 0 or 1, not pending request. |

### 5.4 Tracks and chapters

| Command | Result | Contract |
|---|---|---|
| `VID Get tracks(a)` | C | Track objects in native inventory order. |
| `VID SELECT TRACK(a; type:I; trackId:I)` | E | Select an existing ID of that type. −1 disables subtitles only. |
| `VID Get selected track(a; type:I)` | I | Selected ID, −1 if none. |
| `VID SET SUBTITLES VISIBLE(a; visible:B)` | E | Hide without forgetting selection; show last selected or default/first available. |
| `VID Get subtitles visible(a)` | I | 0 or 1: enabled for presentation, not whether a cue exists now. |
| `VID Get chapters(a)` | C | Chronological chapters; empty if absent. |
| `VID SEEK TO CHAPTER(a; index:I)` | E | One-based; seek to chapter start under normal range rules. |

`VID track video=1`, `VID track audio=2`, `VID track subtitle=3`. IDs are positive, stable for one generation and not array indexes. Reject stale/mismatched IDs or invalid indexes with 2. Known tracks that cannot be switched return 11. Commit selection only after confirmation; preserve time and intent, invalidate affected extraction caches and emit `trackChange`. Offscreen supports inventory, chapter navigation and video selection for extraction if supported, not audible playback or subtitle presentation.

### 5.5 Metadata and images

| Command | Result | Contract |
|---|---|---|
| `VID Get tags(a)` | O | Cached Tags snapshot. |
| `VID Get file tags(source:T)` | O | Synchronous Tags without a player. |
| `VID Get artwork(a)` | P | Front cover, else first decodable embedded image. No art = empty Picture, success. |
| `VID Get picture(a [; time:R [; width:I; height:I]])` | P | `VID current time` for the current presentation or offscreen cursor; any other time uses independent extraction. Omitted time is 0. |
| `VID Get file picture(source:T; time:R [; width:I; height:I])` | P | Synchronous one-shot extraction from default video track. |
| `VID CAPTURE TO FILE(a; path:T; time:R; format:T)` | E | Full-size still to a local file, at a time or `VID current time`. `png` or `jpeg`, case insensitive. |

### 5.6 Notifications and diagnostics

| Command | Result | Contract |
|---|---|---|
| `VID SET EVENT METHOD(a; methodName:T [; timeInterval:R])` | E | One form subscription. Empty name removes. 0 or omitted disables time events; reject negative. |
| `VID Get event method(a)` | T | Registered name or empty. |
| `VID Get last error(a)` | O | Non-destructive Error snapshot. **0 here only** means last call in this 4D process, including helpers without an area. |
| `VID Get error text(code:I)` | T | Stable human-readable description; unknown codes include their number. Does not modify error state. |

**Calling rules.** Area-independent helpers and offscreen operations target preemptive use. Declare a command thread-safe only if every reachable path is safe, including validation and SDK conversion. Reject a form handle from another process before touching UI. If the SDK cannot support mixed-scope entry points safely, retain preemptive file helpers and document the restriction before API freeze. Never use native thread-local storage as a substitute for a 4D process identity.

All image extraction and file helpers are bounded **synchronous** calls, including an explicit capture on a form. The sample uses a worker for large or remote media; hand it an owned source and timestamp, not a form token. Do not wait on a main-queue operation from the UI thread. If the only available path would deadlock, return 11. Ordinary getters read snapshots without I/O.

## 6. State, ordering and events

Publish Integer constants with prefix `VID state `:

| Value | Name | Meaning |
|---:|---|---|
| 0 | empty | No media. |
| 1 | loading | Opening, inspecting or establishing initial position. |
| 2 | ready | Open, not started, or stopped and reset. |
| 3 | playing | Clock advancing. |
| 4 | paused | Position held after pause, step or paused seek. |
| 5 | buffering | Play requested but data unavailable. |
| 6 | ended | Natural or range boundary reached without loop. Last frame retained. |
| 7 | error | Fatal load/playback failure. New source or clear required. |

1. Source, clear, state, error, settings and subscription are available independently of readiness within their scopes. Media-dependent calls before readiness return 7. During Loading, PLAY and PAUSE update pending autoplay intent; STOP cancels autoplay and resets pending start to zero. No speculative seek queue during load.
2. Commit media snapshot, initial position and Ready before queuing `ready`. Apply the latest play intent afterward. Emit `play` only on actual transition to advancing. Pause during buffering cancels automatic resume. A completed stop enters Ready; emit `pause` if advancing or buffering followed by `seeked` when reset completes. Offscreen synchronous open returns with Ready or Error.
3. While seeking, hold last confirmed time until completion. Preserve latest play/pause intent. Seeking from Ended leaves Paused unless play is requested. Emit one `seeked` for the winning explicit seek/step with actual time. A clear, replacement or close suppresses obsolete completions, including errors.
4. Use native boundary timing, not the 4D time-event interval, for A–B playback. Deduplicate native EOF and range notifications per traversal. Without loop hold final sample and emit `ended` once. With loop seek to entry boundary and resume at remembered speed; no terminal `ended`. A small measured gap is acceptable. On reverse interchange entry and exit. Nonseekable live streams do not loop, step or seek outside a proven seekable window; reject unsupported operations with 11.
5. Fatal error silences the player, commits Error and enqueues one `error`. Invalid arguments, failed thumbnails and unsupported options are nonfatal. A failed asynchronous nonfatal operation reports `error` with `fatal=false` and leaves the previous confirmed state intact.

**Callback:** invoke the named 4D project method as `(area:Integer; event:Text; info:Object)` on the owning form process. Snapshot `generation`, monotonically increasing `sequence`, `state`, `time`, `duration` at the transition. The callback may observe a newer live state. Use a verified area idle/wakeup mechanism, never an OS callback into 4D. No callback on the initiating command stack. Dispatch a bounded batch, without locks; defer newly queued events to the next turn. Recheck subscription and token after every call because the method can seek, unregister, replace media or close the form.

| Event | Additional fields / delivery |
|---|---|
| `ready`, `play`, `pause`, `ended` | Once per corresponding transition, not every native notification. |
| `time` | Only while advancing. Latest wins, monotonic throttle, no backlog after pause. |
| `seeked` | `requestedTime`, `time` (actual). |
| `buffering`, `stalled` | `buffering` on entry/exit with `active` and `bufferedEnd`; `stalled` once per native stall until progress resumes. |
| `trackChange` | `type`, `trackId`. |
| `fullscreenChange` | `fullscreen` after confirmation. |
| `dropFile` | `path` only; no implicit loading. |
| `error` | Error fields below plus `fatal`. |

Bound pending events per area (initial limit 256). Coalesce time and redundant buffering updates first. On persistent overflow stop the subscription's production of normal events, reserve a slot for one diagnostic error and require re-registration. A nonexistent method must not cause recursive error callbacks. Polling `Get state` and `Get time` must work without a subscription.

## 7. Data contracts

Return copies, never mutable references into native state. Unknown numeric measurements are 0 except duration/buffered end (−1); unknown text is empty. Use `null` for indeterminate capability flags. Examples show shapes, not detected capabilities.

### MediaInfo and Capabilities

```json
{
  "container":"mov", "duration":83.42, "seekable":true, "live":false,
  "width":1080, "height":1920, "encodedWidth":1920, "encodedHeight":1080,
  "rotation":90, "frameRate":29.97, "bitRate":8200000,
  "hasAudio":true, "hasVideo":true, "videoCodec":"h264", "audioCodec":"aac",
  "hdr":"", "colorPrimaries":"bt709", "transferFunction":"bt709",
  "hardwareDecoding":null, "preferredRate":1, "preferredVolume":1
}
```

Width/height are oriented square-pixel display dimensions, rotation clockwise degrees, bitrate bits/s, frameRate nominal frames/s, **not** a time index. Use lowercase container and codec names (`h264`, `hevc`, `prores`, `av1`, `vp9`, `aac`, `mp3`, `opus`, `flac`, `pcm`). Distinguish absent video from attached art. Preferred metadata defaults to 1 and does not override application settings. A probe without an active decoder returns `hardwareDecoding:null`.

```json
{
  "platform":"windows", "backend":"mediafoundation", "available":true,
  "hardwareDecode":{"h264":true,"hevc":null,"av1":null,"vp9":null,"prores":null},
  "missingExtensions":[], "features":{"fullscreen":true,"headless":true,
  "chapters":null,"trackSelection":null,"externalSubtitles":false,"drm":false}
}
```

Other platform/backend pair: `macos` / `avfoundation`. Use `missingExtensions` only for confirmed missing dependencies. Never promise a particular price, Store availability or decoder based on extension alone.

### Track and Chapter

```json
{
  "id":2, "type":"audio", "language":"ja", "title":"Japanese", "codec":"aac",
  "width":0, "height":0, "channels":2, "sampleRate":48000,
  "isDefault":true, "isEnabled":true
}
```

Track `type` is Text `video`, `audio` or `subtitle`; translate to the Integer constants for commands. Use BCP 47 where known, sample rate in Hz. Chapter example: `{"index":1,"title":"Opening","start":0,"end":42.5}`. Derive missing end from next start or duration, otherwise −1. Distinguish verified absence (empty collection, success) from unavailable enumeration (11).

### Tags

```json
{
  "title":"東京", "artist":"Example", "album":"", "albumArtist":"",
  "composer":"", "genre":"", "track":4, "disc":1, "date":"2026",
  "comment":"", "description":"", "copyright":"", "encoder":"",
  "creationDate":"", "location":"", "make":"", "model":"", "software":"",
  "raw":[{"key":"©nam","value":"東京","format":"quicktime","language":""}]
}
```

Collect what native APIs expose. Prefer asset-level common metadata, then native container tags, then selected track tags, then normalized property-store values. First nonempty value wins per field. Preserve original exposed text entries, duplicate values, languages and key spelling in `raw`, not synthesized four-character keys for unknown sources. Omit binary data; artwork is separate. Parse the positive numerator of `4/12` for track/disc. Preserve partial dates and unknown time zones. Do not synthesize missing metadata from filenames.

| Field | QuickTime | ID3 | Vorbis |
|---|---|---|---|
| title / artist / album | ©nam / ©ART / ©alb | TIT2 / TPE1 / TALB | TITLE / ARTIST / ALBUM |
| albumArtist / composer / genre | aART / ©wrt / ©gen | TPE2 / TCOM / TCON | ALBUMARTIST / COMPOSER / GENRE |
| track / disc / date | trkn / disk / ©day | TRCK / TPOS / TDRC | TRACKNUMBER / DISCNUMBER / DATE |
| comment / description | ©cmt / desc or ©des | COMM / TIT3 | COMMENT / DESCRIPTION |
| copyright / encoder | cprt / ©too | TCOP / TENC | COPYRIGHT / ENCODER |
| make / model / software | ©mak / ©mod / ©swr | Native fields if exposed | Native fields if exposed |

Map native creation and location metadata separately from release date. Never log GPS, tag content, full paths or signed URLs by default.

## 8. Capture algorithm and resource limits

1. Snapshot source generation, selected video track and time at entry. For “now”, use the last confirmed presented timestamp, not wall time. Reuse a matching clean buffer if available; otherwise independently decode the corresponding sample. Retain last valid timestamp on pause/end. Pre-play Ready and offscreen use the cursor. Never return a prior source's poster.
2. Timed capture addresses the full source, independent of playback range. Require `0 ≤ t < duration` for finite media; no automatic clamping to EOF. Map movie timeline to sample presentation time, respecting edit lists and nonzero starts. Seek to a preceding sync sample and decode in presentation order until the interval containing `t` is known. Include the lower boundary, exclude the next sample's timestamp. Use rational native timestamps internally; handle B-frames and variable frame rates. A keyframe-only or approximate result is not success. For nonseekable streams only current clean frames are eligible.
3. Apply clean aperture, pixel aspect, preferred transform including mirroring, and color conversion exactly once. Output upright 8-bit sRGB; tone-map supported HDR inputs, otherwise return 11 rather than washed-out SDR. Exclude controls, subtitle overlays, bars, area cropping and UI decorations. Audio-only returns artwork when available, otherwise 9.
4. Omitted or `(0,0)` means natural oriented size. One positive dimension computes the other proportionally; two positive dimensions fit inside the box without cropping, padding or stretching. Round to nearest pixel, minimum 1, never exceed a specified bound. Reject negative dimensions. Example: portrait 1080×1920 in 320×180 yields 101×180.
5. Check dimensions, stride and byte multiplication before allocations. Initial limits: 16,384 pixels per axis, 64 megapixels per decoded image, 256 MiB per image buffer, 16 MiB embedded artwork input, two concurrent full-size extraction jobs per process. Bound aggregate scratch allocations and queued jobs. Refuse excess with 14; do not downscale silently. Free temporaries on every exit.
6. Encode lossless PNG for 4D Picture transfer via verified SDK ownership rules. For export use PNG or JPEG quality 90, no source metadata. Write to a unique sibling temporary file, close, check cancellation/generation, atomically publish without replacing an existing file. Reject a destination equal to the source. Remove temporary files on failure. Do not report success before publication.

Capture never pauses playback, changes tracks, emits transport events or resets the clock. During a playing capture, time continues naturally. If the source changes before commit, discard the result and report cancellation to the waiting caller, not the new session.

## 9. Error handling and input policy

`Error` example: `{"code":5,"message":"Video codec unavailable","operation":"open","nativeDomain":"HRESULT","nativeCode":"0x00000000","nativeMessage":"","generation":3}`. The native code is Text to preserve signed/hex values; omit no keys, use empty native fields when unavailable. Sanitize native messages. Branch on `code`, not message text.

| Code | Constant suffix (`VID err `) | Meaning |
|---:|---|---|
| 0 | ok | Success |
| 1 | invalid area | Unknown, stale or wrong-owner token |
| 2 | invalid parameter | Invalid type, option, enum, index or parameter combination |
| 3 | file not found | Missing local file |
| 4 | unsupported container | Native demuxer cannot open identified container |
| 5 | unsupported codec | Identified codec/profile not decodable |
| 6 | codec missing | Confirmed missing Windows codec extension |
| 7 | not ready | Command needs loaded media |
| 8 | out of range | Invalid time, range or frame boundary |
| 9 | capture failed | No eligible image or exact sample unresolved |
| 10 | backend | Native failure, corrupt input not otherwise classified, or event overflow |
| 11 | unsupported | Unsupported operation, area kind, protected media or unavailable native stack |
| 12 | timeout | Monotonic deadline expired |
| 13 | io | Permission, network, TLS or destination failure |
| 14 | resource limit | Allocation, size, queue or token limit |
| 15 | cancelled | Superseded synchronous operation |

Mutators return 0 for success or asynchronous acceptance, never completion by implication. On getter failure return empty Text/Picture/Collection, `{}` for Object, 0 for Boolean, −1 for state, selected track, duration or buffered end, otherwise 0. Read the error immediately to distinguish legitimate empty values. `Get last error(0)` reflects the calling 4D process's most recent non-diagnostic call; clean it up on process termination. On a valid area, keep the most recent failure until successful mutation or new load; polling successful getters must not erase asynchronous failures. A successful new mutation clears the old error before completions. Diagnostic queries do not change either store. Invalid token diagnostics return Error 1 without accessing a destroyed session.

Treat source media and metadata as untrusted. No custom container parser, shell commands, media scripts, telemetry, automatic downloads or implicit network metadata lookup. OS media readers may follow redirects and fetch playlist segments; do not claim URL validation confines them to one host. Applications must not pass untrusted remote locations or network paths to a privileged server worker. For server deployments require local approved files by default; stage remote input through application policy. Enforce cancellation and deadlines even if the OS parser finishes later. Preserve native evidence rather than guessing “missing codec” from `.mov` or `.mkv`.

## 10. 4D integration examples

Illustrative 4D method bodies; compile them against the generated manifest in the sample project. `Form.video` is an application property that holds the token. Use an application-owned status field for errors.

```4d
// Form method, On Load
var $err : Integer
Form.video:=OBJECT Get value("video")
$err:=VID SET EVENT METHOD(Form.video; "VideoEvent"; 0.25)
If ($err=0)
    $err:=VID SET SOURCE(Form.video; Form.path; New object("autoplay"; True; "volume"; 0.6))
End if
If ($err#0)
    Form.status:=VID Get error text($err)
End if
```

```4d
// Project method VideoEvent
#DECLARE($area : Integer; $event : Text; $info : Object)
If ($area=Form.video)
    Case of
        : ($event="ready")
            Form.duration:=$info.duration
        : (($event="time") | ($event="seeked"))
            If (Not(Form.dragging))
                Form.position:=$info.time
            End if
        : ($event="error")
            Form.status:=$info.message
        : ($event="ended")
            Form.status:="Ended"
    End case
End if
```

```4d
// Worker method: explicitly release the area even on a failed load
#DECLARE($path : Text) -> $result : Object
var $a; $err; $cleanup : Integer
var $tags; $failure : Object
var $poster : Picture
$result:=New object
$a:=VID New offscreen area
If ($a=0)
    $result.error:=VID Get last error(0)
Else
    $err:=VID SET SOURCE($a; $path; New object("timeout"; 10))
    If ($err=0)
        $tags:=VID Get tags($a)
        $failure:=VID Get last error(0)
        If ($failure.code=0)
            $poster:=VID Get picture($a; 0; 320; 180)
            $failure:=VID Get last error(0)
        End if
    Else
        $failure:=VID Get last error($a)
    End if
    $cleanup:=VID DELETE OFFSCREEN AREA($a)
    If ($failure.code#0)
        $result.error:=$failure
    Else
        $result.tags:=$tags
        $result.poster:=$poster
    End if
    $result.cleanupCode:=$cleanup
End if
```

Supply `cs.VideoPlayer` as a thin wrapper over a borrowed form token or explicitly owned offscreen token. `dispose()` deletes only owned tokens and is idempotent. Wrap `load`, `play`, `pause`, `toggle`, `stop`, `seek`, `stepFrame`, `capture`, `time`, `duration`, `rate`, `volume`, `muted`, `state`, `loop`. Do not mirror a second player state machine. Provide explicit cleanup on normal and exception paths. Return worker results using supported 4D interprocess transfer, never a native pointer or mutable form object.

Sample form: local open, URL, play/pause, stop, time/duration, scrubber, step, speed, mute/gain, A/B markers, loop, display mode, fullscreen, track menus, chapters, tags/art, save still and batch thumbnails. Disable unavailable actions; unknown duration shows LIVE or unknown, never divide by it. Suspend slider feedback while dragging, coalesce approximate seeks, send one zero-tolerance seek on release. Label controls for keyboard and assistive technology. Show recovery guidance, not just a code.

## 11. Implementation sequence and acceptance

Do not report a gate as passed from compilation or a standalone native player. Record OS, 4D/SDK build, architecture, device/GPU, fixture identity, actual outcome and known limitations. If a host is unavailable, report that gate as **unverified**.

| Stage | Deliverable and exit test |
|---|---|
| 0. Host proof | §2 evidence and working form on both platforms. Resolve host/ABI blockers before proceeding. |
| 1. Vertical slice | Freeze inventory and generate bindings. Implement registry, fake backend and state reducer. Play the baseline MP4 on both hosts; pause, seek, stop, clear and reopen. Validate two players have independent volume, time and teardown. |
| 2. Media coverage | Implement inspector, native playback paths and silent worker. Complete Gate 1 matrix below. |
| 3. Interaction | Finish transport, controls, range, fullscreen, tracks and callbacks. Pass Gate 2 races and lifecycle tests. |
| 4. Extraction | Implement clean current/timed/file capture, artwork and export. Pass Gate 3 reference checks. |
| 5. Delivery | Compile sample and component, publish manuals, verify release kit per §12. No public command stubs. |

### Gate 1 — format and performance evidence

Generate or license redistributable small fixtures. Keep provenance, recipe, checksums and expected results. No private recordings, live internet dependencies or copyrighted sample movies in CI. Use a controlled local HTTP(S) test origin for redirects, byte ranges, stalls, missing resources, HLS VOD and live.

| Corpus | Required observations |
|---|---|
| MP4 H.264/AAC 1080p30, silent H.264, WAV, tagged MP3 | Baseline playback, pause, seek, duration, metadata and appropriate image behavior. |
| Rotated phone MOV HEVC, HDR HLG, ProRes, Android MP4, variable-rate screen recording | Orientation, timing, tone mapping, actual decode path and resource use. |
| Multilingual audio, timed text, chapters, M4A QuickTime tags, FLAC art | Enumerate and select where exposed; absence versus unsupported; Unicode and duplicate keys. |
| MKV/ASS, WebM VP9/Opus, AV1 MP4, AVI, WMV, HEVC with/without Windows extension | Record container, decoder, track and capture support separately. No extension-based guesses. |
| Empty, corrupt, truncated, misleading extension, protected media, denied file, deep Japanese/emoji path, network volume | Stable errors, bounded waits, no crash or retained audio. |
| Progressive HTTPS, HLS, interrupted connection, missing native components, remote desktop | Buffering and recovery, no false `ready`, clean failure on limited configurations. |

Commit `docs/FORMAT-MATRIX.md` with per-platform probe, playback, decoding evidence, seek, capture, tracks, tags and actual errors. Profile a 60-second reference clip after warm-up; record dropped frames, A/V sync, CPU/GPU, resident memory and power-relevant decode path. Target fewer than 1% dropped frames and under 100 ms absolute A/V offset on documented hardware for 1080p30. Record 4K as characterization, not a universal promise. Verify no per-frame CPU readback in normal native mode.

### Gate 2 — state, race and cleanup evidence

Use a deterministic fake clock and out-of-order completions before host tests. Record `docs/GATE2-EVENTS.md` with event traces and automated assertions:

- Load A, load B, deliver A's ready/error last: only B can change state. Clear during open, delete during capture, close from `ready`, pause and seek from `time`, replace callback during dispatch. No deadlock, callback after close or old-generation output.
- Send 100 rapid seeks, verify final target wins. For a 0.25-second interval deliver no burst after a blocked form; no periodic notifications after pause. Repeat end notifications; one `ended` per nonloop traversal. Loop a two-second range 20 times and measure boundary error and gap independently of callback interval.
- Repeat open/play/close 100 times and run concurrent worker thumbnails while playing. Check handles, observers, surfaces, audio sessions and retained buffers return to steady state. No unbounded growth. Verify stale tokens, wrong-process calls, missing callbacks, canceled exports, timeout and device-loss recovery.

### Gate 3 — image evidence

Use burned-in frame numbers with known presentation timestamps, long GOPs, B-frames, variable rate, rotated/mirrored footage, color bars and audio-only art. For 30 fps material starting at zero, `t=1.01` must return zero-based frame 30, not the preceding keyframe. Check first, boundary, between-sample and last valid times, and explicit EOF rejection. Compare selected video track, dimensions, color and orientation across area, worker and exported still. Check current frame when paused, playing and ended. Confirm no bars, subtitles or controls, no time jump, no gain/rate changes and no partial or overwritten file. Commit reference images under `Samples/CaptureReference` and results in `docs/GATE3-CAPTURE.md`.

## 12. Release contract and future decisions

Use the template's version, unsigned build/test and release workflows. Build macOS universal arm64 + x86_64 and Windows x64 with the template's supported ClangCL configuration. Pin required SDK/toolchain versions and minimum tested hosts from Gate 0. Keep `VERSION` authoritative. CI checks ABI drift, native tests, resource consistency, linked dependencies and third-party notices. Include installation, command reference, event sequence, examples, limitations, error recovery, threading and migration guidance in English and Japanese.

**One cross-platform `Video.bundle`, two distribution files: DMG and ZIP with identical payloads.** Include the universal executable under `Contents/MacOS/`, the signed x64 `.4DX` under `Contents/Windows64/`, and shared resources. Sign the Windows binary before final bundle signing. Assemble once, sign nested code and the completed macOS bundle with Developer ID, notarize with Apple, staple where applicable, and package from the verified payload. Sign/notarize the disk image as required. Do not modify signed contents afterward.

Mount the final DMG and extract the final ZIP independently. Compare payload paths and file hashes, verify architectures, Windows signature, macOS code signature, notarization and Gatekeeper acceptance of distributed artifacts on a clean machine. Smoke-test installation and playback from extracted kits on both OSes. **Do not share unsigned, merely signed, unnotarized or single-platform kits.** A passing build without final-artifact evidence is not a release.

**Phase 2 decision:** revisit libmpv only when measured failures such as essential MKV, WebM or external subtitles justify a bundled engine. Reuse the same core interface and contract tests. Compare native embedding versus render API for clipping, GPU paths and capture. Require a pinned, reproducible dependency graph, audit actual mpv/FFmpeg build options and transitive licenses, exclude GPL/nonfree components for an LGPL distribution, document dynamic linking, corresponding source, notices, replacement rights, patent review, package-size increase and patch ownership. Do not assume a library name or configure flag establishes compliance. Raw FFmpeg alone would also require implementing audio sync and presentation; it is not the v1 fallback.

**Implementation references:** [4D Plug-in SDK](https://github.com/4d/4D-Plugin-SDK), [AVPlayer](https://developer.apple.com/documentation/avfoundation/avplayer), [AVAssetImageGenerator](https://developer.apple.com/documentation/avfoundation/avassetimagegenerator), [IMFMediaEngine](https://learn.microsoft.com/en-us/windows/win32/api/mfmediaengine/nn-mfmediaengine-imfmediaengine), [Source Reader](https://learn.microsoft.com/en-us/windows/win32/medfound/source-reader). Use the pinned headers and real host results to settle platform-specific details.
