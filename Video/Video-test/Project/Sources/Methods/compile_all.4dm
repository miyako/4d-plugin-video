//%attributes = {"invisible":true}
// Compiles the component first (a compiled host loads only compiled components), then this project.
var $r; $e : Object
var $ok : Boolean
var $root : 4D.Folder
$root:=Folder(Folder(fk database folder).platformPath; fk platform path)
$ok:=True
For each ($r; New collection(Compile project($root.parent.parent.file("Component/Project/VideoPlayer.4DProject"); New object("plugins"; $root.folder("Plugins"))); Compile project))
	For each ($e; $r.errors)
		out("compile "+String($e.isError)+" "+String($e.message)+" @"+String($e.code.methodName)+String($e.code.className)+":"+String($e.line))
	End for each 
	out("success="+String($r.success))
	$ok:=$ok & $r.success
End for each 
If ($ok)
	out("PASS")
End if 
QUIT 4D
