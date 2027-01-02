//%attributes = {"invisible":true}
// Plays the file named by the text file "gui_play.txt" in the temporary folder, so that the process can be measured from outside.
var $f : Object
var $w : Integer
Use (Storage)
	Storage.test:=New shared object("count"; 0; "failed"; 0)
End use 
$f:=New object("movie"; Document to text(Temporary folder+"gui_play.txt"); "quick"; False; "profile"; True; "closeOnEnd"; False)
$w:=Open form window("Player"; Plain form window; 200; 120)
SET WINDOW RECT(40; 80; 1320; 800; $w)
DIALOG("Player"; $f)
CLOSE WINDOW($w)
out("PASS")
QUIT 4D
