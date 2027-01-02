//%attributes = {"invisible":true}
var $e : Object
For each ($e; Last errors)
	out("4D ERROR "+String($e.errCode)+" "+String($e.message))
End for each
out("  in "+ERROR METHOD+" line "+String(ERROR LINE))
QUIT 4D
