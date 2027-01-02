//%attributes = {"invisible":true,"preemptive":"capable"}
#DECLARE($ok : Boolean; $name : Text)
Use (Storage.test)
	Storage.test.count:=Storage.test.count+1
	If (Not($ok))
		Storage.test.failed:=Storage.test.failed+1
	End if 
End use 
If (Not($ok))
	out("FAIL "+$name)
End if 
