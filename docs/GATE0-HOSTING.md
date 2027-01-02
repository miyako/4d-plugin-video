# Gate 0: host contract

**Status: not passed.** macOS and Windows are proven for the cases listed here. 4D Server, printing, mixed displays and the other cases at the end are **unverified**.
Until they pass, the selectors in `commands.json` stay provisional.

## Pinned environment

| | |
|---|---|
| Host | 4D 21.3 (build 21.100749), arm64 |
| System | macOS 15.7.3, Apple M3, one Retina display |
| SDK | `4D-Plugin-SDK` submodule, `cd97d18` |
| Compiler | Xcode 26.3, CMake 4.2, C++20 |
| Deployment target | macOS 11.0, arm64 and x86_64 |
| Windows host | 4D 21.2, x64 |
| Windows system | Windows 11 (26300) ARM64 in a virtual machine, x64 emulation, one display at 200 % |
| Windows compiler | Visual Studio 2022 with ClangCL, CMake 3.31 |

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

On Windows (PowerShell 7; the frame check needs Pillow):

```powershell
cmake -S gate0/probe -B gate0/probe/build -G "Visual Studio 17 2022" -A x64 -T ClangCL; cmake --build gate0/probe/build --config Release
```
```powershell
gate0/run4d.ps1 test_all -Headless
```
```powershell
gate0/run4d.ps1 gui_all -Timeout 60
```
```powershell
python gate0/check_gui_frames.py
```

If 4D reports error -9949 (license) for every command, look at `Video.4DX` first: 4D says the same when it cannot load the file.

For compiled mode, run `compile_all` with `--opening-mode interpreted` first, then `test_all` with `--opening-mode compiled` (`-Headless` and `-Compiled` on Windows). `compile_all` replaces the compiled code and the `Libraries` of the other platform.

`gui_all` and `gui_design` need `VideoProbe.bundle` beside `Video.bundle` in `Video/Video-test/Plugins` for the window captures.
Evidence: `gate0/evidence/macos` (probe) and `gate0/evidence/macos/plugin` (the product); `gate0/evidence/windows/plugin` (the product).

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

## Findings on Windows

| Question | Answer |
|---|---|
| Window | `fWinHWND` is the form window, an MDI child. Each area owns one child window in it, and 4D keeps the mouse. |
| Thread | `PA_RunInMainProcess` reaches the window thread; areas, page changes, fullscreen and closing work through it. |
| Coordinates | Areas come in points. At 200 % the plug-in multiplies them by the window's DPI. Drawing contexts are already scaled. |
| Z-order, clipping, pages, token, callback | As on macOS. |
| Keys | With the area focused and the window active, Space reaches the area. |
| `OB Get type` | The SDK's `PA_GetObjectPropertyType` passes uninitialized variables, which crashed 4D 21.2. The plug-in makes the call itself. |
| Design window | 4D paints it only after the startup method has returned, so `gui_design` captures an empty window. `00-design.png` was taken from the screen instead. Quitting 4D from a method while that window was open crashed 4D twice, with no plug-in code on the stack. |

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

All rows but the one of the probe also pass on Windows, at 200 %. `test_all` passes there interpreted, compiled and in tool4d.

## Unverified

- Windows: 100 % and 150 %, displays of different scale, a physical x64 computer, a device that is really removed (a simulated loss passes), legacy printing, modal dialog in front, scrolled subform, minimize and restore.
- Typed keys on macOS, tab order, file drop, real scroll-wheel events (the unattended 4D window was never active).
- Non-Retina and several monitors, printing and print preview.
- 4D Server; tool4d on macOS.
