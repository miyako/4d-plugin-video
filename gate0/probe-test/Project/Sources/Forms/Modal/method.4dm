Case of
	: (Form event code=On Load)
		SET TIMER(40)
	: (Form event code=On Timer)
		SET TIMER(0)
		Form.modalCapture:=VPROBE CAPTURE(Form.parent.video1; Form.parent.dir+"07-under-modal.png")
		ACCEPT
End case
