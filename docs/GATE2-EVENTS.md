# State, race and cleanup evidence (Gate 2)

**Status: passed with the fake backend and on macOS; Windows unverified.**

Run `core_tests` (fake clock, completions in any order) and `mac_tests` (AVFoundation). Both are part of `ctest`.

| Requirement | Test |
|---|---|
| Load A, load B, late answers of A | `load_a_then_b` |
| Clear during open | `clear_during_open` |
| Delete during capture, canceled export | `capture_is_cancelled` |
| Close, pause, seek or replace the source from a callback | `callback_reentrancy`, `callback_replaces_source`; closing the form in 4D: `gui_all` |
| 100 rapid seeks, the last one wins | `hundred_seeks`; 21 in 4D: one `seeked` |
| No burst after a blocked form, none after pause | `time_events_have_no_backlog`; `gui_all` |
| One `ended` per pass | `stop_and_ended`, `ranges_and_loop` |
| Missing method, full queue | `missing_method`, `event_overflow` |
| Stale token, wrong process | `tokens`, `scopes_and_processes` |
| Timeout | `load_failure_and_timeout` |
| Event and result fields | `event_contracts`, `result_contracts` against `commands.json` and `contracts/results.json` |
| Play request dropped by a busy system | `play_dropped_request`: `buffering`, then playing again; a wanted pause stays. Giving up with error 10 after 5 retries is **not tested** |
| 100 open, play, close | `play_open_close_100`: 0.2 to 0.3 MB growth over the last 80, no player left |
| Two-second range, 20 loops | `loop_two_second_range_20_times` |

The loop ends 0.3 to 0.9 ms after the boundary and the pause before the next pass is 93 to 164 ms.

ThreadSanitizer: `core_tests` clean in 3 runs. AddressSanitizer: `core_tests` and `mac_tests` (read, frame, play, net) clean; the memory growth limit does not apply there.

## Trace from a form

`gate0/evidence/macos/plugin/gui_all.txt`: load, play, pause, 20 approximate seeks and one exact seek in the same turn.

```text
ready   t=0.000 state=2 seq=1
play    t=0.000 state=3 seq=2
pause   t=1.169 state=4
seeked  t=1.010 state=4
```

`seq` also counts the `time` events that are not shown.

**Unverified:** device loss (Windows only), audio session handles by a system tool.
