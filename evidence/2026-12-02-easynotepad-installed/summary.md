# QTBUG-148651: EasyNotepad with the installed bundle, checked by hand

## What was run

- Build: `dobuild.bat --clean all` in AccessibleApps, which rebuilt `qt-qwindows` (release) and then every application. The release `qwindows.dll` was copied into `bin\platforms` after `windeployqt`.
- Install: the bundle made by `deploy.bat`, with the same release plugin copied into the base package.
- Application: EasyNotepad, from the installed bundle.
- Qt: 6.12.0, msvc2022_64.
- Commit: the AccessibleApps and qt-qwindows commits in use are not recorded here. They should be at or after `b7b528b`, which added the stale-plugin check. Record the exact commits with `git rev-parse --short HEAD` in each repository.

## Before and after

- **Before:** the installed bundle had no effect on EasyNotepad. The release plugin in `qt-qwindows\out\release` was older than the sources, and `dobuild` and `deploy` did not rebuild it. The plugin still had the old property test, which EasyNotepad's text box does not set.
- **After:** with `dobuild --clean all`, the fix works in EasyNotepad, and the blank lines are read correctly.

## Results

- EasyNotepad: fixed, by hand, with a braille display.
- Other widgets: no breakage seen during the same check. This was a manual check, not a systematic one.

## Not done

- No probe logs and no plugin checksum were saved for this run. The plugin checksum should be recorded with `certutil -hashfile`.
- ContactManager has not been checked with the installed bundle.
- The baseline run against Qt's own plugin is still needed, to show the probe fails without the fix.
