#!/usr/bin/env python3
"""python3 check_examples.py PROJECT: adds every example of the command reference to a scratch copy of the demo project
(see make_project.py) as a method, with a method that compiles the project and prints what the compiler says."""
import json, subprocess, sys
from pathlib import Path
here = Path(__file__).resolve().parent
methods = Path(sys.argv[1]).parent / "Sources/Methods"
notes = json.loads(subprocess.run(["node", "-e", f"import('{here.parent}/src/reference/notes.mjs').then(m=>console.log(JSON.stringify(m.notes)))"], capture_output=True, text=True, check=True).stdout)
head = """var $a; $e; $id; $mode : Integer
var $path; $text : Text
var $seconds; $percent; $rate; $volume : Real
var $looping; $silent; $full; $on : Boolean
var $info; $tags; $error; $chapter : Object
var $tracks : Collection
var $picture : Picture
"""
for i, (name, n) in enumerate(notes.items()):
    (methods / f"example_{i:02}.4dm").write_text(f"// {name}\n{head}{n['code']}\n", encoding="utf-8")
(methods / "compile_examples.4dm").write_text("""var $r; $x : Object
$r:=Compile project
For each ($x; $r.errors)
	shot_out((Bool($x.isError) ? "ERROR " : "warning ")+String($x.code.path)+":"+String($x.line)+" "+String($x.message))
End for each 
shot_out("compiled "+String($r.success))
shot_out("PASS")
QUIT 4D
""", encoding="utf-8")
print(len(notes), "examples")
