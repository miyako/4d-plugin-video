var $value : Text
var $ignored : Real
ON ERR CALL("probe_error"; ek global)
$ignored:=Get database parameter(User param value; $value)
If (Length($value)>0)
	EXECUTE METHOD($value)
End if
