//%attributes = {"invisible":true}
var $f : Object
var $w : Integer
var $root : 4D.Folder
$root:=Folder(Folder(fk database folder).platformPath; fk platform path)
$f:=New object("script"; "scroll")
$f.dir:=$root.parent.folder("evidence/macos").path
$f.movie:=$root.parent.parent.file("Samples/Fixtures/media/numbered.mp4").path
probe_note("dir "+$f.dir+" trace="+String(VPROBE SET TRACE($f.dir+"events-scroll.txt")))
$w:=Open form window("Probe"; Plain form window; 200; 120)
DIALOG("Probe"; $f)
CLOSE WINDOW($w)
DELAY PROCESS(Current process; 30)
out("PASS")
QUIT 4D
