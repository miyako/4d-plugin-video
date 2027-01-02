var $event : Object
$event:=FORM Event
Case of 
	: ($event.code=On Load)
		Form.onLoad()
	: ($event.code=On Timer)
		Form.onTimer()
	: ($event.objectName=Null)
	: (($event.code=On Clicked) | ($event.code=On Data Change) | ($event.code=On Double Clicked))
		Form.onControl($event.objectName)
End case 
