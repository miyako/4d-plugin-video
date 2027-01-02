Until there is a [signed release](../../../status/), make the bundle [from source](../build/).

## Check that it loaded

```4d
ALERT("Video "+VID Get version)
```

The **Video** themes appear in the Explorer, and **Video** in the list of plug-in areas of the form editor.

## Requirements

- 4D 21. See [what was tested](../../../status/).
- macOS 11 or later is the build target. The tests ran on macOS 15 and 27.
- No codec pack and no helper program. What can be played depends on the system: see [formats](../../reference/formats/).
