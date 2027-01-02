#!/usr/bin/env python3
"""Reads the burned-in frame number of a fixture from a region of a window capture.
usage: read_frames.py capture.png left,top,width,height [mirrored]   (pixels of the picture, not of the area)"""
import struct, subprocess, sys, tempfile
try: from PIL import Image   # on Windows; macOS has sips
except ImportError: Image = None
def size(path):
    if Image: return Image.open(path).size
    out = subprocess.check_output(["sips", "-g", "pixelWidth", "-g", "pixelHeight", path], text=True).split()
    return int(out[-3]), int(out[-1])
def number(path, box):
    w, h = size(path)
    if Image:
        rgb = Image.open(path).convert("RGB")
        def green(x, y): return rgb.getpixel((x, y))[1]
    else:
        with tempfile.TemporaryDirectory() as t:
            subprocess.check_output(["sips", "-s", "format", "bmp", path, "--out", t + "/f.bmp"], stderr=subprocess.STDOUT)
            bmp = open(t + "/f.bmp", "rb").read()
        start, height, depth = struct.unpack_from("<I", bmp, 10)[0], struct.unpack_from("<i", bmp, 22)[0], struct.unpack_from("<H", bmp, 28)[0]
        stride = (w * depth // 8 + 3) & ~3
        def green(x, y): return bmp[start + (h - 1 - y if height > 0 else y) * stride + x * depth // 8 + 1]
    l, t, bw, bh = box
    cells = [green(int(l + (b + .5) * bw / 12), int(t + bh * 7 / 8)) for b in range(12)]
    if any(40 < c < 200 for c in cells): return None, cells   # not a fixture frame
    return sum((c > 127) << (11 - i) for i, c in enumerate(cells)), cells
if __name__ == "__main__": print(number(sys.argv[1], tuple(float(x) for x in sys.argv[2].split(","))))
