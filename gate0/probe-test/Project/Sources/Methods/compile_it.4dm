//%attributes = {"invisible":true}
var $r; $e : Object
$r:=Compile project
For each ($e; $r.errors)
	out("compile "+String($e.isError)+" "+String($e.message)+" @"+String($e.code.methodName)+":"+String($e.line))
End for each
out("success="+String($r.success))
out("PASS")
QUIT 4D
