// A thin wrapper over one "Video" plug-in token.
//   cs.VideoPlayer.new(OBJECT Get value("video"))   borrows the token of a form area
//   cs.VideoPlayer.new()                            creates and owns an offscreen session
// The plug-in holds all state. Commands answer with an error code, 0 for success; "lastError" has the details.

property token : Integer
property owned : Boolean

Class constructor($token : Integer)
	If (Count parameters>0)
		This.token:=$token
		This.owned:=False
	Else 
		This.token:=VID New offscreen area
		This.owned:=(This.token#0)
	End if 
	
	// Opens a local path or an HTTP(S) URL. On a form the result only says that the request was accepted.
Function load($source : Text; $options : Object) : Integer
	If ($options=Null)
		return VID SET SOURCE(This.token; $source)
	End if 
	return VID SET SOURCE(This.token; $source; $options)
	
	// Without a rate: the remembered speed.
Function play($rate : Real) : Integer
	return VID PLAY(This.token; $rate)
	
Function pause() : Integer
	return VID PAUSE(This.token)
	
Function toggle() : Integer
	If ((This.state=VID state playing) | (This.state=VID state buffering))
		return This.pause()
	End if 
	return This.play()
	
Function stop() : Integer
	return VID STOP(This.token)
	
	// A tolerance of 0 (or none) asks for the exact frame.
Function seek($seconds : Real; $tolerance : Real) : Integer
	return VID SEEK(This.token; $seconds; $tolerance)
	
Function stepFrame($frames : Integer) : Integer
	return VID STEP FRAME(This.token; (Count parameters=0) ? 1 : $frames)
	
	// The current frame without a time, else the frame shown at that time. An empty picture on failure.
Function capture($seconds : Real; $width : Integer; $height : Integer) : Picture
	return VID Get picture(This.token; (Count parameters=0) ? VID current time : $seconds; $width; $height)
	
Function get time() : Real
	return VID Get time(This.token)
	
	// -1 when unknown or live
Function get duration() : Real
	return VID Get duration(This.token)
	
Function get rate() : Real
	return VID Get rate(This.token)
	
Function set rate($rate : Real)
	var $ignored : Integer
	$ignored:=VID SET RATE(This.token; $rate)
	
Function get volume() : Real
	return VID Get volume(This.token)
	
Function set volume($volume : Real)
	var $ignored : Integer
	$ignored:=VID SET VOLUME(This.token; $volume)
	
Function get muted() : Boolean
	return VID Get muted(This.token)=1
	
Function set muted($muted : Boolean)
	var $ignored : Integer
	$ignored:=VID SET MUTED(This.token; $muted)
	
Function get state() : Integer
	return VID Get state(This.token)
	
Function get loop() : Boolean
	return VID Get loop(This.token)=1
	
Function set loop($loop : Boolean)
	var $ignored : Integer
	$ignored:=VID SET LOOP(This.token; $loop)
	
Function get lastError() : Object
	return VID Get last error(This.token)
	
	// Deletes an owned offscreen session. A borrowed form area belongs to its form. Safe to call again.
Function dispose() : Integer
	var $error : Integer
	If (This.owned)
		This.owned:=False
		$error:=VID DELETE OFFSCREEN AREA(This.token)
	End if 
	This.token:=0
	return $error
