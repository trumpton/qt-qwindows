# plugin_is_stale.ps1 - exit code 0 when the built plugin is newer than every source file in the qt-qwindows folder,
# and 1 when it is missing or older than a source file.  The build, test and out folders and .git are not sources.
param(
    [string]$Dll,
    [string]$Root
)

if (-not (Test-Path -LiteralPath $Dll)) { exit 1 }
$dllTime = (Get-Item -LiteralPath $Dll).LastWriteTime

$sources = Get-ChildItem -LiteralPath $Root -Recurse -File |
    Where-Object { $_.FullName -notmatch '\\(build|out|test|\.git)\\' }
$newest = ($sources | Measure-Object -Property LastWriteTime -Maximum).Maximum

if ($newest -gt $dllTime) { exit 1 }
exit 0
