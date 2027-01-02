//%attributes = {"invisible":true}
// Runs without a form: every command that needs no area on a form, plus the scope and error rules.
var $a; $b; $e; $w; $h; $i : Integer
var $o; $info : Object
var $c : Collection
var $p; $q : Picture
var $signal : 4D.Signal
var $movie; $vfr; $out; $t : Text
var $ok; $chapters : Boolean
ON ERR CALL("test_error"; ek global)
Use (Storage)
	Storage.test:=New shared object("count"; 0; "failed"; 0)
End use 
$movie:=test_media("numbered.mp4")
out("Video "+VID Get version+" on "+Application version(*)+", compiled="+String(Is compiled mode))

// Facts
$o:=VID Get capabilities
out(JSON Stringify($o))
test_check(($o.platform="macos") | ($o.platform="windows"); "platform")
test_check($o.features.drm=False; "nested object")
test_check(OB Get type($o.hardwareDecode; "h264")#Is undefined; "hardwareDecode")
test_check(VID Get error text(VID err out of range)="Time, range or frame out of bounds"; "error text")
test_check(VID Get error text(99)="@99@"; "unknown error text")

// Tokens
test_check(VID Get state(12345)=-1; "unknown token")
test_check(VID Get last error(0).code=VID err invalid area; "error 1 for the process")
test_check(VID Get last error(12345).code=VID err invalid area; "error 1 for the token")
$a:=VID New offscreen area
$b:=VID New offscreen area
test_check(($a>0) & ($b>$a); "tokens")
test_check(VID Get last error(0).code=0; "error cleared by the next call")
test_check(VID PLAY($a)=VID err unsupported; "play is for forms")
test_check(VID Get time($a)=0; "time when empty")
test_check(VID Get last error($a).code=VID err not ready; "not ready")
test_check(VID Get duration($a)=-1; "duration when empty")

// Input rules
test_check(VID SET SOURCE($a; "movie.mp4")=VID err invalid parameter; "relative path")
test_check(VID SET SOURCE($a; $movie; New object("nope"; 1))=VID err invalid parameter; "unknown option")
test_check(VID SET SOURCE($a; $movie; New object("volume"; "1"))=VID err invalid parameter; "option type")
test_check(VID SET SOURCE($a; $movie; New object("volume"; Null))=VID err invalid parameter; "null option")
test_check(VID SET SOURCE($a; $movie; New object("autoplay"; True))=VID err unsupported; "offscreen autoplay")
test_check(VID SET SOURCE($a; $movie+"x")=VID err file not found; "missing file")
test_check(VID Get state($a)=VID state error; "error state")
$o:=VID Get last error($a)
test_check(($o.code=3) & ($o.operation="open") & ($o.nativeDomain#""); "native error detail")

// Open, describe
test_check(VID SET SOURCE($a; $movie; New object("timeout"; 10))=0; "open")
test_check(VID Get state($a)=VID state ready; "ready")
test_check(VID Get source($a)=$movie; "source text")
$info:=VID Get media info($a)
test_check(($info.width=640) & ($info.height=360) & ($info.videoCodec="h264") & ($info.hasAudio=True); "media info")
test_check(OB Is defined($info; "hardwareDecoding") & ($info.hardwareDecoding=Null); "null flag")
test_check(Abs(VID Get duration($a)-10)<0.01; "duration")
$c:=VID Get tracks($a)
test_check(($c.length=2) & ($c.query("type = :1"; "audio").length=1); "tracks")
test_check(VID Get selected track($a; VID track audio)=$c.query("type = :1"; "audio")[0].id; "selected track")
$chapters:=VID Get capabilities.features.chapters
test_check(VID Get chapters($a).length=0; "no chapters")
test_check(VID Get last error(0).code=($chapters ? 0 : VID err unsupported); "no chapters is a success, unless the platform cannot read them")

// Cursor, frames
test_check(VID SEEK($a; 11)=VID err out of range; "seek out of range")
test_check(VID SEEK($a; 2)=0; "seek")
test_check(VID STEP FRAME($a; 3)=0; "step")
test_check(Abs(VID Get time($a)-2.1)<0.0001; "cursor")
test_check(VID STEP FRAME($a; 0)=VID err invalid parameter; "step 0")
$p:=VID Get picture($a; VID current time)
PICTURE PROPERTIES($p; $w; $h)
test_check(($w=640) & ($h=360); "current picture")
$p:=VID Get picture($a; 1.01; 320; 100)
PICTURE PROPERTIES($p; $w; $h)
test_check(($w=178) & ($h=100); "bounded picture "+String($w)+"x"+String($h))
$q:=VID Get file picture($movie; 1.01; 320; 100)
test_check(Equal pictures($p; $q; $p); "same frame from the file helper")
$p:=VID Get picture($a; 10)
test_check((Picture size($p)=0) & (VID Get last error(0).code=VID err out of range); "no frame at the end")
$out:=Temporary folder+"video 東京.png"
If (Test path name($out)=Is a document)
	DELETE DOCUMENT($out)
End if 
test_check(VID CAPTURE TO FILE($a; $out; 1.01; "png")=0; "capture")
test_check(VID CAPTURE TO FILE($a; $out; 1.01; "png")=VID err io; "never replaces")
test_check(VID CAPTURE TO FILE($a; $movie; 1.01; "png")=VID err invalid parameter; "source is protected")
READ PICTURE FILE($out; $p)
PICTURE PROPERTIES($p; $w; $h)
test_check($w=640; "captured file")
DELETE DOCUMENT($out)

// Metadata
$o:=VID Get file tags(test_media("tagged.m4a"))
test_check(($o.title="東京") & ($o.artist="Example 🎬") & ($o.track=4) & ($o.raw.length>3); "tags")
test_check(VID SET SOURCE($b; test_media("tagged.mp3"))=0; "mp3")
test_check(Picture size(VID Get artwork($b))>0; "artwork")
test_check(VID SET SOURCE($b; test_media("multilingual.mov"))=0; "mov")
$c:=VID Get chapters($b)
If ($chapters)
	test_check(($c.length=3) & ($c[1].title="第二章"); "chapters")
	test_check(VID SEEK TO CHAPTER($b; 3)=0; "chapter")
	test_check(VID Get time($b)=4; "chapter time")
Else 
	test_check($c.length=0; "no chapters here")
	test_check(VID SEEK TO CHAPTER($b; 3)=VID err unsupported; "chapter")
End if 
test_check(VID SELECT TRACK($b; VID track audio; 99)=VID err invalid parameter; "unknown track")
$o:=VID Probe file(test_media("rotated.mov"); New object("timeout"; 5))
test_check(($o.rotation=90) & ($o.width=360); "probe")
$o:=VID Probe file(test_media("corrupt.mp4"))
test_check(OB Is empty($o) & (VID Get last error(0).code=(Is macOS ? VID err backend : VID err unsupported container)); "corrupt file")

// Lifetime
test_check(VID CLEAR($b)=0; "clear")
test_check((VID Get state($b)=VID state empty) & (VID Get source($b)=""); "empty")
test_check(VID DELETE OFFSCREEN AREA($b)=0; "delete")
test_check(VID DELETE OFFSCREEN AREA($b)=VID err invalid area; "delete twice")
test_check(VID DELETE OFFSCREEN AREA($a)=0; "delete a")

// Concurrent workers
$c:=New collection
For ($i; 1; 4)
	$signal:=New signal
	$c.push($signal)
	CALL WORKER("video worker "+String($i); "test_worker"; $movie; $signal)
End for 
For each ($signal; $c)
	test_check($signal.wait(20); "worker finished")
	test_check(($signal.error=0) & ($signal.width=320) & ($signal.height=180) & ($signal.cleanup=0); "worker result")
	test_check((Not(Is compiled mode)) | $signal.preemptive; "preemptive in compiled mode")
End for each 
For ($i; 1; 4)
	KILL WORKER("video worker "+String($i))
End for 

test_component

out(String(Storage.test.count)+" checks, "+String(Storage.test.failed)+" failed")
If (Storage.test.failed=0)
	out("PASS")
End if 
QUIT 4D
