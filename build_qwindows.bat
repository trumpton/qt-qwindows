@echo off
rem
rem build_qwindows.bat - builds the patched Qt 6.12.0 Windows platform plugin (qwindows.dll) on its own
rem
rem   build_qwindows [debug | release]        (default: release)
rem
rem Builds qwindows.pro in build\<config>\ and copies the plugin to out\<config>\:
rem   release:  out\release\qwindows.dll
rem   debug:    out\debug\qwindowsd.dll
rem
rem It does not build Qt.  Run winshell.bat first (it finds Qt and sets up MSVC), in the same window.
rem Qt 6.12.0 (MSVC 2022, 64-bit) must be the Qt that winshell.bat finds.
rem

setlocal EnableExtensions

if not defined WINSHELL_OK goto no_winshell

set "HERE=%~dp0"
if "%HERE:~-1%"=="\" set "HERE=%HERE:~0,-1%"

set "CFG=%~1"
if "%CFG%"=="" set "CFG=release"
if /i "%CFG%"=="debug" (
  set "CFG=debug"
  set "DLLNAME=qwindowsd.dll"
) else if /i "%CFG%"=="release" (
  set "CFG=release"
  set "DLLNAME=qwindows.dll"
) else (
  goto usage
)

set "QMAKE=%QTBIN%\qmake.exe"
if not exist "%QMAKE%" goto no_qmake

set "BUILD=%HERE%\build\%CFG%"
set "OUT=%HERE%\out\%CFG%"

echo.
echo ==== Building the patched Qt platform plugin, %CFG%
echo      Qt: %QTBIN%
echo.

if exist "%BUILD%" rmdir /s /q "%BUILD%"
mkdir "%BUILD%"
if errorlevel 1 goto failed
cd /d "%BUILD%"
if errorlevel 1 goto failed

"%QMAKE%" "%HERE%\qwindows.pro" -spec win32-msvc CONFIG+=%CFG%
if errorlevel 1 goto failed

nmake
if errorlevel 1 goto failed

rem the DLL is in the build folder, or in its release or debug folder, depending on the qmake setup
set "SRC="
if exist "%BUILD%\%DLLNAME%" set "SRC=%BUILD%\%DLLNAME%"
if exist "%BUILD%\%CFG%\%DLLNAME%" set "SRC=%BUILD%\%CFG%\%DLLNAME%"
if not defined SRC goto no_dll

if not exist "%OUT%" mkdir "%OUT%"
copy /y "%SRC%" "%OUT%\%DLLNAME%" >nul
if errorlevel 1 goto failed
rem the debug symbols, for cdb (test\build_test.bat and test\run_test.bat use them)
set "SRCPDB=%SRC:.dll=.pdb%"
if exist "%SRCPDB%" copy /y "%SRCPDB%" "%OUT%\" >nul

cd /d "%HERE%"
echo.
echo ================================================================
echo BUILD SUCCEEDED: %OUT%\%DLLNAME%
echo.
echo dodebugbuild, dobuild and deploy copy it into the application folders.
echo ================================================================
exit /b 0

:no_winshell
echo ERROR: winshell.bat has not been run in this window.
echo        Run winshell.bat from the AccessibleApps folder first, in this window.
exit /b 1

:usage
echo Usage: build_qwindows [debug ^| release]
exit /b 1

:no_qmake
echo ERROR: qmake was not found at %QMAKE%
echo        Run winshell.bat first.
exit /b 1

:no_dll
echo ERROR: %DLLNAME% was not found after the build in %BUILD%
exit /b 1

:failed
echo.
echo ================================================================
echo BUILD FAILED - see the output above for the errors
echo ================================================================
cd /d "%HERE%"
exit /b 1
