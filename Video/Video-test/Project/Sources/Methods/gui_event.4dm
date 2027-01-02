//%attributes = {"invisible":true}
#DECLARE($area : Integer; $event : Text; $info : Object)
If ($event="time")
	Form.timeEvents:=Form.timeEvents+1
Else 
	Form.log.push($event)
	out("  event "+$event+" t="+String($info.time; "##0.000")+" state="+String($info.state)+" seq="+String($info.sequence)+" after="+String(Milliseconds-Form.mark)+"ms process="+String(Current process)+(($info.code#Null) ? " code="+String($info.code)+" "+$info.message : ""))
End if 
If (($event="ended") & Form.closeOnEnd)
	CANCEL
End if 
