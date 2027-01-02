## Fill a library

Open each file once, take what you need, and close it.

```4d
#DECLARE($paths : Collection) -> $items : Collection
var $path : Text
var $a; $error : Integer
var $tags; $info : Object
var $poster : Picture
$items:=New collection
For each ($path; $paths)
	$a:=VID New offscreen area
	$error:=VID SET SOURCE($a; $path; New object("timeout"; 10))
	If ($error=0)
		$tags:=VID Get tags($a)
		$info:=VID Get media info($a)
		$poster:=VID Get picture($a; $info.duration*0.6; 280; 150)
		$items.push(New object("title"; $tags.title; "duration"; $info.duration; "poster"; $poster))
	End if 
	$error:=VID DELETE OFFSCREEN AREA($a)
End for each 
```

![A list of media files with a frame, title, length, size and codecs](shot:library)

*A list box filled this way.*

## In a worker

Give the worker a path, never the token of a form. Large files and network sources belong in a worker, because the calls wait for their result.

## One value from one file

`VID Probe file`, `VID Get file tags` and `VID Get file picture` need no token. Each one opens and closes the file, so for several values the session above is faster.

## On the cursor

An offscreen session has a position but no clock: `VID SEEK` and `VID STEP FRAME` move it, and `VID Get picture` with `VID current time` reads the frame there. Playback, volume, display and event commands return 11.
