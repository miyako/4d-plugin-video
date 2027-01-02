// Called by the plug-in in the context of the form that owns the area.
#DECLARE($area : Integer; $event : Text; $info : Object)
If (Form#Null)
	If ($area=Form.player.token)
		Form.onVideo($event; $info)
	End if 
End if 
