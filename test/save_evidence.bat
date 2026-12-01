@echo off
rem
rem save_evidence.bat - copies a probe run and its cdb log from test\logs into ..\evidence\<name>, with a summary
rem
rem   save_evidence name [time]
rem
rem   name  - the folder to make in evidence, e.g. 2026-12-01-probe-pass-2
rem   time  - the run's time stamp, e.g. 20261201-230457 (default: the newest run in test\logs)
rem
rem The summary records the qt-qwindows commit, the SHA256 of the plugin tested, and the results.
rem

setlocal EnableExtensions

set "NAME=%~1"
if "%NAME%"=="" goto usage

set "HERE=%~dp0"
if "%HERE:~-1%"=="\" set "HERE=%HERE:~0,-1%"
set "LOGS=%HERE%\logs"
set "EV=%HERE%\..\evidence\%NAME%"
set "PLUGIN=%HERE%\bin\platforms\qwindowsd.dll"

if not "%~2"=="" (
  set "PROBE=%LOGS%\probe-%~2.txt"
) else (
  set "PROBE="
  for /f "delims=" %%F in ('dir /b /o-d "%LOGS%\probe-*.txt" 2^>nul') do if not defined PROBE set "PROBE=%LOGS%\%%F"
)
if not defined PROBE goto no_probe
if not exist "%PROBE%" goto no_probe

for %%F in ("%PROBE%") do set "PROBENAME=%%~nxF"
for %%F in ("%PROBE%") do set "STAMP=%%~nF"
set "STAMP=%STAMP:probe-=%"
set "CDB=%LOGS%\cdb-%STAMP%.txt"

if not exist "%EV%" mkdir "%EV%"
copy /y "%PROBE%" "%EV%\" >nul
if errorlevel 1 exit /b 1
if exist "%CDB%" copy /y "%CDB%" "%EV%\" >nul

set "HASH="
if exist "%PLUGIN%" (
  for /f %%H in ('certutil -hashfile "%PLUGIN%" SHA256 ^| findstr /v ":"') do if not defined HASH set "HASH=%%H"
)
set "COMMIT="
for /f %%C in ('git -C "%HERE%\.." rev-parse --short HEAD 2^>nul') do set "COMMIT=%%C"

> "%EV%\summary.md" echo # Evidence: %NAME%
>> "%EV%\summary.md" echo.
>> "%EV%\summary.md" echo qt-qwindows commit: %COMMIT%
>> "%EV%\summary.md" echo Plugin tested: %PLUGIN%
>> "%EV%\summary.md" echo Plugin SHA256: %HASH%
>> "%EV%\summary.md" echo Probe log: %PROBENAME%
>> "%EV%\summary.md" echo.
>> "%EV%\summary.md" echo ## Results
>> "%EV%\summary.md" echo.
>> "%EV%\summary.md" echo ```
findstr /b /c:"plugin:" /c:"Qt version" /c:"RESULT" /c:"exit code" "%PROBE%" >> "%EV%\summary.md"
>> "%EV%\summary.md" echo ```

echo Saved to %EV%
echo   %PROBENAME%
if exist "%CDB%" echo   cdb-%STAMP%.txt
echo Commit the folder with git, then push.
exit /b 0

:no_probe
echo ERROR: no probe log was found in %LOGS% - run run_test.bat first, or give a time stamp
exit /b 1

:usage
echo Usage: save_evidence name [time]
echo   e.g. save_evidence 2026-12-01-probe-pass-2
exit /b 1
