# Patch for QTBUG-148651 (Qt 6.12.0)

Qt's Windows UI Automation gives the line at a blank line the wrong range, so a screen reader (NVDA, through a braille
display) shows the line before it. The bug report is at https://qt-project.atlassian.net/browse/QTBUG-148651.

## What is wrong

`QWindowsUiaTextRangeProvider::ExpandToEnclosingUnit()` in
`qtbase/src/plugins/platforms/windows/uiautomation/qwindowsuiatextrangeprovider.cpp` works out the line for a caret from the
document text:

- searching backwards for the start, it skips the caret's own line break when the caret is on a blank line, and so finds the
  start of the line before;
- searching forwards for the end, it treats two line breaks in a row as one, so a blank line is merged into the line before it.

With the caret on a blank line, the range is the line before plus the blank line, so the screen reader reads the line before.

## The patch

`QTBUG148651-qt-6.12.0.patch` is made against Qt 6.12.0's `qtbase`, and adds one branch for `TextUnit_Line`. The branch is
used only when the object has the property `QTBUG148651Fix` set to true, so every other accessibility object keeps Qt's
original code.

The branch finds the line from the nearest line break on each side of the caret. That gives the right range for any number of
blank lines, a caret after a final line break (the empty line that follows it, as an empty range), and empty text.

## Applying it

From the root of the Qt 6.12.0 source (`qt-everywhere-src-6.12.0`):

```bash
patch -p1 < QTBUG148651-qt-6.12.0.patch
```

The `src\` folder of this repository is Qt 6.12.0's source with this patch already applied, and `build_qwindows.bat`
builds it.

## Status

The line logic was checked with a copy of the same steps on test text, at every caret position, for runs of 0 to 80 blank
lines, for text that ends with a line break, and for empty text. The Windows build and the NVDA behaviour are not yet
confirmed.
