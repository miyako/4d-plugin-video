# Video for 4D

English | [日本語](MANUAL.ja.md) | [Command reference](COMMANDS.md)

Plays video and audio in a form area and reads frames, tags and tracks without a form. It uses AVFoundation on macOS and Media Foundation on Windows, and ships no codecs.

> **Status.** macOS: tested with 4D 21.3 and 4D 21 R5 (Liquid Glass) on Apple silicon. Windows: tested with 4D 21.2 on one virtual machine. [Version 1.0.0](https://github.com/miyako/4d-plugin-video/releases/tag/v1.0.0) is signed for both platforms.

## Install

Copy `Video.bundle` into the `Plugins` folder beside your project's `Project` folder, then restart 4D. To build it, see [below](#build).

## Play a file in a form

Add a plug-in area of the kind **Video**, named `video`. In the form method:

```4d
Case of 
	: (Form event code=On Load)
		Form.video:=OBJECT Get value("video")
		$error:=VID SET EVENT METHOD(Form.video; "VideoEvent"; 0.25)
		$error:=VID SET SOURCE(Form.video; $path; New object("autoplay"; True))
End case 
```

The value of the area is its **token**. Read it with `OBJECT Get value`; 4D does not fill an expression such as `Form.video` by itself.

On a form, `VID SET SOURCE` returns at once. `0` means accepted, not opened: wait for the `ready` or `error` event.

```4d
// Project method VideoEvent
#DECLARE($area : Integer; $event : Text; $info : Object)
Case of 
	: ($event="ready")
		Form.duration:=$info.duration
	: ($event="time")
		Form.position:=$info.time
	: ($event="error")
		Form.status:=$info.message
End case 
```

## Read a file without a form

```4d
$a:=VID New offscreen area
$error:=VID SET SOURCE($a; $path; New object("timeout"; 10))
If ($error=0)
	$tags:=VID Get tags($a)
	$poster:=VID Get picture($a; 1.5; 320; 180)
End if 
$error:=VID DELETE OFFSCREEN AREA($a)
```

This works in preemptive workers. Always delete the token, also after an error.

## Rules to know

- Times are Real **seconds**. Volume goes from 0 to 1.
- An omitted number is the same as **0**. `VID Get picture($a)` returns the first frame; for the frame on screen, pass `VID current time`.
- `VID SEEK` without a tolerance is exact. Give a tolerance, such as 0.5, while the user drags a slider.
- Boolean getters return 0 or 1: `VID Get muted($a)=1`.
- Commands return an error code. `VID Get last error($a)` explains it; `VID Get last error(0)` is for the last call of the process.
- A source is an absolute path or an `http(s)` address.
- A token belongs to the process of its form. Use offscreen tokens in workers.

## Events

| Event | When | Extra fields |
|---|---|---|
| `ready` | The media is open | |
| `play`, `pause` | The clock starts or stops | |
| `time` | While playing, at the interval you gave; none when it is 0 | |
| `seeked` | A seek or step finished | `requestedTime` |
| `buffering` | Waiting for data, or for a busy system to start playback, starts or ends | `active`, `bufferedEnd` |
| `stalled` | Data stopped arriving | |
| `ended` | The end, without loop | |
| `trackChange` | Another track is in use | `type`, `trackId` |
| `fullscreenChange` | Fullscreen was entered or left | `fullscreen` |
| `dropFile` | A file was dropped; you decide to load it | `path` |
| `error` | Something failed; `fatal` tells if the media is lost | the error |

Every event has `generation`, `sequence`, `state`, `time` and `duration`. The method may seek, load another file or close the form.

## Design properties

Set them as `customProperties` of the area in the form JSON:

```json
"customProperties": {"volume": 0.6, "keyboardControl": true, "acceptFileDrop": true}
```

| Property | Default |
|---|---|
| `autoplay`, `loop`, `muted` | false |
| `volume` | 1 |
| `displayMode` | 0 fit; 1 fill, 2 stretch, 3 actual size |
| `backgroundColor` | 0 (black), `0x00RRGGBB` |
| `keyboardControl` | false. Space plays and pauses, arrows move 5 s, Shift with arrows moves one frame, F fullscreen, M mute |
| `acceptFileDrop` | false |

Escape always leaves fullscreen.

## The VideoPlayer class

`Component` is a 4D component with the class `cs.Video.VideoPlayer`. It wraps one token.

```4d
$v:=cs.Video.VideoPlayer.new(OBJECT Get value("video"))  // borrows a form area
$v:=cs.Video.VideoPlayer.new()                            // owns an offscreen session
$error:=$v.load($path)
$picture:=$v.capture()                                    // the current frame
$error:=$v.dispose()
```

Functions: `load`, `play`, `pause`, `toggle`, `stop`, `seek`, `stepFrame`, `capture`, `dispose`. Properties: `time`, `duration`, `rate`, `volume`, `muted`, `state`, `loop`, `lastError`.
Without an argument, `capture()` takes the **current** frame, unlike the command.

4D rule: a compiled project loads only compiled components. Compile `Component` before you run your project compiled.

`Samples/VideoSample` is a complete player. Copy `Video.bundle` into its `Plugins` folder first.

## Limits

- The video covers 4D objects that overlap the area. Put controls beside it.
- `FORM SCREENSHOT` and printing do not include the video. Print a picture from `VID Get picture`.
- No DRM, recording, playlists, external subtitles or gapless loops. A loop pauses for about 0.1 to 0.2 s.
- Windows: no chapters, no subtitles, no HLS, no stills of HDR video. Mirrored clips are shown as stored.
- Windows without a sound device (servers, some remote desktops): everything plays silently. If a device is connected later, load the source again to hear it.
- macOS does not open MKV or WebM. See the [format matrix](FORMAT-MATRIX.md).
- Live streams cannot seek, step or loop.
- Opening a URL lets the system follow redirects. On a server, accept approved local files only.

## When something fails

| Code | Meaning | What to do |
|---|---|---|
| 3 | File not found | Check the path |
| 4, 5 | Format or codec not supported | Convert to MP4 with H.264 and AAC |
| 6 | Windows codec missing | Install the extension from the Microsoft Store, or the Media Feature Pack on Windows N |
| 7 | Not ready | Wait for `ready` |
| 8 | Out of range | Stay below the duration |
| 11 | Not possible here | See the limits above |
| 12, 13 | Timeout, access or network | Check the connection and permissions, then load again |
| 14 | Too large or too many | Ask for a smaller picture |

After error state 7, load a source again or call `VID CLEAR`.

## Build

```bash
cmake -S Video -B Video/build && cmake --build Video/build --parallel 4
```
```bash
ctest --test-dir Video/build --output-on-failure
```

On Windows, with Visual Studio 2022 and its Clang tools:

```powershell
cmake -S Video -B Video/build -G "Visual Studio 17 2022" -A x64 -T ClangCL; cmake --build Video/build --config Release
```
```powershell
ctest --test-dir Video/build -C Release --output-on-failure
```

The plug-in goes to `Video/Video-test/Plugins`, as `Video.bundle` on macOS and as the folder `Video` on Windows. Change commands only in `commands.json`, then run `python3 tools/gen_bindings.py`.
Releases use the canonical pipeline: see [plugin-pipeline.md](plugin-pipeline.md).

Evidence: [hosting](GATE0-HOSTING.md), [formats](FORMAT-MATRIX.md), [events](GATE2-EVENTS.md), [capture](GATE3-CAPTURE.md), [third parties](THIRD-PARTY.md).
