//%attributes = {"invisible":true}
#DECLARE($what : Text) -> $token : Integer
$token:=OBJECT Get value("inner")
If ($what="open")
	test_check(VID SET SOURCE($token; Storage.movie.path; New object("autoplay"; True))=0; "inner source")
End if 
