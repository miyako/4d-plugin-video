# Screenshots

The pictures in `src/assets/shots/` are captures of real 4D windows on macOS. These scripts make them again.

Needed: 4D 21 R5, a build of the plug-in in `Video/Video-test/Plugins`, and a build of the probe plug-in in `gate0/probe-test/Plugins`, which captures the window.

```bash
site/screenshots/shoot.sh /tmp/video-shots
python3 site/screenshots/prepare.py /tmp/video-shots/shots
```

1. `make_clips.swift` draws the clips by code and writes tags, tracks and chapters.
2. `make_project.py` makes one demo project for each language from `Samples/VideoSample` and the component.
3. `shoot.sh` mounts the clips as the disk `Clips`, so no personal path is visible, and runs 4D for both languages.
4. `prepare.py` saves the captures as WebP.

`check_examples.py PROJECT` writes every example of the command pages into a project and compiles it.
