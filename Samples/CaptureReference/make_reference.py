#!/usr/bin/env python3
"""Reference stills made by FFmpeg, a decoder that the plug-in does not use. Compared by the native test frame_references.
usage: make_reference.py [media folder]"""
import os, subprocess, sys
here = os.path.dirname(os.path.abspath(__file__)); media = sys.argv[1] if len(sys.argv) > 1 else os.path.join(here, "../Fixtures/media")
# name, fixture, frame number, filter that applies the pixel aspect ratio
for name, source, frame, extra in (("numbered-1.01", "numbered.mp4", 30, ""), ("rotated-0.5", "rotated.mov", 15, ""), ("anamorphic-0.5", "anamorphic.mp4", 15, ",scale=853:360,setsar=1"), ("prores-0.4", "prores.mov", 12, "")):
    vf = "select=eq(n\\,%d)%s,scale=in_color_matrix=auto:in_range=auto:flags=accurate_rnd+full_chroma_int,format=rgb24" % (frame, extra)
    subprocess.run(["ffmpeg", "-v", "error", "-y", "-i", os.path.join(media, source), "-vf", vf, "-frames:v", "1", "-map_metadata", "-1", os.path.join(here, name + ".png")], check=True)
