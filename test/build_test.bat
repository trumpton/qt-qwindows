@echo off
rem
rem build_test.bat - builds the patched plugin (debug), then the test program (debug), and sets up test\bin
rem
rem   build_test [--clean]
rem
rem The plugin is built by ..\build_qwindows.bat debug only when out\debug\qwindowsd.dll is missing, older than the
rem plugin sources, or --clean is given.  winshell.bat must have been run in this window first.
rem Afterwards test\bin has test.exe, the Qt debug libraries (windeployqt --debug) and platforms\qwindowsd.dll, which
rem is the patched plugin, with its debug symbols (qwindowsd.pdb).  run_test.bat runs it.
rem

setlocal EnableExtensions

if not defined WINSHELL_OK goto no_winshell

set "HERE=%~dp0"
if "%HERE:~-1%"=="\" set "HERE=%HERE:~0,-1%"
set "BUILD=%HERE%\build\debug"
set "BIN=%HERE%\bin"
set "QMAKE=%QTBIN%\qmake.exe"
set "WINDEPLOYQT=%QTBIN%\windeployqt.exe"

set "DLL=%HERE%\..\out\debug\qwindowsd.dll"
set "PLUGIN_BUILD="
if /i "%~1"=="--clean" set "PLUGIN_BUILD=1"
if not defined PLUGIN_BUILD (
  powershell -NoProfile -ExecutionPolicy Bypass -File "%HERE%\..\plugin_is_stale.ps1" -Dll "%DLL%" -Root "%HERE%\.." >nul
  if errorlevel 1 set "PLUGIN_BUILD=1"
)
echo.
if defined PLUGIN_BUILD (
  echo ==== The patched plugin, debug: building it
  call "%HERE%\..\build_qwindows.bat" debug
  if errorlevel 1 goto failed
) else (
  echo ==== The patched plugin, debug: not rebuilt, it is newer than the sources - use --clean to rebuild it
)

echo.
echo ==== The test program (debug)
if exist "%BUILD%" rmdir /s /q "%BUILD%"
mkdir "%BUILD%"
cd /d "%BUILD%"
if errorlevel 1 goto failed
"%QMAKE%" "%HERE%\test.pro" -spec win32-msvc CONFIG+=debug
if errorlevel 1 goto failed
nmake
if errorlevel 1 goto failed

set "EXE="
if exist "%BUILD%\debug\test.exe" set "EXE=%BUILD%\debug\test.exe"
if exist "%BUILD%\test.exe" set "EXE=%BUILD%\test.exe"
if not defined EXE goto no_exe

echo.
echo ==== test\bin
if exist "%BIN%" rmdir /s /q "%BIN%"
mkdir "%BIN%"
copy /y "%EXE%" "%BIN%\test.exe" >nul
if errorlevel 1 goto failed
set "EXEPDB=%EXE:.exe=.pdb%"
if exist "%EXEPDB%" copy /y "%EXEPDB%" "%BIN%\test.pdb" >nul
cd /d "%BIN%"
"%WINDEPLOYQT%" --debug test.exe
if errorlevel 1 goto failed

rem windeployqt has put Qt's own plugin in platforms: put the patched one in its place, with its symbols
copy /y "%HERE%\..\out\debug\qwindowsd.dll" "%BIN%\platforms\qwindowsd.dll" >nul
if errorlevel 1 goto failed
copy /y "%HERE%\..\out\debug\qwindowsd.pdb" "%BIN%\platforms\qwindowsd.pdb" >nul
if errorlevel 1 goto failed

cd /d "%HERE%"
echo.
echo ================================================================
echo BUILD SUCCEEDED: %BIN%\test.exe
echo Run it with run_test.bat (the probe) or run_test.bat --window
echo ================================================================
exit /b 0

:no_winshell
echo ERROR: winshell.bat has not been run in this window.
echo        Run winshell.bat from the AccessibleApps folder first, in this window.
exit /b 1

:no_exe
echo ERROR: test.exe was not found after the build in %BUILD%
goto failed

:failed
echo.
echo ================================================================
echo BUILD FAILED - see the output above for the errors
echo ================================================================
cd /d "%HERE%"
exit /b 1
