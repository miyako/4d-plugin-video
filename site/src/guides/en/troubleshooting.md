All codes are on the [error page](../../reference/errors/).

## Common questions

**The area stays black.** The file may still be opening, or may have failed: look at `VID Get state` and `VID Get last error`. An audio file shows only the background.

**`VID SET SOURCE` returned 0, but nothing plays.** On a form, 0 means accepted. Wait for `ready`, or pass the option `autoplay`.

**`Form.video` is 0.** 4D does not fill it. Read the token with `OBJECT Get value("video")` in On Load.

**`VID Get picture` always gives the first frame.** An omitted time is 0. Pass `VID current time`.

**My button disappears behind the video.** Video is drawn above 4D objects. Put controls beside the area.

**A printed form has an empty frame.** Put a picture from `VID Get picture` on the form and print that.

**An address fails with error 13.** The server must be reachable and, for macOS, must support byte ranges.
