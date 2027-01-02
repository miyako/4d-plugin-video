//%attributes = {"invisible":true}
// The subform's own area: clipped by the container, scrolled, then closed while playing and minimized.
var $dir : Text
Form.step:=Form.step+1
$dir:=Form.dir
Case of
	: (Form.step=1)
		var $token : Integer
		Form.video1:=OBJECT Get value("video1")
		EXECUTE METHOD IN SUBFORM("sub"; "probe_sub_token"; $token)
		Form.video3:=$token
		probe_note("subform token="+String(Form.video3))
		probe_note("load "+String(VPROBE LOAD(Form.video3; Form.movie)))
	: (Form.step=3)
		probe_note("clipped "+VPROBE State(Form.video3)+" capture="+String(VPROBE CAPTURE(Form.video3; $dir+"10-subform.png")))
		probe_note("wheel "+String(VPROBE SET FULLSCREEN(Form.video3; 70)))
	: (Form.step=5)
		probe_note("scrolled "+VPROBE State(Form.video3)+" capture="+String(VPROBE CAPTURE(Form.video3; $dir+"11-subform-scrolled.png")))
		probe_note("minimize "+String(VPROBE SET FULLSCREEN(Form.video3; 1)))
	: (Form.step=7)
		probe_note("minimized "+VPROBE State(Form.video3))
		probe_note("restore "+String(VPROBE SET FULLSCREEN(Form.video3; 2)))
	: (Form.step=9)
		probe_note("restored "+VPROBE State(Form.video3)+" capture="+String(VPROBE CAPTURE(Form.video3; $dir+"12-restored.png")))
		CANCEL  // close while playing
End case
