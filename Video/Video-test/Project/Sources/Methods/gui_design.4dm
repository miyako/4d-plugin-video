//%attributes = {"invisible":true}
Use (Storage)
	Storage.test:=New shared object("count"; 0; "failed"; 0)
End use 
FORM EDIT("Player")
DELAY PROCESS(Current process; 150)
out(VPROBE CAPTURE WINDOW(0; Folder(Folder(fk database folder).platformPath; fk platform path).parent.parent.folder("gate0/evidence/macos/plugin").path+"00-design.png"))
out("PASS")
QUIT 4D
