#!/usr/bin/env python3
"""python3 prepare.py SHOTS_FOLDER: makes the window's black corners transparent and writes site/src/assets/shots/*.webp.
Nothing else in a capture is changed."""
import sys
from pathlib import Path
from PIL import Image, ImageChops, ImageDraw

out = Path(__file__).resolve().parent.parent / "src/assets/shots"
out.mkdir(parents=True, exist_ok=True)
for f in sorted(Path(sys.argv[1]).glob("*-*.png")):
    im = Image.open(f).convert("RGB")
    radius = next(x for x in range(200) if sum(im.getpixel((x, 0))) > 60) + 3
    w, h = im.size
    big = Image.new("L", (w * 2, h * 2), 0)
    ImageDraw.Draw(big).rounded_rectangle((1, 1, w * 2 - 2, h * 2 - 2), radius * 2, fill=255)
    im.putalpha(big.resize((w, h), Image.LANCZOS))
    im.save(out / (f.stem + ".webp"), quality=92, method=6)
    print(f.stem, im.size, "corner", radius, (out / (f.stem + ".webp")).stat().st_size // 1024, "KB")
