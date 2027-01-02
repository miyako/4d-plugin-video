#!/usr/bin/env python3
"""Reads the burned-in frame number of a fixture from a region of a window capture.
usage: read_frames.py capture.png left,top,width,height [mirrored]   (pixels of the picture, not of the area)"""
import subprocess, sys
try: from PIL import Image   # on Windows; macOS has sips, and ffmpeg makes the fixtures anyway
except ImportError: Image = None
def size(path):
    if Image: return Image.open(path).size
    out = subprocess.check_output(["sips", "-g", "pixelWidth", "-g", "pixelHeight", path], text=True).split()
    return int(out[-3]), int(out[-1])
def number(path, box):
    w, h = size(path)
    if Image: raw = Image.open(path).convert("L").tobytes()
    else: raw = subprocess.check_output(["ffmpeg", "-v", "error", "-i", path, "-f", "rawvideo", "-pix_fmt", "gray", "-"])
    l, t, bw, bh = box
    cells = [raw[int(t + bh * 7 / 8) * w + int(l + (b + .5) * bw / 12)] for b in range(12)]
    if any(40 < c < 200 for c in cells): return None, cells   # not a fixture frame
    return sum((c > 127) << (11 - i) for i, c in enumerate(cells)), cells
if __name__ == "__main__": print(number(sys.argv[1], tuple(float(x) for x in sys.argv[2].split(","))))
