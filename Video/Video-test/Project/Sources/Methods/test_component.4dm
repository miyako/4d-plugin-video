//%attributes = {"invisible":true}
// cs.Video.VideoPlayer as a host project sees it, offscreen.
var $v; $w : cs.Video.VideoPlayer
var $p : Picture
var $x; $y; $token : Integer
$v:=cs.Video.VideoPlayer.new()
test_check(($v.token>0) & $v.owned; "owned token")
test_check($v.load(test_media("numbered.mp4"); New object("timeout"; 10))=0; "load")
test_check(($v.state=VID state ready) & (Abs($v.duration-10)<0.01); "ready")
test_check($v.seek(2)=0; "seek")
test_check($v.stepFrame()=0; "one step")
test_check(Abs($v.time-(61/30))<0.0001; "time")
test_check($v.stepFrame(-1)=0; "step back")
test_check(Abs($v.time-2)<0.0001; "time back")
$p:=$v.capture()
PICTURE PROPERTIES($p; $x; $y)
test_check(($x=640) & ($y=360); "current frame")
$p:=$v.capture(1.01; 320; 180)
PICTURE PROPERTIES($p; $x; $y)
test_check(($x=320) & ($y=180); "timed frame")
test_check($v.play()=VID err unsupported; "play needs a form")
test_check($v.load("nope")=VID err invalid parameter; "bad source")
test_check($v.lastError.code=VID err invalid parameter; "error detail")
$token:=$v.token
$w:=cs.Video.VideoPlayer.new($token)
test_check(Not($w.owned); "borrowed")
test_check($w.dispose()=0; "dispose borrowed")
test_check(VID Get state($token)>=0; "the borrowed token is alive")
test_check($v.dispose()=0; "dispose")
test_check($v.dispose()=0; "dispose again")
test_check(VID Get state($token)=-1; "the owned token is gone")
