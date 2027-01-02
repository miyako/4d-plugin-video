Download it from the [release page](https://github.com/miyako/4d-plugin-video/releases/tag/v1.0.0). On a Mac take the disk image or the ZIP file, on Windows the ZIP file. Both hold the same `Video.bundle`, which works on both systems. `SHA256SUMS` on that page has the checksums.

## Check that it loaded

```4d
ALERT("Video "+VID Get version)
```

The **Video** themes appear in the Explorer, and **Video** in the list of plug-in areas of the form editor.

## Requirements

- 4D 21. See [what was tested](../../../status/).
- macOS 11 or later is the build target. The tests ran on macOS 15 and 27, and on Windows 11.
- No helper program. On Windows, HEVC, AV1 and VP9 need extensions from the Microsoft Store. What can be played depends on the system: see [formats](../../reference/formats/).
