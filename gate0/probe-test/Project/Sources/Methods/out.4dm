//%attributes = {"invisible":true,"preemptive":"capable"}
#DECLARE($line : Text)
LOG EVENT(Into system standard outputs; $line+Char(Line feed); Information message)
