#!/usr/bin/env python3
"""Fails unless the window captures of gui_all show real video: frame numbers, modes, clipping, page and fullscreen."""
import os, sys
sys.path.insert(0, os.path.dirname(__file__))
from read_frames import number, size
windows = sys.platform == "win32"
d = os.path.join(os.path.dirname(os.path.abspath(__file__)), "evidence/windows/plugin/" if windows else "evidence/macos/plugin/")
if len(sys.argv) > 1: d = sys.argv[1].rstrip("/\\") + "/"
bad = 0
def check(name, box, test, what):
    global bad
    w, h = size(d + name); k = 1 if 'full' in name else w / (1640 if name < '07' else 1840)  # the window server can return a scaled copy
    n, cells = number(d + name, tuple(2 * k * v for v in box))
    ok = n is not None and test(n); bad += not ok
    print("ok  " if ok else "FAIL", name, what, n if n is not None else cells)
# Area geometry is in points, the capture in pixels at 2x. The form is 560 points high; on macOS the capture adds the title
# bar, whose height depends on the system and on Liquid Glass. On Windows the difference is 0.
w, h = size(d + "03-playing.png")
T = h * 820 / w - 560
video = (20, 26 + T, 480, 270)
check("03-playing.png", video, lambda n: 10 <= n <= 60, "playing")
check("04-frame30.png", video, lambda n: n == 30, "paused at 1.01 s")
check("05-fill.png", video, lambda n: n == 30, "fill")
check("06-actual.png", (20 + 80, 26 + T + 45, 320, 180), lambda n: n == 30, "actual size: 640x360 pixels")
check("07-stretch-resized.png", (20, 26 + T, 580 - 100, 210 + 60), lambda n: n == 30, "stretch")
check("08-page2.png", (60, 60 + T + 9.375, 500, 281.25), lambda n: n < 30, "second page, HLG")
check("09-page1.png", video, lambda n: 75 <= n <= 95, "clock went on while hidden")
w, h = size(d + "11-fullscreen.png"); ph = w * 9 / 16; check("11-fullscreen.png", (0, (h - ph) / 4, w / 2, ph / 2), lambda n: n > 100, "fullscreen")
sys.exit(1 if bad else 0)
