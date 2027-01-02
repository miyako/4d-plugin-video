// Behavior of the Player form. The plug-in owns the playback state: this class only mirrors what the controls show.

property player : cs.Video.VideoPlayer
property source; clock; status; tags : Text
property scrubber; volume; chapterIndex : Integer
property loop; muted; dragging; seeking : Boolean
property markA; markB : Real
property speeds; displays; audios; subtitles; chapter : Object
property chapters : Collection
property artwork : Picture

Class constructor($source : Text)
	This.source:=$source
	This.status:="Open a file, type a URL or drop a file on the picture."
	This.volume:=60
	This.loop:=False
	This.muted:=False
	This.speeds:=New object("values"; New collection("0.25"; "0.5"; "1"; "1.5"; "2"; "4"); "index"; 2)
	This.displays:=New object("values"; New collection("Fit"; "Fill"; "Stretch"; "Actual size"); "index"; 0)
	This._reset()
	
	// What belongs to one source
Function _reset()
	var $none : Picture
	This.clock:=""
	This.scrubber:=0
	This.dragging:=False
	This.seeking:=False
	This.markA:=-1
	This.markB:=-1
	This.tags:=""
	This.artwork:=$none
	This.chapters:=New collection
	This.audios:=New object("values"; New collection("–"); "index"; 0; "ids"; New collection(0))
	This.subtitles:=New object("values"; New collection("None"); "index"; 0; "ids"; New collection(0))
	
Function onLoad()
	// The token is the value of the area object. It exists from On Load to On Unload.
	This.player:=cs.Video.VideoPlayer.new(OBJECT Get value("video"))
	This._check(VID SET EVENT METHOD(This.player.token; "VideoEvent"; 0.1))
	This._enable()
	If (This.source#"")
		This.load()
	End if 
	
Function load()
	This._reset()
	This._check(This.player.load(This.source; New object("autoplay"; True; "volume"; This.volume/100; "muted"; This.muted)))
	This._enable()
	
	// Every command answers with a code; the explanation is shown, not the number.
Function _check($error : Integer) : Boolean
	If ($error#0)
		This._explain($error)
	End if 
	return $error=0
	
Function _explain($error : Integer)
	var $help : Text
	Case of 
		: ($error=VID err file not found)
			$help:="Check the path, and that the disk is connected."
		: (($error=VID err unsupported container) | ($error=VID err unsupported codec))
			$help:="This system cannot decode the file. Convert it to MP4 with H.264 and AAC."
		: ($error=VID err codec missing)
			$help:="Install the codec extension from the Microsoft Store, or the Media Feature Pack on Windows N."
		: (($error=VID err timeout) | ($error=VID err io))
			$help:="Check access to the file, or the connection, and load it again."
		: ($error=VID err invalid parameter)
			$help:="Use a full path or an http(s) address."
		: ($error=VID err out of range)
			$help:="There is no frame there."
	End case 
	This.status:=VID Get error text($error)+". "+$help
	
Function _time($seconds : Real) : Text
	var $s : Integer
	$s:=Int($seconds)
	return String($s\60; "#0")+":"+String($s%60; "00")+"."+String(Int(($seconds-$s)*100); "00")
	
Function _show($time : Real)
	var $duration : Real
	$duration:=This.player.duration
	If ($duration>0)
		This.clock:=This._time($time)+" / "+This._time($duration)
		If (Not(This.dragging))
			This.scrubber:=Round($time/$duration*1000; 0)
		End if 
	Else 
		This.clock:=This._time($time)+" / "+(Bool(VID Get media info(This.player.token).live) ? "LIVE" : "unknown")
	End if 
	
	// Only what the current media allows can be used.
Function _enable()
	var $info : Object
	var $open; $seekable : Boolean
	var $name : Text
	$info:=VID Get media info(This.player.token)
	$open:=($info.duration#Null) & (This.player.state>=VID state ready) & (This.player.state<=VID state ended)
	$seekable:=$open & Bool($info.seekable)
	For each ($name; New collection("play"; "stop"; "speeds"; "fullscreen"))
		OBJECT SET ENABLED(*; $name; $open)
	End for each 
	OBJECT SET ENABLED(*; "save"; $open & Bool($info.hasVideo))
	For each ($name; New collection("scrubber"; "markA"; "markB"; "clearRange"; "loop"))
		OBJECT SET ENABLED(*; $name; $seekable)
	End for each 
	For each ($name; New collection("stepBack"; "stepForward"; "thumbs"))
		OBJECT SET ENABLED(*; $name; $seekable & Bool($info.hasVideo))
	End for each 
	OBJECT SET ENABLED(*; "audios"; $open & (This.audios.ids.length>1))
	OBJECT SET ENABLED(*; "subtitles"; $open & (This.subtitles.ids.length>1))
	
Function _describe()
	var $tags; $info; $track; $menu : Object
	var $name : Text
	$tags:=VID Get tags(This.player.token)
	This.tags:=""
	For each ($name; New collection("title"; "artist"; "album"; "date"; "genre"; "comment"))
		If (String($tags[$name])#"")
			This.tags:=This.tags+$tags[$name]+Char(Carriage return)
		End if 
	End for each 
	This.artwork:=VID Get artwork(This.player.token)
	This.chapters:=VID Get chapters(This.player.token)
	This.audios:=New object("values"; New collection; "index"; 0; "ids"; New collection)
	This.subtitles:=New object("values"; New collection("None"); "index"; 0; "ids"; New collection(0))
	For each ($track; VID Get tracks(This.player.token))
		$menu:=($track.type="audio") ? This.audios : (($track.type="subtitle") ? This.subtitles : Null)
		If ($menu#Null)
			$menu.values.push(String($track.id)+" "+(($track.title#"") ? $track.title : $track.language)+" "+$track.codec)
			$menu.ids.push($track.id)
		End if 
	End for each 
	If (This.audios.ids.length=0)
		This.audios:=New object("values"; New collection("–"); "index"; 0; "ids"; New collection(0))
	Else 
		This.audios.index:=Choose(This.audios.ids.indexOf(VID Get selected track(This.player.token; VID track audio))<0; 0; This.audios.ids.indexOf(VID Get selected track(This.player.token; VID track audio)))
	End if 
	$info:=VID Get media info(This.player.token)
	This.status:=$info.container+"  "+(($info.hasVideo) ? String($info.width)+" × "+String($info.height)+"  "+$info.videoCodec : "audio only")+"  "+$info.audioCodec
	
	// Events of the plug-in
Function onVideo($event : Text; $info : Object)
	Case of 
		: ($event="ready")
			This._describe()
			This._enable()
			This._show($info.time)
		: ($event="seeked")
			This.seeking:=False
			This._show($info.time)
		: ($event="time")
			This._show($info.time)
		: ($event="error")
			This._explain($info.code)
			This._enable()
		: ($event="ended")
			This._show($info.time)
		: ($event="dropFile")
			This.source:=$info.path
			This.load()
	End case 
	OBJECT SET TITLE(*; "play"; ((This.player.state=VID state playing) | (This.player.state=VID state buffering)) ? "Pause" : "Play")
	
	// Dragging: quick approximate seeks, one at a time. The timer notices the release and asks for the exact frame.
Function _drag()
	This.dragging:=True
	If (Not(This.seeking))
		This.seeking:=(This.player.seek(This._scrubbed(); 0.5)=0)
	End if 
	SET TIMER(6)
	
Function _scrubbed() : Real
	var $duration : Real
	$duration:=This.player.duration
	return (This.scrubber>=1000) ? ($duration-0.001) : ($duration*This.scrubber/1000)
	
Function onTimer()
	var $x; $y; $button : Real
	MOUSE POSITION($x; $y; $button)
	If ($button=0)
		SET TIMER(0)
		If (This.dragging)
			This.dragging:=False
			This._check(This.player.seek(This._scrubbed(); 0))
		End if 
	End if 
	
Function _range()
	If ((This.markA>=0) & (This.markB>This.markA))
		If (This._check(VID SET RANGE(This.player.token; This.markA; This.markB)))
			This.status:="Range "+This._time(This.markA)+" – "+This._time(This.markB)
		End if 
	Else 
		This.status:="Set both A and a later B."
	End if 
	
Function onControl($name : Text)
	var $token : Integer
	var $path : Text
	$token:=This.player.token
	Case of 
		: ($name="open")
			ARRAY TEXT($files; 0)
			$path:=Select document(""; ""; "Choose a video or audio file"; 0; $files)
			If (OK=1)
				This.source:=$files{1}
				This.load()
			End if 
		: ($name="load")
			This.load()
		: ($name="play")
			This._check(This.player.toggle())
		: ($name="stop")
			This._check(This.player.stop())
		: ($name="stepBack")
			This._check(This.player.stepFrame(-1))
		: ($name="stepForward")
			This._check(This.player.stepFrame(1))
		: ($name="scrubber")
			This._drag()
		: ($name="markA")
			This.markA:=This.player.time
			This._range()
		: ($name="markB")
			This.markB:=This.player.time
			This._range()
		: ($name="clearRange")
			This.markA:=-1
			This.markB:=-1
			If (This._check(VID CLEAR RANGE($token)))
				This.status:="Whole media"
			End if 
		: ($name="loop")
			This._check(VID SET LOOP($token; This.loop))
		: ($name="muted")
			This._check(VID SET MUTED($token; This.muted))
		: ($name="volume")
			This._check(VID SET VOLUME($token; This.volume/100))
		: ($name="speeds")
			This._check(VID SET RATE($token; Num(This.speeds.values[This.speeds.index]; ".")))
		: ($name="displays")
			This._check(VID SET DISPLAY MODE($token; This.displays.index))
		: ($name="audios")
			This._check(VID SELECT TRACK($token; VID track audio; This.audios.ids[This.audios.index]))
		: ($name="subtitles")
			If (This.subtitles.index=0)
				This._check(VID SET SUBTITLES VISIBLE($token; False))
			Else 
				If (This._check(VID SELECT TRACK($token; VID track subtitle; This.subtitles.ids[This.subtitles.index])))
					This._check(VID SET SUBTITLES VISIBLE($token; True))
				End if 
			End if 
		: ($name="fullscreen")
			This._check(VID SET FULLSCREEN($token; True))
		: ($name="chapters")
			If (This.chapterIndex>0)
				This._check(VID SEEK TO CHAPTER($token; This.chapterIndex))
			End if 
		: ($name="save")
			$path:=Select document(""; ".png"; "Save the current frame"; File name entry)
			If (OK=1)
				$path:=(Document="@.png") ? Document : Document+".png"
				If (This._check(VID CAPTURE TO FILE($token; $path; VID current time; "png")))
					This.status:="Saved."
				End if 
			End if 
		: ($name="thumbs")
			$path:=Select folder("Folder for the thumbnails")
			If (OK=1)
				This.status:="Saving thumbnails…"
				CALL WORKER("Video thumbnails"; "makeThumbnails"; This.source; $path; 10; Current form window)
			End if 
	End case 
