#!/usr/bin/env python3
"""Generate manifest.json, constants.xlf, the C++ tables and the command reference from commands.json.

usage: gen_bindings.py [--check]   --check fails on drift, duplicates or renumbering and writes nothing.
"""
import json, os, re, sys
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
P = lambda *a: os.path.join(ROOT, *a)
HEAD = "Generated from commands.json by tools/gen_bindings.py. Do not edit."


def ident(name):
    return re.sub(r"\W+", "", "".join(w[:1].upper() + w[1:].lower() for w in name.replace("VID ", "", 1).split()))


def validate(d):
    sel = [d["area"]["selector"]] + [c["selector"] for c in d["commands"]]
    names = [c["name"].lower() for c in d["commands"]] + [k["name"].lower() for g in d["constants"].values() for k in g]
    assert sel == list(range(1, len(sel) + 1)), "selectors must be unique and contiguous from 1"
    assert len(names) == len(set(names)), "duplicate command or constant name"
    for n in names: assert len(n) <= 31 and n.startswith("vid "), "invalid name: " + n
    for c in d["commands"]:
        seen = False
        for p in c["params"]:
            assert p["type"] in d["types"] and not (seen and not p["optional"]), c["name"]
            seen |= p["optional"]


def signature(c, d, lang="en"):
    req = [p for p in c["params"]]
    s = ""
    for i, p in enumerate(req):
        part = ("; " if i else "") + p["name"] + " : " + d["types"][p["type"]]["en"]
        s += "{" + part + "}" if p["optional"] else part
    return "%s%s -> %s" % (c["name"], "(%s)" % s if s else "", d["types"]["I" if c["returns"] in "EB" else c["returns"]]["en"])


def render(d):
    out = {}
    T = d["types"]
    cmds = [{"theme": "", "syntax": "%" + d["area"]["name"], "threadSafe": d["area"]["threadSafe"]}]
    for c in d["commands"]:
        args = ";".join(T[p["type"]]["param"] for p in c["params"])
        cmds.append({"theme": "Video: " + c["theme"], "syntax": "%s(%s):%s" % (c["name"], args, T[c["returns"]]["return"]), "threadSafe": c["threadSafe"]})
    out["Video/manifest.json"] = json.dumps({"name": d["plugin"]["name"], "id": d["plugin"]["id"], "commands": cmds}, ensure_ascii=False, indent=2) + "\n"
    x = ['<?xml version="1.0" encoding="UTF-8" standalone="no" ?>', '<xliff version="1.0" xmlns:d4="http://www.4d.com/d4-ns">',
         "<header>", "    <note>%s</note>" % d["plugin"]["name"], "</header>", '<group resname="themes">']
    tid = lambda g: g.lower().replace(" ", "_")
    for g in d["constants"]:
        x += ['    <trans-unit id="%s" resname="%s" translate="no">' % (tid(g), tid(g)), "        <source>%s</source>" % g, "    </trans-unit>"]
    x.append("</group>")
    for g, ks in d["constants"].items():
        x.append('<group restype="x-4DK#" d4:groupName="%s">' % tid(g))
        for k in ks: x.append('    <trans-unit d4:value="%d:L" id="%s"><source>%s</source></trans-unit>' % (k["value"], tid(k["name"]), k["name"]))
        x.append("</group>")
    out["Video/constants.xlf"] = "\n".join(x + ["</xliff>", ""])
    h = ["// " + HEAD, "#pragma once", "#include <cstdint>", "", "namespace vid::cmd {", "", "enum Selector : int32_t {", "    AreaEvents = %d," % d["area"]["selector"]]
    h += ["    %s = %d," % (ident(c["name"]), c["selector"]) for c in d["commands"]] + ["};", "",
          "// Parameter types, in order: I Integer, R Real, B Boolean, T Text, O Object.", "inline constexpr const char* kParams[] = {"]
    h += ['    "%s",' % "".join(p["type"] for p in c["params"]) for c in d["commands"]] + ["};", ""]
    h += ["enum class Scope : uint8_t { None, Form, Offscreen, Any };", "struct Info { const char* name; char returns; Scope scope; uint8_t params; };", "",
          "// Indexed by selector - 2.", "inline constexpr Info kCommands[] = {"]
    h += ['    {"%s", \'%s\', Scope::%s, %d},' % (c["name"], c["returns"], c["scope"].capitalize(), len(c["params"])) for c in d["commands"]] + ["};", ""]
    h += ["// X-macro over every command; the dispatch table does not link unless each one is implemented.", "#define VID_COMMANDS(X) \\"]
    h += ["    X(%s) \\" % ident(c["name"]) for c in d["commands"]] + ["", "}  // namespace vid::cmd", ""]
    out["Video/src/4d/Commands.gen.h"] = "\n".join(h)
    for lang in ("en", "ja"):
        L = (lambda en, ja: en if lang == "en" else ja)
        m = ["<!-- %s -->" % HEAD, L("# Command reference", "# コマンドリファレンス"), ""]
        if d["status"] != "frozen":
            m += [L("> Selectors are **provisional** until Gate 0 passes on macOS and Windows.", "> セレクターは Gate 0 が macOS と Windows の両方で合格するまで**暫定**です。"), ""]
        m += [L("All times are Real seconds. An omitted numeric argument is the same as 0. Boolean results are Integer 0 or 1.",
                "時間はすべて実数の秒です。省略した数値引数は 0 と同じです。ブール結果は整数の 0 または 1 です。"), ""]
        theme = None
        for c in d["commands"]:
            if c["theme"] != theme: theme = c["theme"]; m += ["## " + theme, ""]
            m += ["### `%s`" % c["name"], "", "```4d", signature(c, d), "```", "", c["summary"][lang], ""]
            sc = {"form": L("Form areas only (offscreen: error 11).", "フォームエリア専用 (オフスクリーンはエラー 11)。"), "offscreen": L("Offscreen tokens only.", "オフスクリーントークン専用。"),
                  "any": L("Form areas and offscreen tokens.", "フォームエリアとオフスクリーントークン。"), "none": L("No area needed.", "エリア不要。")}[c["scope"]]
            b = {"yes": L("Waits for the result, up to the timeout.", "タイムアウトまで結果を待ちます。"), "offscreen": L("Waits by default on offscreen tokens.", "オフスクリーンでは既定で待ちます。"), "no": ""}[c["blocking"]]
            f = "" if c["returns"] == "E" else L("On failure: `%s`.", "失敗時: `%s`。") % (json.dumps(c["onFailure"]) if c["onFailure"] != "empty picture" else L("empty picture", "空のピクチャー"))
            m += [" ".join(filter(None, [sc, b, f])), ""]
        m += [L("## Constants", "## 定数"), "", L("| Constant | Value |", "| 定数 | 値 |"), "|---|---:|"]
        m += ["| `%s` | %d |" % (k["name"], k["value"]) for g in d["constants"].values() for k in g]
        m += ["", L("## Events", "## イベント"), "", L("Every `info` object has ", "すべての `info` オブジェクトの共通フィールド: ") + ", ".join("`%s`" % f for f in d["eventFields"]) + L(".", "。"), "",
              L("| Event | Additional fields |", "| イベント | 追加フィールド |"), "|---|---|"]
        m += ["| `%s` | %s |" % (e, ", ".join("`%s`" % f for f in fs) or "–") for e, fs in d["events"].items()]
        m += ["", L("## Area properties", "## エリアのプロパティ"), "", L("| Property | Default |", "| プロパティ | 既定値 |"), "|---|---|"]
        m += ["| `%s` | `%s` |" % (k, json.dumps(v)) for k, v in d["properties"].items()] + [""]
        out["docs/COMMANDS%s.md" % ("" if lang == "en" else ".ja")] = "\n".join(m)
    return out


def main():
    d = json.load(open(P("commands.json"), encoding="utf-8"))
    validate(d)
    check = "--check" in sys.argv
    bad = []
    lock = P("contracts", "selectors.lock.json")
    now = {c["name"]: c["selector"] for c in d["commands"]}
    if os.path.exists(lock):
        old = json.load(open(lock, encoding="utf-8"))
        moved = {n for n, s in old["selectors"].items() if now.get(n) != s}
        if moved and (old["status"] == "frozen" or check): bad.append("renumbered or removed: " + ", ".join(sorted(moved)))
    files = render(d)
    files["contracts/selectors.lock.json"] = json.dumps({"status": d["status"], "selectors": now}, ensure_ascii=False, indent=1) + "\n"
    for path, text in files.items():
        cur = open(P(path), encoding="utf-8", newline="").read() if os.path.exists(P(path)) else None
        if cur == text: continue
        if check: bad.append("out of date: " + path)
        elif not bad:
            with open(P(path), "w", encoding="utf-8", newline="\n") as f: f.write(text)
    comp = P("Component", "Project", "Sources", "Classes", "VideoPlayer.4dm")
    if os.path.exists(comp):
        src = open(comp, encoding="utf-8").read()
        known = {c["name"]: c for c in d["commands"]}
        for m in re.finditer(r"(VID [A-Z][A-Za-z ]*?)(?:\(|$|\)|\n)", re.sub(r"//.*", "", src)):
            if m.group(1).strip() not in known: bad.append("component uses unknown command: " + m.group(1))
    if bad: raise SystemExit("\n".join(bad))
    print("bindings %s: %d commands" % ("match" if check else "written", len(now)))


if __name__ == "__main__":
    main()
