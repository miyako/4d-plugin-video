//%attributes = {"invisible":true}
#DECLARE($area : Integer; $event : Text; $info : Object)
probe_note("callback area="+String($area)+" event="+$event+" info="+JSON Stringify($info)+" sameForm="+String($area=Form.video1)+" process="+String(Current process))
