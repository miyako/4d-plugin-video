//%attributes = {"invisible":true,"preemptive":"capable"}
#DECLARE($signal : 4D.Signal)
var $p : Picture
var $w; $h : Integer
$p:=VPROBE Picture out()
PICTURE PROPERTIES($p; $w; $h)
var $r : Object
$r:=VPROBE Object out()
Use ($signal)
	$signal.text:="worker picture="+String($w)+"x"+String($h)+" object="+JSON Stringify($r)+" preemptive="+String(Process info(Current process).preemptive)
End use
$signal.trigger()
