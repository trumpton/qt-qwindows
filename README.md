# qt-qwindows

A patched, bug-fixed build of the Qt 6.12.0 Windows platform plugin: `qwindows.dll` (debug: `qwindowsd.dll`).

It builds on its own. It does not build Qt. The sources are Qt 6.12.0's own, plus one fix, and the only output is the plugin.

## What it fixes

QTBUG-148651: with the caret on a blank line in a plain text box, Qt's Windows UI Automation gives the line before the blank
line. NVDA, through a braille display, then shows the line before. The bug report is at
https://qt-project.atlassian.net/browse/QTBUG-148651.

The fix changes one function, `QWindowsUiaTextRangeProvider::ExpandToEnclosingUnit` in
`src\uiautomation\qwindowsuiatextrangeprovider.cpp`, for the line unit only. The line is now the text from the nearest line
break before the caret up to and including the nearest line break after it. It applies to every text control, and the other
text units keep Qt's own code. `patches\` has the change as a patch against Qt 6.12.0.

## Status

Test results are in `evidence\`.

- **Probe, 2026-12-01, debug plugin:** UI Automation 96 of 96 lines pass, and Qt's IAccessible2 text interface 96 of 96
  pass. The test covers blank lines first in the text, after one, two and four lines, after eighty lines, and at the end
  of the document. See `evidence\2026-12-01-probe-pass-1\summary.md`.
- **By hand, on a braille display:** with the test window (`test\run_test.bat --window`), blank lines show as blank.
- **EasyNotepad, installed bundle, 2026-12-02:** fixed by hand, with a braille display. No other widget breakage was seen. See
  `evidence\2026-12-02-easynotepad-installed\summary.md`.

Not yet done:

- **No baseline.** The probe has not yet been run against Qt's own plugin, to show it fails on the same blank lines. That
  is needed before the test can be relied on to detect the bug.
- **ContactManager** has not been checked with the installed bundle. The fix no longer depends on the `ATextEdit` property,
  so the define in Lib's `atextedit.h` has no effect now.
- **Other widgets** were checked by hand only, and no breakage was seen. They have not been tested systematically.
- **Tested only** with Qt 6.12.0, MSVC 2022, 64-bit. The plugin uses Qt's private APIs, so rebuild it for any other Qt version.
- **Two messages** in the probe log are not explained: a first-chance exception at start-up (`8001010d`), and OLEAUT32
  `Library not registered` on each UI Automation call. Neither stops the run or changes the results.

## What is in this repository

| Path | What it is |
|---|---|
| `src\` | Qt 6.12.0's `qtbase/src/plugins/platforms/windows` sources, with the fix in `uiautomation\qwindowsuiatextrangeprovider.cpp`. |
| `3rdparty\wintab.h`, `pktdef.h` | Qt 6.12.0's wintab headers, used by the tablet code. |
| `3rdparty\vulkan\` | The Khronos Vulkan 1.3.275 headers (Apache-2.0). Qt's source archive does not include them. |
| `qwindows.pro` | The qmake project for the plugin. |
| `cursors.qrc`, `openglblacklists.qrc` | The plugin's resources. They are two files because the code uses `Q_INIT_RESOURCE(cursors)` and `Q_INIT_RESOURCE(openglblacklists)`. |
| `build_qwindows.bat` | Builds the plugin from the command line. |
| `patches\` | The fix as a patch against Qt 6.12.0, for Qt to apply to its own source. See `patches\README.md`. |
| `test\` | A `QPlainTextEdit` test program that uses the plugin, with a probe of the caret line at every line of the text. See `test\README.md`. |
| `evidence\` | Recorded test runs, with their summaries. See `evidence\README.md`. |

## Requirements

- Qt 6.12.0 for MSVC 2022, 64-bit, installed with the **private headers** (the standard installer includes them). The
  build uses them, and it will not build with another Qt version.
- Visual Studio 2022 with the C++ tools, and the Windows SDK.
- The Debugging Tools for Windows (cdb), from the Windows SDK, to run the test under the debugger.
- No Vulkan SDK: the headers are in `3rdparty\vulkan`.
- `winshell.bat`, from the AccessibleApps folder. It finds Qt and sets up MSVC. Run it in the same command window first.

## Building

1. Open a command prompt, run `winshell.bat`, and in the same window run:

   ```bash
   build_qwindows.bat debug
   build_qwindows.bat release
   ```

   With no argument, `build_qwindows.bat` builds the release plugin.

2. The plugin is left in:

   - `out\debug\qwindowsd.dll` (debug)
   - `out\release\qwindows.dll` (release)

   Nothing else is kept. The build folder `build\` can be deleted at any time.

In AccessibleApps, `doupdate` clones and updates this repository, as it does for Lib. `dobuild.bat` and `dodebugbuild.bat`
build the plugin first when it is missing, older than its sources, or with `--clean`. After each `windeployqt` run they copy the plugin over Qt's own
(`dobuild` the release plugin into `bin`, `dodebugbuild` the debug plugin into `bin-debug`). `deploy.bat` copies the release
plugin into the deploy tree. Nothing needs copying by hand.

## Testing

Run `winshell.bat` in the same window first, then:

```bash
test\build_test.bat
test\run_test.bat
test\run_test.bat --window
```

- `build_test.bat` builds the plugin (debug, only when it is missing or older than its sources, or with `--clean`), then the
  test program, into `test\bin`.
- `run_test.bat` runs the probe under cdb and writes its logs to `test\logs`. The probe prints a PASS or FAIL for each line
  of the test text, through UI Automation (the route NVDA uses) and through IAccessible2.
- `run_test.bat --window` runs the test window under cdb, for checking by hand with a braille display or NVDA.

To record a run in `evidence\`, use `test\save_evidence.bat <name> <time>`. See `test\README.md`.

## Passing the fix back to Qt

`patches\QTBUG148651-qt-6.12.0.patch` is the complete change, against Qt 6.12.0's `qtbase`. Apply it from the Qt source root
with `patch -p1`.

## Licence

The sources in `src\` and `3rdparty\` (except `3rdparty\vulkan\`) are from Qt 6.12.0, under the licences in their headers
(LGPL-3.0-only, GPL-2.0-only or GPL-3.0-only, or the Qt commercial licence). The fix is the only change to them.

`3rdparty\vulkan\` is the Khronos Vulkan headers, under the Apache License 2.0. The licence text is in
`3rdparty\vulkan\LICENSE-Apache-2.0.txt`.
