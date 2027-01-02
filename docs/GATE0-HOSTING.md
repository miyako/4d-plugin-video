# Gate 0: host contract

**Status: not passed.** macOS is proven for the cases listed here. Windows, 4D Server and several macOS cases are **unverified**.
Until Windows passes, the selectors in `commands.json` stay provisional.

## Pinned environment

| | |
|---|---|
| Host | 4D 21.3 (build 21.100749), arm64 |
| System | macOS 15.7.3, Apple M3, one Retina display |
| SDK | `4D-Plugin-SDK` submodule, `cd97d18` |
| Compiler | Xcode 26.3, CMake 4.2, C++20 |
| Deployment target | macOS 11.0, arm64 and x86_64 |
| Windows | no machine, no SDK: source written, never compiled |

## Repeat the experiments

The probe (`gate0/probe`) is a throw-away plug-in. The product adds no test hooks.

```bash
cmake -S gate0/probe -B gate0/probe/build && cmake --build gate0/probe/build
```
```bash
PROJECT=$PWD/Video/Video-test/Project/Video.4DProject bash gate0/run4d.sh test_all 50 --headless
```
```bash
PROJECT=$PWD/Video/Video-test/Project/Video.4DProject bash gate0/run4d.sh gui_all 75
```
```bash
python3 gate0/check_gui_frames.py
```

For compiled mode, run `compile_all` with `--opening-mode interpreted` first, then `test_all` with `--opening-mode compiled`.

`gui_all` and `gui_design` need `VideoProbe.bundle` beside `Video.bundle` in `Video/Video-test/Plugins` for the window captures.
Evidence: `gate0/evidence/macos` (probe) and `gate0/evidence/macos/plugin` (the product).

## Findings on macOS

| Question | Answer |
|---|---|
| First event of an area | Event 602, with `PA_PluginProperties` in the event message. `PA_GetPluginProperties` must not be called there: it marks the event handled and mouse events stop. |
| Window | `fMacWindow` is the `NSWindow`. `fMacPort` is null at initialization. |
| Thread | Commands and area events run on a 4D process thread, not the system main thread. Waiting for the main queue deadlocks; the plug-in only posts to it. |
| Surface | A flipped, click-through view over the window content holds one clipped view per area. 4D keeps the mouse. |
| Z-order | Video is always **above** 4D objects that overlap the area. Do not put controls on the picture. |
| Coordinates | Points, origin at the top left. |
| Clipping in subforms | From object coordinates and the subform container size; verified with a partly hidden area. |
| Pages | `PA_GetPageChange`; hidden pages show nothing and keep their clock. |
| Token | `PA_SetAreaReference` with the token. `OBJECT Get value("video")` returns it from `On Load` on. An expression source such as `Form.video` is **not** filled by 4D. |
| Design properties | Object key `customProperties` of the form JSON. |
| Design mode | `PA_CustomizeDesignMode` during the design update event, or 4D draws its own icon on top. |
| Callback | `PA_GetMethodID` and `PA_ExecuteMethodByID` from the idle event, in the process that owns the form. Closing the form from the callback works. |
| Keys | 4D sends key events only while its window is active. |
| `FORM SCREENSHOT` | Contains the background of the area, not the video. Use `VID Get picture`. |

## Calling convention (ABI)

Interpreted and compiled, also in preemptive workers: signed 32-bit tokens, Unicode text, Real, Object with nested Collection, Collection and PNG Picture all arrive and return intact. 4D owns what is returned.

Two findings changed the specification:

- A Boolean result is typed as Real by 4D 21.3. Boolean getters therefore return Integer 0 or 1.
- An omitted argument arrives as 0 or empty, and nothing reveals the omission. Omitted and 0 always mean the same.

## Surface tests with the product

| Case | Result |
|---|---|
| Two areas on one page, one on another page, one in a subform, all playing | passed; frame numbers read back from the window captures |
| Fit, fill, stretch, actual size | passed |
| Window resize, object move, hide and show, page change | passed |
| Fullscreen and back, Escape | passed |
| Close while loading, ready or playing, 20 times; close from `ended` | passed; no view remains |
| Modal dialog in front, scrolled subform, minimize and restore | passed with the probe |
| Design poster | passed |

## Unverified

- Everything on Windows: compilation, child window, DPI 100 to 200 %, device loss, `PA_RunInMainProcess` as the way to the window thread, legacy printing.
- Typed keys in an area, tab order, file drop, real scroll-wheel events (the unattended 4D window was never active).
- Non-Retina and several monitors, printing and print preview.
- 4D Server and tool4d.
