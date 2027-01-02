var $a; $e : Integer
Case of 
	: (Form event code=On Load)
		Form.step:=0
		Form.log:=New collection
		Form.timeEvents:=0
		Form.mark:=Milliseconds
		Form.video:=OBJECT Get value("video")
		Form.small:=OBJECT Get value("small")
		Case of 
			: (Form.profile#Null)
				$e:=VID SET SOURCE(Form.video; Form.movie; New object("autoplay"; True; "volume"; 0.01))
				SET TIMER(60*5)
			: (Form.quick)
				$e:=VID SET SOURCE(Form.video; Form.movie; New object("autoplay"; Form.round%3>0; "muted"; True))
				SET TIMER(1+((Form.round%4)*8))
			Else 
				test_check((Num(Form.video)>0) & (Num(Form.small)>0); "tokens are available in On Load")
				SET TIMER(36)
		End case 
	: (Form event code=On Unload)
		out("unload")
	: (Form event code=On Timer)
		Form.step:=Form.step+1
		$a:=Form.video
		Case of 
			: (Form.profile#Null)
				out("profile "+String(Form.step*5)+" s: time="+String(VID Get time($a))+" state="+String(VID Get state($a)))
				If (Form.step=5)
					$e:=VID PAUSE($a)
				End if 
				If (Form.step=7)
					CANCEL
				End if 
			: (Form.quick)
				CANCEL
			Else 
				out("step "+String(Form.step)+" page="+String(FORM Get current page)+" state="+String(VID Get state($a))+" time="+String(VID Get time($a)))
				gui_step($a)
		End case 
End case 
