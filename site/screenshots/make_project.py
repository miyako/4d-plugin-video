#!/usr/bin/env python3
"""Writes the 4D project that the screenshots are taken from, into a scratch folder.

  python3 make_project.py OUTPUT_FOLDER CLIPS_FOLDER SHOTS_FOLDER

It is Samples/VideoSample and Component, copied, plus three small forms made here and a method that opens each
form, waits for the video and captures the window. The player's Japanese form is the sample's own form with its labels
translated. Nothing in the repository is changed. Needs Video.bundle and VideoProbe.bundle (see README.md).
"""
import json, shutil, sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
REPO = HERE.parent.parent
out, clips, shots = (Path(a).resolve() for a in sys.argv[1:4])
if out.exists():
    shutil.rmtree(out)
shutil.copytree(REPO / "Component", out / "Component", ignore=shutil.ignore_patterns("DerivedData", "Libraries", "userPreferences*"))
shutil.copytree(REPO / "Samples/VideoSample", out / "Samples/VideoSample", ignore=shutil.ignore_patterns("DerivedData", "Libraries", "Plugins", "userPreferences*"))
project = out / "Samples/VideoSample"
src = project / "Project/Sources"
plugins = project / "Plugins"
plugins.mkdir()
shutil.copytree(REPO / "Video/Video-test/Plugins/Video.bundle", plugins / "Video.bundle", symlinks=True)
shutil.copytree(REPO / "gate0/probe-test/Plugins/VideoProbe.bundle", plugins / "VideoProbe.bundle", symlinks=True)
shots.mkdir(parents=True, exist_ok=True)

NAMES = ["ridge", "harbour", "night", "desert", "snow", "dusk"]
TEXT = {
    "en": dict(catalog="Media library", poster="Frame", title="Title", album="Album", duration="Length", size="Picture", codec="Codecs",
               wall="Four areas", modes="Display modes", fit="Fit", fill="Fill", stretch="Stretch", actual="Actual size",
               events="Events", event="Event", at="Time", state="State", detail="Detail"),
    "ja": dict(catalog="メディアライブラリ", poster="フレーム", title="タイトル", album="アルバム", duration="長さ", size="画面", codec="コーデック",
               wall="4 つのエリア", modes="表示モード", fit="全体表示", fill="塗りつぶし", stretch="引き伸ばし", actual="実寸",
               events="イベント", event="イベント", at="時間", state="状態", detail="詳細"),
}
JA = {"Source": "ソース", "Load": "読み込む", "Open…": "開く…", "◀ Frame": "◀ コマ", "Play": "再生", "Frame ▶": "コマ ▶", "Stop": "停止", "Clear A–B": "A–B 解除",
      "Loop": "ループ", "Mute": "消音", "Speed": "速度", "Display": "表示", "Audio": "音声", "Subtitles": "字幕", "Volume": "音量", "Fullscreen": "全画面",
      "Save still…": "静止画…", "Thumbnails…": "サムネール…", "Tags": "タグ", "Chapters": "チャプター", "Title": "タイトル", "Video sample": "Video サンプル",
      "File path, or http(s) URL": "ファイルパスまたは http(s) URL"}


def write(path, text):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(text, encoding="utf-8")


def form(name, title, w, h, objects, method=""):
    write(src / f"Forms/{name}/form.4DForm", json.dumps({
        "$4d": {"version": "1", "kind": "form"}, "windowTitle": title, "windowSizingX": "variable", "windowSizingY": "variable",
        "windowMinWidth": 0, "windowMinHeight": 0, "windowMaxWidth": 32767, "windowMaxHeight": 32767, "width": w, "height": h,
        "rightMargin": 20, "bottomMargin": 20, "events": ["onLoad", "onUnload"], "method": "method.4dm", "pages": [None, {"objects": objects}]}, ensure_ascii=False, indent=1))
    write(src / f"Forms/{name}/method.4dm", method)


def area(x, y, w, h, **props):
    return {"type": "plugin", "pluginAreaKind": "%Video", "left": x, "top": y, "width": w, "height": h, "customProperties": props, "events": ["onPluginArea"]}


def label(text, x, y, w, size=13, bold=False):
    return {"type": "text", "text": text, "left": x, "top": y, "width": w, "height": size + 6, "fontSize": size, "fontWeight": "bold" if bold else "normal"}


def listbox(x, y, w, h, source, columns, row=None):
    lb = {"type": "listbox", "left": x, "top": y, "width": w, "height": h, "listboxType": "collection", "dataSource": source, "scrollbarHorizontal": "hidden",
          "scrollbarVertical": "automatic", "horizontalLineStroke": "transparent", "verticalLineStroke": "transparent", "columns": []}
    if row: lb["rowHeight"] = f"{row}px"
    for i, (text, expr, width, extra) in enumerate(columns):
        lb["columns"].append({"name": f"c{i}", "header": {"name": f"h{i}", "text": text}, "footer": {"name": f"f{i}"}, "dataSource": expr, "width": width, "enterable": False, **extra})
    return lb


mid = {"verticalAlign": "middle"}
for lang, t in TEXT.items():
    U = lang.upper()
    form(f"Catalog{U}", t["catalog"], 860, 560, {"list": listbox(20, 20, 820, 520, "Form.items", [
        (t["poster"], "This.poster", 150, {"dataSourceTypeHint": "picture", "pictureFormat": "proportionalCenter"}), (t["title"], "This.title", 210, mid), (t["album"], "This.album", 130, mid),
        (t["duration"], "This.duration", 80, mid), (t["size"], "This.size", 120, mid), (t["codec"], "This.codecs", 128, mid)], 80)})
    form(f"Wall{U}", t["wall"], 1000, 580, {f"v{i}": area(16 + (i % 2) * 488, 16 + (i // 2) * 278, 480, 270, muted=True, loop=True) for i in range(4)})
    modes = {}
    for i, m in enumerate(("fit", "fill", "stretch", "actual")):
        x = 20 + i * 240
        modes["l%d" % i] = label(t[m], x, 16, 220, 14, True)
        modes["v%d" % i] = area(x, 44, 220, 300, muted=True, loop=True, displayMode=i, backgroundColor=0x1B2230)
    form(f"Modes{U}", t["modes"], 980, 364, modes)
    form(f"Events{U}", t["events"], 1040, 400, {"v0": area(20, 20, 560, 315, muted=True), "list": listbox(600, 20, 420, 360, "Form.log", [
        (t["event"], "This.event", 120, {}), (t["at"], "This.time", 80, {}), (t["state"], "This.state", 60, {}), (t["detail"], "This.detail", 156, {})])})

# The sample's player in Japanese: the same form and class, other labels.
player = json.loads((src / "Forms/Player/form.4DForm").read_text(encoding="utf-8"))
def translate(o):
    if isinstance(o, dict): return {k: JA.get(v, v) if k in ("text", "windowTitle", "placeholder") and isinstance(v, str) else translate(v) for k, v in o.items()}
    return [translate(v) for v in o] if isinstance(o, list) else o
ja = translate(player)
for name, left, width in (("loop", 456, 76), ("muted", 536, 70)):  # the Japanese words are wider
    ja["pages"][1]["objects"][name].update(left=left, width=width)
write(src / "Forms/PlayerJA/form.4DForm", json.dumps(ja, ensure_ascii=False, indent=1))
shutil.copy(src / "Forms/Player/method.4dm", src / "Forms/PlayerJA/method.4dm")
cls = (src / "Classes/PlayerForm.4dm").read_text(encoding="utf-8")
for a, b in (('"Pause" : "Play"', '"一時停止" : "再生"'), ('"Fit"; "Fill"; "Stretch"; "Actual size"', '"全体表示"; "塗りつぶし"; "引き伸ばし"; "実寸"'), ('New collection("None")', 'New collection("なし")')):
    assert a in cls, a
    cls = cls.replace(a, b)
write(src / "Classes/PlayerFormJA.4dm", cls)

P = lambda p: str(p) + "/"
write(src / "DatabaseMethods/onStartup.4dm", """var $value : Text
var $ignored : Real
ON ERR CALL("shot_error"; ek global)
$ignored:=Get database parameter(User param value; $value)
If (Length($value)>0)
	EXECUTE METHOD($value)
End if 
""")
write(src / "Methods/shot_error.4dm", 'shot_out("ERROR "+String(Error)+" "+Error method+":"+String(Error line)+" "+Error formula)\n')
write(src / "Methods/shot_out.4dm", '//%attributes = {"preemptive":"capable"}\n#DECLARE($line : Text)\nLOG EVENT(Into system standard outputs; $line+Char(Line feed); Information message)\n')
write(src / "Methods/shot_clip.4dm", f'//%attributes = {{"preemptive":"capable"}}\n#DECLARE($name : Text; $lang : Text) -> $path : Text\n$path:=Convert path POSIX to system("{P(clips)}"+$name+"-"+$lang+".mov")\n')
# Runs in the form: one step of the script, after a line that says where the first area is.
write(src / "Methods/shot_do.4dm", f"""#DECLARE($what : Text; $arg : Variant)
var $e; $i; $token : Integer
$token:=(Form.player#Null) ? Form.player.token : ((Form.tokens#Null) ? Form.tokens[0] : 0)
shot_out("step "+$what+" ms="+String(Milliseconds)+" time="+String(VID Get time($token))+" state="+String(VID Get state($token))+" error="+String(VID Get last error($token).code)+" clock="+String(Form.clock)+" events="+String((Form.log#Null) ? Form.log.length : 0))
Case of 
	: ($what="focus")
		GOTO OBJECT(*; $arg)
	: ($what="redraw")
		REDRAW WINDOW(Current form window)
	: ($what="capture")
		shot_out("capture "+$arg+" "+VPROBE CAPTURE WINDOW(0; "{P(shots)}"+$arg+".png"))
	: ($what="seek")
		For ($i; 0; Form.tokens.length-1)
			$e:=VID PAUSE(Form.tokens[$i])
			$e:=VID SEEK(Form.tokens[$i]; $arg)
		End for 
	: ($what="close")
		CANCEL
End case 
""")
write(src / "Methods/shot_script.4dm", """// Worker: sends the steps of one form, each after its delay in ticks.
#DECLARE($window : Integer; $steps : Collection)
var $s : Object
For each ($s; $steps)
	DELAY PROCESS(Current process; $s.wait)
	CALL FORM($window; "shot_do"; $s.do; $s.arg)
End for each 
""")
write(src / "Methods/shot_open.4dm", """#DECLARE($form : Text; $data : Object; $steps : Collection)
var $w : Integer
var $lang : Text
$w:=Open form window($form; Plain form window; ((Get database parameter(User param value; $lang)=0) & ($lang="@ja")) ? 900 : 100; 60)
$steps.push({wait: 30; do: "close"; arg: ""})
CALL WORKER("script"; "shot_script"; $w; $steps)
DIALOG($form; $data)
CLOSE WINDOW($w)
""")
write(src / "Methods/VideoEvent.4dm", """#DECLARE($area : Integer; $event : Text; $info : Object)
If (Form#Null)
	If (Form.player#Null)
		If ($area=Form.player.token)
			Form.onVideo($event; $info)
		End if 
	Else 
		Form.log.push({event: $event; time: String($info.time; "#0.000"); state: $info.state; detail: ($event="seeked") ? "requestedTime "+String($info.requestedTime; "#0.00") : (($event="trackChange") ? $info.type+" "+String($info.trackId) : "")})
		Form.log:=Form.log
	End if 
End if 
""")
# The library: every file is opened, read and closed offscreen; no window is involved.
write(src / "Methods/shot_library.4dm", """#DECLARE($lang : Text) -> $items : Collection
var $name : Text
var $a; $e : Integer
var $tags; $info : Object
var $poster : Picture
$items:=[]
For each ($name; %s)
	$a:=VID New offscreen area
	$e:=VID SET SOURCE($a; shot_clip($name; $lang); {timeout: 10})
	If ($e=0)
		$tags:=VID Get tags($a)
		$info:=VID Get media info($a)
		$poster:=VID Get picture($a; $info.duration*0.6; 280; 150)
		$items.push({poster: $poster; title: $tags.title; album: $tags.album; duration: String($info.duration; "##0.0")+" s"; size: String($info.width)+" × "+String($info.height); codecs: $info.videoCodec+", "+$info.audioCodec})
	Else 
		shot_out("library error "+String($e))
	End if 
	$e:=VID DELETE OFFSCREEN AREA($a)
End for each 
""" % json.dumps(NAMES).replace(",", ";"))

def areas(name, count, clip, events=False):
    return f"""var $i; $e : Integer
If (Form event code=On Load)
	Form.tokens:=[]
	For ($i; 0; {count - 1})
		Form.tokens.push(OBJECT Get value("v"+String($i)))
{'''		$e:=VID SET EVENT METHOD(Form.tokens[$i]; "VideoEvent"; 0.5)
''' if events else ''}		$e:=VID SET SOURCE(Form.tokens[$i]; shot_clip({clip}; Form.lang); {{autoplay: True; muted: True; startTime: {'0' if events else '2'}}})
		If ($e#0)
			shot_out("source error "+String($e))
		End if 
	End for 
End if 
"""
for U in ("EN", "JA"):
    write(src / f"Forms/Wall{U}/method.4dm", areas("Wall", 4, '["harbour"; "desert"; "night"; "dusk"][$i]'))
    write(src / f"Forms/Modes{U}/method.4dm", areas("Modes", 4, '"ridge"'))
    write(src / f"Forms/Events{U}/method.4dm", areas("Events", 1, '"harbour"', True))

def steps(*s):
    s = [x for w, d, a in s for x in ([(w, "redraw", '""'), (12, d, a)] if d == "capture" else [(w, d, a)])]  # 4D does not repaint a covered window by itself
    return "[" + "; ".join("{wait: %d; do: \"%s\"; arg: %s}" % (w, d, a) for w, d, a in s) + "]"

run = ['#DECLARE($lang : Text)', 'var $f : Object']
def player_run(tag, close=True):
    return [
        '	$f:=($lang="ja") ? cs.PlayerFormJA.new(shot_clip("ridge"; $lang)) : cs.PlayerForm.new(shot_clip("ridge"; $lang))',
        '	$f.muted:=True',
        '	$f.tokens:=[]',
        f'	shot_open(($lang="ja") ? "PlayerJA" : "Player"; $f; ' + steps((60, "focus", '"play"'), (330, "capture", f'$lang+"-{tag}"')) + ')']
run += player_run("player")
run += ['	shot_open("Catalog"+Uppercase($lang); {items: shot_library($lang)}; ' + steps((60, "capture", '$lang+"-library"')) + ')',
        '	shot_open("Wall"+Uppercase($lang); {lang: $lang; log: []}; ' + steps((150, "capture", '$lang+"-wall"')) + ')',
        '	shot_open("Modes"+Uppercase($lang); {lang: $lang; log: []}; ' + steps((90, "seek", "15"), (60, "capture", '$lang+"-modes"')) + ')',
        '	shot_open("Events"+Uppercase($lang); {lang: $lang; log: []}; ' + steps((150, "seek", "3"), (60, "capture", '$lang+"-events"')) + ')',
        '	SET APPLICATION COLOR SCHEME("dark")']
run += player_run("player-dark")
run += ['	SET APPLICATION COLOR SCHEME("light")', 'shot_out("PASS")', 'QUIT 4D']
write(src / "Methods/shots.4dm", "\n".join(run) + "\n")
for lang in TEXT:  # one 4D process for each language: they run at the same time
    write(src / f"Methods/shots_{lang}.4dm", f'shots("{lang}")\n')
print(project / "Project/VideoSample.4DProject")
