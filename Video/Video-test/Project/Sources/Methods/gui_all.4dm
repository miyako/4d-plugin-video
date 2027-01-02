//%attributes = {"invisible":true}
var $f : Object
var $w; $i : Integer
Use (Storage)
	Storage.test:=New shared object("count"; 0; "failed"; 0)
	Storage.movie:=New shared object("path"; test_media("numbered.mp4"))
End use 
$f:=New object("movie"; test_media("numbered.mp4"); "quick"; False; "closeOnEnd"; False)
$f.dir:=Folder(Folder(fk database folder).platformPath; fk platform path).parent.parent.folder("gate0/evidence/"+(Is macOS ? "macos" : "windows")+"/plugin").path
$w:=Open form window("Player"; Plain form window; 200; 120)
DIALOG("Player"; $f)
CLOSE WINDOW($w)
test_check($f.log.indexOf("ended")>=0; "closed from ended")
test_check(VID Get state($f.video)=-1; "token is dead after the form")
DELAY PROCESS(Current process; 20)
out("after close: "+VPROBE CAPTURE WINDOW(0; ""))
For ($i; 1; 20)
	$f:=New object("movie"; test_media("numbered.mp4"); "quick"; True; "round"; $i)
	$w:=Open form window("Player"; Plain form window; 200; 120)
	DIALOG("Player"; $f)
	CLOSE WINDOW($w)
End for 
DELAY PROCESS(Current process; 20)
out("after 20 more: "+VPROBE CAPTURE WINDOW(0; ""))
out(String(Storage.test.count)+" checks, "+String(Storage.test.failed)+" failed")
If (Storage.test.failed=0)
	out("PASS")
End if 
QUIT 4D
