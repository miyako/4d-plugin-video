//%attributes = {"invisible":true}
#DECLARE($name : Text; $which : Integer)
out("  capture "+$name+": "+VPROBE CAPTURE WINDOW($which; Form.dir+$name+".png"))
