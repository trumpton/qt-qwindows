# Evidence

Recorded results of the QTBUG-148651 tests, kept with the release that was tested.

Each run has its own folder, named for the date and the run:

- `summary.md`: what was tested, the commit and the plugin checksum, and the results.
- `probe-<time>.txt`: the probe's log. It has the Qt version, the plugin in use, and a line for each line of the test text.
- `cdb-<time>.txt`: the debugger log. It shows each call to the plugin's line calculation (`ExpandToEnclosingUnit`).

To add a run, run `test\run_test.bat` on the test machine, then run `test\save_evidence.bat <name>` (or `save_evidence.bat <name> <time>` for an older run). Commit the new folder.

## Runs

| Folder | Date | Result | Plugin |
|---|---|---|---|
| `2026-12-01-probe-pass-1` | 2026-12-01 | UIA 96 PASS, IA2 96 PASS | patched `qwindowsd.dll`, Qt 6.12.0 |
| `2026-12-02-easynotepad-installed` | 2026-12-02 | EasyNotepad fixed by hand, with a braille display | patched `qwindows.dll` in the installed bundle, Qt 6.12.0 |
