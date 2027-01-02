# Image evidence (Gate 3)

**Status: passed on macOS and on one Windows machine, except for the differences listed under Windows.**

Every fixture frame carries its number as a 12-bit bar, so a test reads the number from the pixels.

| Requirement | Result |
|---|---|
| 30 fps: 1.01 s is frame 30, 0.9999 s is frame 29 | passed |
| First and last frame, 25 random frames at their start and in between | passed |
| At or after the end | error 8 |
| Variable frame rate, 39 frames at and between their times | passed |
| Long GOP with B-frames, steps of 1, 279 and -299 | passed |
| Rotated, mirrored, anamorphic | upright and in display shape |
| HLG, ProRes, AV1, Motion JPEG | passed; black below 24, white above 200 |
| Same frame from the area, a worker and `VID Get file picture` | passed in 4D |
| Export | never replaces a file, refuses the source, leaves no temporary file |
| Current frame of a live stream | passed |

## Reference images

`Samples/CaptureReference` holds four stills made by FFmpeg. `frame_references` compares them with the plug-in's stills.

| Still | Mean difference (of 255) | Samples off by more than 40 |
|---|---|---|
| numbered, 1.01 s | 4.0 | 0.16 % |
| rotated, 0.5 s | 4.0 | 0.16 % |
| anamorphic, 0.5 s | 4.1 | 0.21 % |
| ProRes, 0.4 s | 9.9 | 0.20 % |

The large differences sit on hard color edges. The general offset is expected: macOS converts the BT.709 curve to sRGB, FFmpeg leaves the values alone. The limits are a mean of 12 and 2 %.
Footage without color tags is converted by the system's own guess.

HDR stills are tone-mapped by macOS. Their black and white levels are checked; their colors were not compared with a reference.

## Windows

The frame times, variable rate, long GOP, rotation, anamorphic and export rows pass in `win_tests frame_`.

| Still | Mean difference (of 255) | Samples off by more than 40 |
|---|---|---|
| numbered, 1.01 s | 2.3 | 0.16 % |
| rotated, 0.5 s | 2.3 | 0.16 % |
| anamorphic, 0.5 s | 2.6 | 0.48 % |

- HDR stills return error 11, ProRes does not open, and a mirror flag is ignored.
- Media Foundation ignores the edit list of MP4 and MOV files, which shifts pictures by up to two frames. The plug-in corrects it.
- Stills of a live stream are untested, because HLS does not open.
