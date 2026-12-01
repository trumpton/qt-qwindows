# QTBUG-148651: probe run, passing

## What was run

- Test: `test\run_test.bat`, which runs `test\bin\test.exe --probe` under cdb (Windows Debugger 10.0.22621.3233).
- Test program: `test.exe`, a debug build of the QPlainTextEdit test in `qt-qwindows\test`. The text box is inside a host window.
- Qt: 6.12.0, msvc2022_64.
- Plugin: `test\bin\platforms\qwindowsd.dll`, 4072448 bytes, dated 2026-12-01T21:58:26 in the probe log. It is the patched debug plugin built from `qt-qwindows`, with the property test removed from the fix.
- Commit: to be recorded. The run needed the host-window change in `test\main.cpp`, so the checkout was at or after commit `2fa4eb7`. `save_evidence.bat` records the exact commit and the plugin checksum when the logs are saved.
- Text: 95 lines, with blank lines first, after one, two and four lines, after eighty lines, and a blank final line in the document.

## Results

```
RESULT UIA (the route NVDA uses for braille): 96 PASS, 0 FAIL, 0 ERROR
RESULT IA2 (Qt's text interface): 96 PASS, 0 FAIL
exit code 0
```

Every UIA line returned the line the caret was on. Blank lines came back as a line break alone (`\n`), and the final empty line came back as an empty range.

The cdb log shows one call to the plugin's `ExpandToEnclosingUnit` for each of the 96 lines, with `rdx=3` (`TextUnit_Line`), so the patched branch ran for every line.

Also manual: the `run_test.bat --window` run showed blank lines correctly on the braille display (reported earlier with the same plugin).

## Not yet done

- **No baseline.** This run shows the probe passes with the patched plugin. It does not yet show the probe fails without the fix. That needs a run with Qt's own plugin, or the plugin from before the fix, which should show FAIL lines on the blank lines.
- **Messages not explained.** The log has a first-chance exception (`8001010d`) at start-up, and an OLEAUT32 `Library not registered` message on each UIA call. Neither stops the run or changes the results.
- **Logs not yet saved here.** The full `probe-` and `cdb-` logs are on the test machine in `test\logs`, and need `save_evidence.bat` to be copied into this folder.
