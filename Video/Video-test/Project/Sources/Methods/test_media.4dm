//%attributes = {"invisible":true,"preemptive":"capable"}
// Platform path of a generated fixture (Samples/Fixtures/media).
#DECLARE($name : Text) -> $path : Text
var $root : 4D.Folder
$root:=Folder(Folder(fk database folder).platformPath; fk platform path).parent.parent
$path:=$root.file("Samples/Fixtures/media/"+$name).platformPath
