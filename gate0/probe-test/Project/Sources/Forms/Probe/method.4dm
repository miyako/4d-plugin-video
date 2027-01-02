var $dir; $n : Text
var $l; $t; $r; $b : Integer
Case of
	: (Form event code=On Load)
		Form.step:=0
		SET TIMER(30)
	: (Form event code=On Unload)
		probe_note("unload")
	: ((Form event code=On Timer) & (String(Form.script)="scroll"))
		probe_scroll_step
	: (Form event code=On Timer)
		Form.step:=Form.step+1
		$n:=String(Form.step; "00")
		$dir:=Form.dir
		Case of
			: (Form.step=1)
				probe_note("object value="+String(OBJECT Get value("video1"))+" variable video2="+String(video2)+" pointer="+String(OBJECT Get pointer(Object named; "video1")->))
				Form.video1:=OBJECT Get value("video1")
				Form.video2:=OBJECT Get value("video2")
				probe_note("bound Form.video1="+String(Form.video1)+" type="+String(Value type(Form.video1))+" video2="+String(Form.video2)+" page="+String(FORM Get current page))
				probe_note("method "+String(VPROBE SET METHOD(Form.video1; "probe_callback")))
				probe_note("load "+String(VPROBE LOAD(Form.video1; Form.movie)))
			: (Form.step=3)
				probe_note(VPROBE Views(Form.video1))
				probe_note("state "+VPROBE State(Form.video1)+" capture="+String(VPROBE CAPTURE(Form.video1; $dir+"01-page1.png")))
			: (Form.step=4)
				GET WINDOW RECT($l; $t; $r; $b)
				SET WINDOW RECT($l; $t; $r+120; $b+60)
			: (Form.step=5)
				probe_note("resized "+VPROBE State(Form.video1)+" capture="+String(VPROBE CAPTURE(Form.video1; $dir+"02-resized.png")))
				FORM GOTO PAGE(2)
			: (Form.step=6)
				probe_note("page2 v1 "+VPROBE State(Form.video1)+" capture="+String(VPROBE CAPTURE(Form.video1; $dir+"03-page2.png")))
				probe_note("video2="+String(Form.video2)+" load="+String(VPROBE LOAD(Form.video2; Form.movie)))
			: (Form.step=8)
				probe_note("page2 v2 "+VPROBE State(Form.video2)+" capture="+String(VPROBE CAPTURE(Form.video2; $dir+"04-page2-second.png")))
				FORM GOTO PAGE(1)
			: (Form.step=9)
				probe_note("back "+VPROBE State(Form.video1)+" v2 "+VPROBE State(Form.video2)+" capture="+String(VPROBE CAPTURE(Form.video1; $dir+"05-back-page1.png")))
				OBJECT SET VISIBLE(*; "video1"; False)
			: (Form.step=10)
				probe_note("hidden "+VPROBE State(Form.video1)+" capture="+String(VPROBE CAPTURE(Form.video1; $dir+"06-hidden.png")))
				OBJECT SET VISIBLE(*; "video1"; True)
			: (Form.step=11)
				var $o : Object
				$o:=New object("parent"; Form)
				var $w : Integer
				$w:=Open form window("Modal"; Movable form dialog box)
				DIALOG("Modal"; $o)
				CLOSE WINDOW($w)
				probe_note("modal capture="+String($o.modalCapture))
			: (Form.step=12)
				OBJECT MOVE(*; "video1"; 0; 60)
			: (Form.step=13)
				probe_note("moved "+VPROBE State(Form.video1)+" capture="+String(VPROBE CAPTURE(Form.video1; $dir+"08-moved.png")))
				GOTO OBJECT(*; "video1")
			: (Form.step=14)
				probe_note("focus="+OBJECT Get name(Object with focus))
				CANCEL
		End case
End case
