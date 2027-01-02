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
		$a:=Form.video
		// A busy machine opens and starts media late: hold the step that waits for it, for 20 s in all.
		var $hold : Boolean
		If ((Form.profile=Null) & Not(Bool(Form.quick)) & (Num(Form.holds)<33))
			Case of 
				: (Form.step=1)
					$hold:=(VID Get state($a)=VID state loading) | (VID Get state(Form.small)#VID state playing)
				: (Form.step=2)
					$hold:=(VID Get state($a)#VID state playing)
				: (Form.step=9)
					$hold:=(VID Get state(Form.second)#VID state playing)
			End case 
		End if 
		If ($hold)
			Form.holds:=Num(Form.holds)+1
			out("hold "+String(Form.holds)+" after step "+String(Form.step))
			return 
		End if 
		Form.step:=Form.step+1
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
