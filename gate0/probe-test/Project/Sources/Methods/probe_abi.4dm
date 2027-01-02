//%attributes = {"invisible":true}
var $o; $q : Object
var $c : Collection
var $p : Picture
var $w; $h : Integer
var $s : 4D.Signal
out("version "+Application version(*)+" compiled="+String(Is compiled mode))
out("long "+String(VPROBE Long(-2147483648))+" "+String(VPROBE Long(2147483647)))
out("real 8:8 "+String(VPROBE Real 88(1.5)))
out("text "+VPROBE Text("東京🎬é"))
$o:=New object("b"; True; "r"; 1.5; "i"; 3; "t"; "x"; "n"; Null; "o"; New object; "c"; New collection(1; 2))
out("objin "+VPROBE Object in($o))
out("objin omitted? "+VPROBE Object in(Null))
$q:=VPROBE Object out()
out("objout "+JSON Stringify($q)+" nullkind="+String(Value type($q.hardwareDecoding)))
$c:=VPROBE Collection out()
out("collout "+JSON Stringify($c))
$p:=VPROBE Picture out()
PICTURE PROPERTIES($p; $w; $h)
out("picture "+String($w)+"x"+String($h))
$s:=New signal
out("kind "+String(Value type($q.live))+" "+String(Value type($q.duration)))
CALL WORKER("w1"; "probe_worker"; $s)
out("signal "+String($s.wait(10))+" "+String($s.text))
out("PASS")
If (Application info.headless)
	QUIT 4D
End if
