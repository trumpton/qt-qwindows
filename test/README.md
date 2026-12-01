# Test: the caret line in a QPlainTextEdit

A small program with a `QPlainTextEdit` that uses the patched plugin, and a probe that checks the caret line on every line
of the text. The text has blank lines in several places: first in the text, one, two and four in a row, and eighty in a row,
with a blank line at the end of the document.

## Build and run

Run `winshell.bat` from the AccessibleApps folder first, in the same command window. Then:

```bash
build_test.bat
run_test.bat
```

`build_test.bat` builds the patched plugin (debug) with `..\build_qwindows.bat debug`, then the test program (debug), and
puts them in `test\bin`, with the Qt debug libraries and the patched plugin (`platforms\qwindowsd.dll` and its symbols).
The plugin is rebuilt only when `out\debug\qwindowsd.dll` is missing, older than a plugin source file, or when you run
`build_test.bat --clean`.

`run_test.bat` runs the probe under cdb, the Windows debugger. Its results are printed, and kept in `test\logs`:

- `probe-<time>.txt`: the Qt version, the plugin in use (its path, size and date), and one line for each line of the
  text. The last two lines are the totals.
- `cdb-<time>.txt`: the debugger's log. It shows each call to the plugin's line calculation
  (`ExpandToEnclosingUnit`) with the `TextUnit` it was asked for and the stack, and any crash with its stack.

`run_test.bat --window` runs the window itself, under cdb, for testing by hand with NVDA. Close the window to finish.

## What the probe checks

For each line, the caret is put at the start of the line, and the probe asks for the caret's line in two ways:

- **UIA**: through Windows UI Automation, which is what a screen reader uses for braille. The line is the caret expanded to
  `TextUnit_Line`, as NVDA does. This is the route the plugin fix changes.
- **IA2**: through Qt's own IAccessible2 text interface, `textAtOffset` at the line boundary. The plugin does not change this
  route. It shows whether Qt's own calculation has the same bug.

Each is PASS when the line it gives is the line the caret is on. A blank line should give the blank line, not the line before.

The `RESULT` lines at the end give the totals. The probe's exit code is 0 when every UIA line passes.

## Reading the results

- If UIA shows FAIL and IA2 shows PASS, the plugin fix is not in use, or is not working.
- If both show FAIL, the bug is in both routes.
- If the plugin line shows `Qt's qwindowsd.dll` (not in `qt-qwindows\out`), the Qt plugin is being used, not the patched one.

The `probe` line shows the plugin's path, so check that it is `test\bin\platforms\qwindowsd.dll`.
