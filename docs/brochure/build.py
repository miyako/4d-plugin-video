#!/usr/bin/env python3
"""Builds the brochure, A4, eight pages: Video-brochure.pdf (English) and Video-brochure.ja.pdf.

  python3 docs/brochure/build.py             # both PDFs
  python3 docs/brochure/build.py --preview   # also page PNGs in .build/<lang>-N.png (needs pdftoppm)

The text is in strings/<lang>.json. The platform status comes from site/status.json and the command list from
commands.json, so they follow the site and the plug-in. The windows are the captures in site/src/assets/shots.
Chrome or Chromium prints the PDF: --chrome, $CHROME or the usual places.
"""
import argparse, html, json, os, re, shutil, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent.parent
BUILD = HERE / ".build"
PAGES = 8
GITHUB = "https://github.com/miyako/4d-plugin-video"
esc = html.escape


def chrome(explicit):
    for c in (explicit, os.environ.get("CHROME"), shutil.which("google-chrome"), shutil.which("chromium"),
              "/Applications/Google Chrome.app/Contents/MacOS/Google Chrome", "/Applications/Chromium.app/Contents/MacOS/Chromium"):
        if c and Path(c).exists():
            return c
    sys.exit("Chrome or Chromium not found: pass --chrome or set CHROME")


def code(text):
    """Colors for 4D code: comments, strings, plug-in commands, keywords."""
    rule = re.compile(r'(?P<c>//.*)|(?P<s>"[^"]*")|(?P<v>VID [A-Z]+(?: [A-Z]+)*)|(?P<k>\b(?:Case of|End case)\b|#DECLARE)')
    out, at = "", 0
    for m in rule.finditer(text):
        out += esc(text[at:m.start()]) + f'<span class="{m.lastgroup}">{esc(m.group())}</span>'
        at = m.end()
    return out + esc(text[at:])


LOAD = '''
Form.video:=OBJECT Get value("video")
$error:=VID SET EVENT METHOD(Form.video; "VideoEvent"; 0.25)
$error:=VID SET SOURCE(Form.video; $path; New object("autoplay"; True))'''
EVENT = '''
#DECLARE($area : Integer; $event : Text; $info : Object)
Case of
	: ($event="ready")
		Form.duration:=$info.duration
	: ($event="time")
		Form.position:=$info.time
	: ($event="error")
		Form.status:=$info.message
End case'''


def page_html(lang):
    t = json.loads((HERE / f"strings/{lang}.json").read_text("utf-8"))
    status = json.loads((ROOT / "site/status.json").read_text("utf-8"))
    commands = json.loads((ROOT / "commands.json").read_text("utf-8"))["commands"]
    themes = json.loads((ROOT / "site/src/generated/site.json").read_text("utf-8"))["themes"]
    if not t["p6h"].startswith(str(len(commands))):
        sys.exit(f"strings/{lang}.json: p6h does not say {len(commands)} commands")
    names = {x["en"]: x[lang] for x in themes}
    grouped = {k: [c["name"] for c in commands if c["theme"] == k] for k in names}
    if sum(map(len, grouped.values())) != len(commands):
        sys.exit("a command has a theme that the site does not know")
    v = {k: esc(s) for k, s in t.items() if isinstance(s, str)}
    v.update(
        css=(HERE / "brochure.css").as_uri(), art=(HERE / "images/art").as_uri(), shots=(ROOT / f"site/src/assets/shots/{lang}").as_uri(),
        short=esc(status["short"][lang]), updated=esc(status["updated"]), github=GITHUB, github_short=GITHUB.removeprefix("https://"),
        release=f'<p class="lead" style="margin-top:2mm"><a href="{esc(r["url"])}">{esc(t["p8r"])} {esc(r["version"])}</a></p>' if (r := status["release"]) else "",
        facts="".join(f"<div><strong>{esc(a)}</strong>{esc(b)}</div>" for a, b in t["p2l"]),
        formats="<tr>" + "".join(f"<th>{esc(c)}</th>" for c in t["p7head"]) + "</tr>" + "".join("<tr>" + "".join(f"<td>{esc(c)}</td>" for c in r) + "</tr>" for r in t["p7rows"]),
        good="".join(f"<li>{esc(x)}</li>" for x in t["p7l"]),
        commands="".join(f"<section><h3>{esc(names[k])}</h3>" + "".join(f"<p>{esc(n)}</p>" for n in g) + "</section>" for k, g in grouped.items()),
        status="".join(f'<li><span class="state {i["state"]}">{esc(t["states"][i["state"]])}</span><div><strong>{esc(i["name"][lang])}</strong><p>{esc(i["text"][lang])}</p></div></li>' for i in status["items"]),
        untested="".join(f"<li>{esc(x)}</li>" for x in status["untested"][lang]),
        code_load=code(t["p5x"] + LOAD), code_event=code(t["p5y"] + EVENT),
    )
    number = iter(range(2, PAGES + 1))

    def fill(m):
        if m[1] == "foot":
            return f'<span class="foot">{v["title"]}</span><span class="num">{next(number)}</span>'
        return v[m[1]]
    return re.sub(r"\{\{(\w+)\}\}", fill, (HERE / "template.html").read_text("utf-8"))


def build(lang, browser, preview):
    source = BUILD / f"{lang}.html"
    source.write_text(page_html(lang), "utf-8")
    pdf = HERE / ("Video-brochure.pdf" if lang == "en" else f"Video-brochure.{lang}.pdf")
    pdf.unlink(missing_ok=True)
    subprocess.run([browser, "--headless=new", "--disable-gpu", "--no-first-run", f"--user-data-dir={BUILD / ('chrome-' + lang)}", "--no-pdf-header-footer",
                    "--allow-file-access-from-files", f"--print-to-pdf={pdf}", source.as_uri()], check=True, capture_output=True, timeout=120)
    pages = len(re.findall(rb"/Type\s*/Page\b", pdf.read_bytes()))
    if pages != PAGES:
        sys.exit(f"{pdf.name}: {pages} pages, expected {PAGES}")
    if preview:
        subprocess.run(["pdftoppm", "-r", "70", "-png", str(pdf), str(BUILD / lang)], check=True)
    return f"{pdf.relative_to(ROOT)}: {pages} pages, {pdf.stat().st_size / 1e6:.1f} MB"


if __name__ == "__main__":
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--preview", action="store_true")
    ap.add_argument("--chrome")
    a = ap.parse_args()
    BUILD.mkdir(exist_ok=True)
    browser = chrome(a.chrome)
    with ThreadPoolExecutor() as pool:
        for line in pool.map(lambda l: build(l, browser, a.preview), ("en", "ja")):
            print(line)
