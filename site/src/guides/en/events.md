## A real sequence

![A harbour clip beside the list of its events](shot:events)

*A clip that plays, is paused, and then moves to 3 s. `time` events arrive every half second.*

## Common fields

| Field | Content |
|---|---|
| `generation` | Counts the loads of this area. Compare it to ignore news about an earlier file |
| `sequence` | Number of the event, always growing |
| `state` | A `VID state` constant, at the moment of the event |
| `time` | Position in seconds |
| `duration` | Length in seconds, -1 when unknown or live |

## Good to know

- Events never interrupt your code: they arrive when the form is idle.
- If your method is slow, you get the newest `time` only, not a backlog.
- Nothing arrives for a file that was replaced or cleared.
- If 256 events are waiting, delivery stops with one `error`. Call `VID SET EVENT METHOD` again to go on.
- You can also do without: `VID Get state` and `VID Get time` work at any time.
