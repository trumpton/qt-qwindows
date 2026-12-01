# qt-qwindows

A patched, bug-fixed build of the Qt 6.12.0 Windows platform plugin: `qwindows.dll` (debug: `qwindowsd.dll`).

It builds on its own. It does not build Qt. The sources are Qt 6.12.0's own, plus one fix, and the only output is the plugin.

## What it fixes

QTBUG-148651: with the caret on a blank line in a plain text box, Qt's Windows UI Automation gives the line before the blank
line. NVDA, through a braille display, then shows the line before. The bug report is at
https://qt-project.atlassian.net/browse/QTBUG-148651.

The fix changes one file, `src\uiautomation\qwindowsuiatextrangeprovider.cpp`. It is used only by an object that has the
property `QTBUG148651Fix` set to true. The AccessibleApps Lib module sets that property on `ATextEdit` when
`QTBUG148651FIX` is defined. Every other accessibility object keeps Qt's own code. The property test is kept until the
fix has been tested on the other controls. The patch in `patches\` shows the change exactly.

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

## Requirements

- Qt 6.12.0 for MSVC 2022, 64-bit, installed with the **private headers** (the standard installer includes them). The
  build uses them, and it will not build with another Qt version.
- Visual Studio 2022 with the C++ tools, and the Windows SDK.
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

The AccessibleApps build scripts (`dodebugbuild.bat`, `dobuild.bat` and `deploy.bat`) copy these files into the application
folders, over Qt's own plugin. Nothing needs copying by hand.

## Status

- The sources are Qt 6.12.0's, and the project file and the resources have been checked. The compile has been run on
  Windows. The most recent change, the split of the resource files, has not yet been confirmed by a Windows build.
- NVDA has not yet been tested with the patched plugin. The fix is untested on Windows.
- The plugin uses Qt's private APIs. It is tied to Qt 6.12.0. Rebuild it for any other Qt version.

## Passing the fix back to Qt

`patches\QTBUG148651-qt-6.12.0.patch` is the complete change, against Qt 6.12.0's `qtbase`. Apply it from the Qt source root
with `patch -p1`. The property test in it can be removed once the fix has been tested on other controls, so that the fix
applies to every text control.

## Licence

The sources in `src\` and `3rdparty\` (except `3rdparty\vulkan\`) are from Qt 6.12.0, under the licences in their headers
(LGPL-3.0-only, GPL-2.0-only or GPL-3.0-only, or the Qt commercial licence). The fix is the only change to them.

`3rdparty\vulkan\` is the Khronos Vulkan headers, under the Apache License 2.0. The licence text is in
`3rdparty\vulkan\LICENSE-Apache-2.0.txt`.
