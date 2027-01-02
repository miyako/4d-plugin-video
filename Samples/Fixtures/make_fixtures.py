#!/usr/bin/env python3
"""Generate the redistributable test media (synthetic pictures and tones only) with ffmpeg.

Every picture carries its zero-based frame number twice: as seven-segment digits and as a 12-bit
bar code (most significant bit left, white = 1) so that a test can read the number from pixels.
usage: make_fixtures.py OUTPUT_DIR [name ...]
"""
import hashlib, json, os, shutil, subprocess, sys

W, H, FPS = 640, 360, 30
SEG = {"0": "abcdef", "1": "bc", "2": "abged", "3": "abgcd", "4": "fgbc", "5": "afgcd", "6": "afgedc",
       "7": "abc", "8": "abcdefg", "9": "abcdfg"}
BARS = [(192, 192, 192), (192, 192, 0), (0, 192, 192), (0, 192, 0), (192, 0, 192), (192, 0, 0), (0, 0, 192), (16, 16, 16)]


def frame(n, w=W, h=H):
    """One RGB frame: colour bars (top), digits (middle), 12-bit bar code (bottom)."""
    u = w // 16
    bars = b"".join(bytes(BARS[min(7, x * 8 // w)]) for x in range(w))
    bg = bytearray(bytes((32, 48, 64)) * w)
    rows = [bars] * (h // 4)
    text = "%04d" % n
    dh, dw, t = h // 3, u * 2, max(2, u // 4)
    for y in range(h // 4, h * 3 // 4):
        row = bytearray(bg)
        yy = y - (h // 4 + (h // 2 - dh) // 2)
        if 0 <= yy < dh:
            for i, c in enumerate(text):
                x0 = u * 3 + i * u * 5 // 2
                s = SEG[c]

                def fill(a, b):
                    row[(x0 + a) * 3:(x0 + b) * 3] = b"\xf0\xf0\xf0" * (b - a)
                if ("a" in s and yy < t) or ("g" in s and abs(yy - dh // 2) < t // 2 + 1) or ("d" in s and yy >= dh - t):
                    fill(0, dw)
                top = yy < dh // 2
                if ("f" if top else "e") in s: fill(0, t)
                if ("b" if top else "c") in s: fill(dw - t, dw)
        rows.append(bytes(row))
    code = bytearray()
    for x in range(w):
        bit = x * 12 // w
        code += b"\xff\xff\xff" if (n >> (11 - bit)) & 1 else b"\x00\x00\x00"
    rows += [bytes(code)] * (h - len(rows))
    return b"".join(rows)


def run(args, feed=None):
    cmd = ["ffmpeg", "-hide_banner", "-loglevel", "error", "-y", "-fflags", "+bitexact"] + args
    p = subprocess.Popen(cmd, stdin=subprocess.PIPE if feed else subprocess.DEVNULL)
    if feed:
        for b in feed: p.stdin.write(b)
        p.stdin.close()
    if p.wait(): raise SystemExit("ffmpeg failed: " + " ".join(cmd))


def raw(w=W, h=H, fps=FPS):
    return ["-f", "rawvideo", "-pix_fmt", "rgb24", "-s", "%dx%d" % (w, h), "-r", str(fps), "-i", "-"]


TONE = ["-f", "lavfi", "-i", "sine=frequency=440:sample_rate=48000,volume=0.1"]
H264 = ["-c:v", "libx264", "-preset", "medium", "-pix_fmt", "yuv420p", "-bf", "3", "-g", "250", "-crf", "20", "-threads", "1",
        "-vf", "scale=out_color_matrix=bt709", "-colorspace", "bt709", "-color_primaries", "bt709", "-color_trc", "bt709"]
AAC = ["-c:a", "aac", "-b:a", "96k", "-ac", "2"]


def seq(n, **k):
    return [frame(i, **k) for i in range(n)]


def build(out, names):
    P = lambda n: os.path.join(out, n)
    f300 = None

    def frames():
        nonlocal f300
        if f300 is None: f300 = seq(300)
        return f300
    art = P("_art.png")
    run(raw(160, 160) + ["-frames:v", "1", art], [frame(7, 160, 160)])

    def numbered(): run(raw() + TONE + H264 + AAC + ["-t", "10", "-movflags", "+faststart", P("numbered.mp4")], frames())
    def silent(): run(raw() + H264 + ["-t", "3", P("silent.mp4")], frames()[:90])
    def rotated():
        run(raw() + H264 + ["-t", "2", P("_r.mov")], frames()[:60])
        run(["-display_rotation", "-90", "-i", P("_r.mov"), "-c", "copy", P("rotated.mov")]); os.remove(P("_r.mov"))
    def mirrored():
        run(raw() + H264 + ["-t", "2", P("_m.mov")], frames()[:60])
        run(["-display_hflip", "-i", P("_m.mov"), "-c", "copy", P("mirrored.mov")]); os.remove(P("_m.mov"))
    def anamorphic(): run(raw() + H264[:H264.index("-vf")] + ["-vf", "scale=out_color_matrix=bt709,setsar=4/3", "-t", "2", P("anamorphic.mp4")], frames()[:60])
    def vfr():  # frame n is presented at 0, 1/10, 1/10+1/30, ... : intervals alternate 100 ms and 33 ms
        run(raw() + H264[:H264.index("-vf")] + ["-vf", "scale=out_color_matrix=bt709,settb=1/3000,setpts='floor(N/2)*400+mod(N,2)*300'", "-fps_mode", "passthrough",
             "-enc_time_base", "1/3000", "-video_track_timescale", "3000", P("vfr.mp4")], frames()[:40])
    def hevc_hlg(): run(raw() + ["-c:v", "libx265", "-pix_fmt", "yuv420p10le", "-tag:v", "hvc1", "-x265-params",
             "log-level=none:colorprim=bt2020:transfer=arib-std-b67:colormatrix=bt2020nc", "-color_primaries", "bt2020", "-color_trc", "arib-std-b67",
             "-colorspace", "bt2020nc", "-t", "1", P("hevc_hlg.mov")], frames()[:30])
    def prores(): run(raw() + ["-c:v", "prores_ks", "-vf", "scale=out_color_matrix=bt709:out_range=tv,format=yuv422p10le,setparams=color_primaries=bt709:color_trc=bt709:colorspace=bt709", "-profile:v", "0", "-pix_fmt", "yuv422p10le", "-t", "0.5", P("prores.mov")], frames()[:15])
    def av1(): run(raw() + ["-c:v", "libaom-av1", "-cpu-used", "8", "-pix_fmt", "yuv420p", "-t", "1", P("av1.mp4")], frames()[:30])
    def vp9(): run(raw() + TONE + ["-c:v", "libvpx-vp9", "-c:a", "libopus", "-t", "1", P("vp9_opus.webm")], frames()[:30])
    def mkv(): run(raw() + TONE + H264 + AAC + ["-t", "1", P("h264.mkv")], frames()[:30])
    def avi(): run(raw() + ["-c:v", "mjpeg", "-pix_fmt", "yuvj420p", "-t", "1", P("mjpeg.avi")], frames()[:30])
    def multi():  # two audio languages, a Japanese timed-text track and three chapters
        with open(P("_s.srt"), "w", encoding="utf-8") as f:
            f.write("1\n00:00:00,500 --> 00:00:02,000\n字幕テスト\n\n2\n00:00:03,000 --> 00:00:05,000\nSecond cue\n")
        with open(P("_c.txt"), "w", encoding="utf-8") as f:
            f.write(";FFMETADATA1\ntitle=多言語\n" + "".join("[CHAPTER]\nTIMEBASE=1/1000\nSTART=%d\nEND=%d\ntitle=%s\n" % c for c in
                    [(0, 2000, "Opening"), (2000, 4000, "第二章"), (4000, 6000, "End")]))
        run(raw() + ["-f", "lavfi", "-i", "sine=frequency=440:sample_rate=48000,volume=0.1", "-f", "lavfi", "-i", "sine=frequency=880:sample_rate=48000,volume=0.1",
             "-i", P("_s.srt"), "-i", P("_c.txt"), "-map", "0:v", "-map", "1:a", "-map", "2:a", "-map", "3:s", "-map_metadata", "4", "-map_chapters", "4"] + H264 + AAC +
            ["-c:s", "mov_text", "-metadata:s:a:0", "language=eng", "-metadata:s:a:1", "language=jpn", "-metadata:s:s:0", "language=jpn",
             "-disposition:a:0", "default", "-disposition:a:1", "0", "-t", "6", P("multilingual.mov")], frames()[:180])
        os.remove(P("_s.srt")); os.remove(P("_c.txt"))
    META = ["-metadata", "title=東京", "-metadata", "artist=Example 🎬", "-metadata", "album=Fixtures", "-metadata", "track=4/12", "-metadata", "disc=1/2",
            "-metadata", "date=2026-05", "-metadata", "genre=Test", "-metadata", "composer=Nobody", "-metadata", "comment=A comment", "-metadata", "copyright=Public domain"]
    COVER = ["-i", art, "-map", "0:a", "-map", "1:v", "-c:v", "copy", "-disposition:v:0", "attached_pic"]
    def mp3(): run(TONE + COVER + META + ["-c:a", "libmp3lame", "-b:a", "96k", "-id3v2_version", "4", "-metadata:s:v", "comment=Cover (front)", "-t", "3", P("tagged.mp3")])
    def m4a(): run(TONE + COVER + META + AAC + ["-t", "3", P("tagged.m4a")])
    def flac(): run(TONE + COVER + META + ["-c:a", "flac", "-t", "2", P("art.flac")])
    def wav(): run(TONE + ["-c:a", "pcm_s16le", "-t", "2", P("pcm.wav")])
    def broken():
        if not os.path.exists(P("numbered.mp4")): numbered()
        data = open(P("numbered.mp4"), "rb").read()
        open(P("empty.mp4"), "wb").close()
        open(P("truncated.mp4"), "wb").write(data[:len(data) // 3])
        open(P("corrupt.mp4"), "wb").write(bytes((i * 37 + 11) & 255 for i in range(20000)))
        open(P("text_named.mp4"), "wb").write(b"This is not a movie.\n" * 50)
        shutil.copyfile(P("numbered.mp4"), P("mp4_named.txt"))
        d = P("深い階層/ビデオ 🎬"); os.makedirs(d, exist_ok=True); shutil.copyfile(P("numbered.mp4"), os.path.join(d, "東京 é.mp4"))
    def hls():
        if not os.path.exists(P("numbered.mp4")): numbered()
        os.makedirs(P("hls"), exist_ok=True)
        run(["-i", P("numbered.mp4"), "-c:v", "libx264", "-pix_fmt", "yuv420p", "-g", "60", "-keyint_min", "60", "-sc_threshold", "0", "-c:a", "copy", "-f", "hls", "-hls_time", "2", "-hls_playlist_type", "vod", P("hls/index.m3u8")])
    all_ = {k: v for k, v in locals().items() if callable(v) and k not in ("P", "frames")}
    for n in names or all_: all_[n]()
    os.remove(art)
    sums = {}
    for root, _, files in os.walk(out):
        for f in sorted(files):
            p = os.path.join(root, f)
            if f != "SHA256.json": sums[os.path.relpath(p, out)] = hashlib.sha256(open(p, "rb").read()).hexdigest()
    json.dump(sums, open(P("SHA256.json"), "w", encoding="utf-8"), indent=1, ensure_ascii=False, sort_keys=True)


if __name__ == "__main__":
    os.makedirs(sys.argv[1], exist_ok=True)
    build(sys.argv[1], sys.argv[2:])
