#!/usr/bin/env python3
"""Loopback-only media origin for tests: media_server.py ROOT COMMAND [ARGS...] runs COMMAND with VID_TEST_URL set.
/file/NAME ranges; /norange/NAME; /redirect/NAME; /missing; /stall/NAME stops after 60 KB; /hls/...; /live/live.m3u8 slides every 2 s."""
import http.server, os, re, subprocess, sys, threading, time, urllib.parse
ROOT, START = os.path.realpath(sys.argv[1]), time.time()
TYPES = {".m3u8": "application/vnd.apple.mpegurl", ".ts": "video/mp2t", ".mp4": "video/mp4", ".m4s": "video/mp4", ".mp3": "audio/mpeg"}

class Handler(http.server.BaseHTTPRequestHandler):
    protocol_version = "HTTP/1.1"
    def log_message(self, *a): pass
    def do_HEAD(self): self.do_GET()
    def reply(self, code, body=b"", **headers):
        self.send_response(code)
        for k, v in headers.items(): self.send_header(k.replace("_", "-"), v)
        self.send_header("Content-Length", str(len(body))); self.end_headers()
        if self.command != "HEAD": self.wfile.write(body)
    def do_GET(self):
        try: self.route()
        except ConnectionError: self.close_connection = True
    def route(self):
        kind, _, name = urllib.parse.unquote(self.path.split("?")[0]).lstrip("/").partition("/")
        if kind == "redirect": return self.reply(302, Location="/file/" + urllib.parse.quote(name))
        if kind == "live" and name == "live.m3u8": return self.live()
        path = os.path.realpath(os.path.join(ROOT, "hls" if kind in ("hls", "live") else "", re.sub(r"^\d+-", "", name) if kind == "live" else name))
        if kind not in ("file", "norange", "stall", "hls", "live") or not path.startswith(ROOT + os.sep) or not os.path.isfile(path): return self.reply(404)
        data = open(path, "rb").read(); mime = TYPES.get(os.path.splitext(path)[1], "application/octet-stream")
        m = re.match(r"bytes=(\d+)-(\d*)$", self.headers.get("Range", "")) if kind != "norange" else None
        if m:
            a = int(m[1]); b = min(int(m[2] or len(data) - 1), len(data) - 1)
            if a > b: return self.reply(416)
            extra = {"Content_Range": "bytes %d-%d/%d" % (a, b, len(data))}; part = data[a:b + 1]
        else: a, extra, part = 0, {}, data
        if kind == "stall" and a + len(part) > 60000 and len(part) > 2:
            self.send_response(206 if m else 200); self.send_header("Content-Type", mime); self.send_header("Accept-Ranges", "bytes")
            for k, v in extra.items(): self.send_header(k.replace("_", "-"), v)
            self.send_header("Content-Length", str(len(part))); self.end_headers()
            self.wfile.write(part[:max(0, 60000 - a)]); self.wfile.flush(); time.sleep(30); self.close_connection = True; return
        if kind != "norange": extra["Accept_Ranges"] = "bytes"
        self.reply(206 if m else 200, part, Content_Type=mime, **extra)
    def live(self):
        text = open(os.path.join(ROOT, "hls", next(f for f in sorted(os.listdir(ROOT + "/hls")) if f.endswith(".m3u8"))), encoding="utf-8").read()
        items = re.findall(r"#EXTINF:([\d.]+),.*\n(.+)", text); first = int((time.time() - START) / 2)
        out = ["#EXTM3U", "#EXT-X-VERSION:3", "#EXT-X-TARGETDURATION:2", "#EXT-X-MEDIA-SEQUENCE:%d" % first, "#EXT-X-DISCONTINUITY-SEQUENCE:%d" % (first // len(items))]
        for n in range(first, first + 5):
            if n % len(items) == 0 and n != first: out.append("#EXT-X-DISCONTINUITY")
            out += ["#EXTINF:%s," % items[n % len(items)][0], "%d-%s" % (n, items[n % len(items)][1])]
        self.reply(200, ("\n".join(out) + "\n").encode(), Content_Type=TYPES[".m3u8"], Cache_Control="no-store")

class Server(http.server.ThreadingHTTPServer):
    daemon_threads = True
    def handle_error(self, request, address):  # a player drops connections whenever it closes; anything else is worth reading
        if not isinstance(sys.exc_info()[1], ConnectionError): super().handle_error(request, address)

server = Server(("127.0.0.1", 0), Handler)
threading.Thread(target=server.serve_forever, daemon=True).start()
url = "http://127.0.0.1:%d" % server.server_port
code = subprocess.call(sys.argv[2:], env={**os.environ, "VID_TEST_URL": url})
sys.stdout.flush(); sys.stderr.flush()
os._exit(code - (code >> 31 << 32) if os.name == "nt" else code & 0xFF)  # threads that still serve would make Python abort while it shuts down (0xc0000409)
