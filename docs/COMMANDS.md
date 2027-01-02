<!-- Generated from commands.json by tools/gen_bindings.py. Do not edit. -->
# Command reference

> Selectors are **provisional** until Gate 0 passes on macOS and Windows.

All times are Real seconds. An omitted numeric argument is the same as 0. Boolean results are Integer 0 or 1.

## Source

### `VID New offscreen area`

```4d
VID New offscreen area -> Integer
```

Create a silent offscreen session and return its token; 0 on failure.

No area needed. On failure: `0`.

### `VID DELETE OFFSCREEN AREA`

```4d
VID DELETE OFFSCREEN AREA(area : Integer) -> Integer
```

Cancel work and invalidate an offscreen token. A second call returns 1.

Offscreen tokens only.

### `VID SET SOURCE`

```4d
VID SET SOURCE(area : Integer; source : Text{; options : Object}) -> Integer
```

Validate, replace, then open a local path or an HTTP(S) URL. On a form, 0 means accepted; offscreen waits by default.

Form areas and offscreen tokens. Waits by default on offscreen tokens.

### `VID CLEAR`

```4d
VID CLEAR(area : Integer) -> Integer
```

Cancel and unload the media; settings and subscription are kept.

Form areas and offscreen tokens.

### `VID Get source`

```4d
VID Get source(area : Integer) -> Text
```

The accepted input exactly as given; empty after clear. Treat it as sensitive.

Form areas and offscreen tokens. On failure: `""`.

### `VID Probe file`

```4d
VID Probe file(source : Text{; options : Object}) -> Object
```

Synchronous MediaInfo without an area. Parsing is not proof of playback.

No area needed. Waits for the result, up to the timeout. On failure: `{}`.

### `VID Get media info`

```4d
VID Get media info(area : Integer) -> Object
```

MediaInfo snapshot for the current tracks.

Form areas and offscreen tokens. On failure: `{}`.

### `VID Get capabilities`

```4d
VID Get capabilities -> Object
```

Facts about the running platform and backend; not a codec guarantee.

No area needed. On failure: `{}`.

### `VID Get version`

```4d
VID Get version -> Text
```

The plug-in version.

No area needed. On failure: `""`.

## Transport

### `VID PLAY`

```4d
VID PLAY(area : Integer{; rate : Real}) -> Integer
```

Start or resume. Omit the rate (or pass 0) for the remembered speed.

Form areas only (offscreen: error 11).

### `VID PAUSE`

```4d
VID PAUSE(area : Integer) -> Integer
```

Hold the current position and remember the speed.

Form areas only (offscreen: error 11).

### `VID STOP`

```4d
VID STOP(area : Integer) -> Integer
```

Pause and return to the start of the range, or to 0.

Form areas only (offscreen: error 11).

### `VID SEEK`

```4d
VID SEEK(area : Integer; seconds : Real{; tolerance : Real}) -> Integer
```

Go to an absolute time. Tolerance 0 (or omitted) is exact; a larger value is faster.

Form areas and offscreen tokens.

### `VID Get time`

```4d
VID Get time(area : Integer) -> Real
```

Last confirmed media time in seconds.

Form areas and offscreen tokens. On failure: `0`.

### `VID Get duration`

```4d
VID Get duration(area : Integer) -> Real
```

Full duration in seconds, -1 if unknown or live.

Form areas and offscreen tokens. On failure: `-1`.

### `VID STEP FRAME`

```4d
VID STEP FRAME(area : Integer; frames : Integer) -> Integer
```

Pause and move by a signed, nonzero number of presentation samples.

Form areas and offscreen tokens. Waits for the result, up to the timeout.

### `VID SET RATE`

```4d
VID SET RATE(area : Integer; rate : Real) -> Integer
```

0 pauses. Another value becomes the remembered speed and applies at once while playing.

Form areas only (offscreen: error 11).

### `VID Get rate`

```4d
VID Get rate(area : Integer) -> Real
```

The rate at which the clock is advancing; 0 when it is not.

Form areas only (offscreen: error 11). On failure: `0`.

### `VID SET LOOP`

```4d
VID SET LOOP(area : Integer; loop : Boolean) -> Integer
```

Repeat the range, or the whole item.

Form areas only (offscreen: error 11).

### `VID Get loop`

```4d
VID Get loop(area : Integer) -> Integer
```

1 if looping, otherwise 0.

Form areas only (offscreen: error 11). On failure: `0`.

### `VID SET RANGE`

```4d
VID SET RANGE(area : Integer; start : Real; end : Real) -> Integer
```

Restrict playback to [start, end); moves to start when outside.

Form areas only (offscreen: error 11).

### `VID CLEAR RANGE`

```4d
VID CLEAR RANGE(area : Integer) -> Integer
```

Restore the full timeline without moving.

Form areas only (offscreen: error 11).

### `VID Get state`

```4d
VID Get state(area : Integer) -> Integer
```

A VID state constant, -1 for an invalid token.

Form areas and offscreen tokens. On failure: `-1`.

### `VID Get buffered end`

```4d
VID Get buffered end(area : Integer) -> Real
```

End of the loaded interval that contains the current time; -1 if unknown.

Form areas and offscreen tokens. On failure: `-1`.

## Audio and display

### `VID SET VOLUME`

```4d
VID SET VOLUME(area : Integer; volume : Real) -> Integer
```

Linear player gain from 0 to 1; never the system volume.

Form areas only (offscreen: error 11).

### `VID Get volume`

```4d
VID Get volume(area : Integer) -> Real
```

The stored gain, even while muted.

Form areas only (offscreen: error 11). On failure: `0`.

### `VID SET MUTED`

```4d
VID SET MUTED(area : Integer; muted : Boolean) -> Integer
```

Mute independently of the gain.

Form areas only (offscreen: error 11).

### `VID Get muted`

```4d
VID Get muted(area : Integer) -> Integer
```

1 if muted, otherwise 0.

Form areas only (offscreen: error 11). On failure: `0`.

### `VID SET DISPLAY MODE`

```4d
VID SET DISPLAY MODE(area : Integer; mode : Integer) -> Integer
```

Apply a VID display constant without reloading.

Form areas only (offscreen: error 11).

### `VID Get display mode`

```4d
VID Get display mode(area : Integer) -> Integer
```

The current display mode.

Form areas only (offscreen: error 11). On failure: `0`.

### `VID SET BACKGROUND COLOR`

```4d
VID SET BACKGROUND COLOR(area : Integer; color : Integer) -> Integer
```

0x00RRGGBB, no alpha.

Form areas only (offscreen: error 11).

### `VID SET FULLSCREEN`

```4d
VID SET FULLSCREEN(area : Integer; fullscreen : Boolean) -> Integer
```

Request the transition; fullscreenChange confirms it.

Form areas only (offscreen: error 11).

### `VID Get fullscreen`

```4d
VID Get fullscreen(area : Integer) -> Integer
```

1 when fullscreen is confirmed, otherwise 0.

Form areas only (offscreen: error 11). On failure: `0`.

## Tracks

### `VID Get tracks`

```4d
VID Get tracks(area : Integer) -> Collection
```

Track objects in native order.

Form areas and offscreen tokens. On failure: `[]`.

### `VID SELECT TRACK`

```4d
VID SELECT TRACK(area : Integer; type : Integer; trackId : Integer) -> Integer
```

Select an existing track of that type; -1 disables subtitles only.

Form areas and offscreen tokens.

### `VID Get selected track`

```4d
VID Get selected track(area : Integer; type : Integer) -> Integer
```

Selected track ID, -1 if none.

Form areas and offscreen tokens. On failure: `-1`.

### `VID SET SUBTITLES VISIBLE`

```4d
VID SET SUBTITLES VISIBLE(area : Integer; visible : Boolean) -> Integer
```

Show or hide subtitles without forgetting the selection.

Form areas only (offscreen: error 11).

### `VID Get subtitles visible`

```4d
VID Get subtitles visible(area : Integer) -> Integer
```

1 if subtitles are enabled, otherwise 0.

Form areas only (offscreen: error 11). On failure: `0`.

### `VID Get chapters`

```4d
VID Get chapters(area : Integer) -> Collection
```

Chronological chapters; empty if absent.

Form areas and offscreen tokens. On failure: `[]`.

### `VID SEEK TO CHAPTER`

```4d
VID SEEK TO CHAPTER(area : Integer; index : Integer) -> Integer
```

Go to the start of a chapter (one-based).

Form areas and offscreen tokens.

## Metadata and images

### `VID Get tags`

```4d
VID Get tags(area : Integer) -> Object
```

Cached Tags snapshot.

Form areas and offscreen tokens. On failure: `{}`.

### `VID Get file tags`

```4d
VID Get file tags(source : Text) -> Object
```

Synchronous Tags without a player.

No area needed. Waits for the result, up to the timeout. On failure: `{}`.

### `VID Get artwork`

```4d
VID Get artwork(area : Integer) -> Picture
```

Front cover, else the first embedded image; empty picture if none.

Form areas and offscreen tokens. On failure: `empty picture`.

### `VID Get picture`

```4d
VID Get picture(area : Integer{; time : Real}{; width : Integer}{; height : Integer}) -> Picture
```

The frame at a time. Pass VID current time (-1) for the frame on screen or at the offscreen cursor.

Form areas and offscreen tokens. Waits for the result, up to the timeout. On failure: `empty picture`.

### `VID Get file picture`

```4d
VID Get file picture(source : Text; time : Real{; width : Integer}{; height : Integer}) -> Picture
```

One-shot frame extraction from the default video track.

No area needed. Waits for the result, up to the timeout. On failure: `empty picture`.

### `VID CAPTURE TO FILE`

```4d
VID CAPTURE TO FILE(area : Integer; path : Text; time : Real; format : Text) -> Integer
```

Write a full-size still as png or jpeg. Never replaces a file.

Form areas and offscreen tokens. Waits for the result, up to the timeout.

## Notifications

### `VID SET EVENT METHOD`

```4d
VID SET EVENT METHOD(area : Integer; methodName : Text{; timeInterval : Real}) -> Integer
```

Subscribe the form; an empty name removes. Interval 0 (or omitted) sends no time events.

Form areas only (offscreen: error 11).

### `VID Get event method`

```4d
VID Get event method(area : Integer) -> Text
```

The registered method name or empty.

Form areas only (offscreen: error 11). On failure: `""`.

### `VID Get last error`

```4d
VID Get last error(area : Integer) -> Object
```

Error snapshot; 0 means the last call in this 4D process.

Form areas and offscreen tokens. On failure: `{}`.

### `VID Get error text`

```4d
VID Get error text(code : Integer) -> Text
```

Stable description of an error code.

No area needed. On failure: `""`.

## Constants

| Constant | Value |
|---|---:|
| `VID state empty` | 0 |
| `VID state loading` | 1 |
| `VID state ready` | 2 |
| `VID state playing` | 3 |
| `VID state paused` | 4 |
| `VID state buffering` | 5 |
| `VID state ended` | 6 |
| `VID state error` | 7 |
| `VID display fit` | 0 |
| `VID display fill` | 1 |
| `VID display stretch` | 2 |
| `VID display actual size` | 3 |
| `VID track video` | 1 |
| `VID track audio` | 2 |
| `VID track subtitle` | 3 |
| `VID current time` | -1 |
| `VID err ok` | 0 |
| `VID err invalid area` | 1 |
| `VID err invalid parameter` | 2 |
| `VID err file not found` | 3 |
| `VID err unsupported container` | 4 |
| `VID err unsupported codec` | 5 |
| `VID err codec missing` | 6 |
| `VID err not ready` | 7 |
| `VID err out of range` | 8 |
| `VID err capture failed` | 9 |
| `VID err backend` | 10 |
| `VID err unsupported` | 11 |
| `VID err timeout` | 12 |
| `VID err io` | 13 |
| `VID err resource limit` | 14 |
| `VID err cancelled` | 15 |

## Events

Every `info` object has `generation`, `sequence`, `state`, `time`, `duration`.

| Event | Additional fields |
|---|---|
| `ready` | – |
| `play` | – |
| `pause` | – |
| `ended` | – |
| `time` | – |
| `seeked` | `requestedTime` |
| `buffering` | `active`, `bufferedEnd` |
| `stalled` | – |
| `trackChange` | `type`, `trackId` |
| `fullscreenChange` | `fullscreen` |
| `dropFile` | `path` |
| `error` | `code`, `message`, `operation`, `nativeDomain`, `nativeCode`, `nativeMessage`, `fatal` |

## Area properties

| Property | Default |
|---|---|
| `version` | `1` |
| `autoplay` | `false` |
| `loop` | `false` |
| `muted` | `false` |
| `volume` | `1` |
| `displayMode` | `0` |
| `backgroundColor` | `0` |
| `keyboardControl` | `false` |
| `acceptFileDrop` | `false` |
