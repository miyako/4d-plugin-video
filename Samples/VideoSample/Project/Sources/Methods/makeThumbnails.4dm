//%attributes = {"preemptive":"capable"}
// Worker: saves evenly spaced frames without touching the player. The session is released even when opening failed.
#DECLARE($source : Text; $folder : Text; $count : Integer; $window : Integer)
var $video : cs.Video.VideoPlayer
var $error; $i; $saved : Integer
var $message : Text
$video:=cs.Video.VideoPlayer.new()
$error:=$video.load($source; New object("timeout"; 30))
If ($error=0)
	If ($video.duration<=0)
		$error:=VID err unsupported
	Else 
		For ($i; 0; $count-1)
			If ($error=0)
				$error:=VID CAPTURE TO FILE($video.token; $folder+String($i+1; "000")+".jpg"; $video.duration*$i/$count; "jpeg")
				If ($error=0)
					$saved:=$saved+1
				End if 
			End if 
		End for 
	End if 
End if 
$message:=String($saved)+" thumbnails saved."
If ($error#0)
	$message:=$message+" "+VID Get error text($error)+"."
End if 
$error:=$video.dispose()
CALL FORM($window; "showStatus"; $message)
