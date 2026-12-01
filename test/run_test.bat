@echo off
rem
rem run_test.bat - runs the test under cdb (the Windows debugger) and keeps the logs in test\logs
rem
rem   run_test            runs the probe: the caret line at every line of the test text, through UI Automation (the route
rem                       NVDA uses for braille) and through IAccessible2.  The results are printed, and kept in:
rem                         test\logs\probe-<time>.txt   what the test found: the plugin in use, and each line
rem                         test\logs\cdb-<time>.txt     the debugger log: each call to the plugin's line calculation
rem                                                      (ExpandToEnclosingUnit) with its TextUnit and stack, and any crash
rem   run_test --window   runs the window under cdb, for testing by hand (NVDA, Accessibility Insights).  Close it to finish.
rem
rem cdb stops at the start of the program, so the breakpoints in probe.cdb are set before it runs (no -g).
rem Run build_test.bat first.  cdb.exe comes with the Debugging Tools for Windows (part of the Windows SDK).
rem

setlocal EnableExtensions

set "HERE=%~dp0"
if "%HERE:~-1%"=="\" set "HERE=%HERE:~0,-1%"
set "EXE=%HERE%\bin\test.exe"
if not exist "%EXE%" (
  echo ERROR: %EXE% not found - run build_test.bat first
  exit /b 1
)

rem find cdb.exe: on the PATH, else in the usual Windows SDK folders (64-bit first)
set "CDB="
where cdb >nul 2>&1 && set "CDB=cdb"
if not defined CDB if exist "%ProgramFiles(x86)%\Windows Kits\10\Debuggers\x64\cdb.exe" set "CDB=%ProgramFiles(x86)%\Windows Kits\10\Debuggers\x64\cdb.exe"
if not defined CDB if exist "%ProgramFiles%\Windows Kits\10\Debuggers\x64\cdb.exe" set "CDB=%ProgramFiles%\Windows Kits\10\Debuggers\x64\cdb.exe"
if not defined CDB (
  echo ERROR: cdb.exe was not found - install the Debugging Tools for Windows from the Windows SDK
  exit /b 1
)

set "LOGS=%HERE%\logs"
if not exist "%LOGS%" mkdir "%LOGS%"
for /f %%T in ('powershell -NoProfile -Command "Get-Date -Format yyyyMMdd-HHmmss"') do set "STAMP=%%T"
set "CDBLOG=%LOGS%\cdb-%STAMP%.txt"
set "PROBELOG=%LOGS%\probe-%STAMP%.txt"

if /i "%~1"=="--window" goto window

echo Running the probe under cdb...
echo.
"%CDB%" -logo "%CDBLOG%" -cf "%HERE%\probe.cdb" "%EXE%" --probe "%PROBELOG%"

echo.
echo ==== Results
if exist "%PROBELOG%" (
  findstr /b /c:"RESULT" /c:"plugin:" /c:"IAccessible2" /c:"Qt version" /c:"exit code" "%PROBELOG%"
) else (
  echo ERROR: the probe wrote no log - see the debugger log
)
echo.
echo Logs:
echo   %PROBELOG%
echo   %CDBLOG%
exit /b 0

:window
echo Running the window under cdb - close it to finish.
"%CDB%" -logo "%CDBLOG%" -cf "%HERE%\probe.cdb" "%EXE%"
echo.
echo Debugger log: %CDBLOG%
exit /b 0
