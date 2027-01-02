//%attributes = {"invisible":true,"preemptive":"capable"}
// The worker example of the manual, plus the process facts the test needs.
#DECLARE($path : Text; $signal : 4D.Signal)
var $a; $err; $state; $mode : Integer
var $name : Text
var $time : Real
var $info : Object
var $poster : Picture
var $w; $h : Integer
$a:=VID New offscreen area
$err:=VID SET SOURCE($a; $path; New object("timeout"; 10))
$poster:=VID Get picture($a; 1.01; 320; 180)
PICTURE PROPERTIES($poster; $w; $h)
$info:=Process info(Current process)
Use ($signal)
	$signal.error:=$err
	$signal.width:=$w
	$signal.height:=$h
	$signal.title:=String(VID Get tags($a).encoder)
	$signal.preemptive:=$info.preemptive
	$signal.cleanup:=VID DELETE OFFSCREEN AREA($a)
End use 
$signal.trigger()
