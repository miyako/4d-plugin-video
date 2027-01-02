![The sample player in 4D 21 R5: the video, a slider, transport buttons, tags and chapters](shot:player)

*`Samples/VideoSample` in 4D 21 R5. All controls are ordinary 4D objects beside the area.*

## Buttons

```4d
// Play or pause
If (VID Get state(Form.video)=VID state playing)
	$error:=VID PAUSE(Form.video)
Else 
	$error:=VID PLAY(Form.video)
End if 
```

```4d
// One frame back, one frame forward
$error:=VID STEP FRAME(Form.video; -1)
$error:=VID STEP FRAME(Form.video; 1)
```

## A slider

Send quick, approximate seeks while the user drags, then one exact seek on release.

```4d
$error:=VID SEEK(Form.video; Form.position; 0.5)  // dragging
$error:=VID SEEK(Form.video; Form.position)  // released
```

## Repeat a part

```4d
$error:=VID SET RANGE(Form.video; 10; 15)
$error:=VID SET LOOP(Form.video; True)
$error:=VID PLAY(Form.video)
```

## Several areas

Each area has its own token, clock, volume and events. An area on a hidden page shows nothing but keeps playing: pause it when the user leaves the page.

![Four areas playing in one form](shot:wall)
