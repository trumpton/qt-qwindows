# plugin_is_stale.ps1 - exit code 0 when the built plugin is newer than every plugin source file, and 1 when it is
# missing or older than a source file.  The sources are src, 3rdparty, the project file, the resource files and
# build_qwindows.bat.  The test, patches, evidence and documentation files do not change the plugin.
param(
    [string]$Dll,
    [string]$Root
)

if (-not (Test-Path -LiteralPath $Dll)) { exit 1 }
$dllTime = (Get-Item -LiteralPath $Dll).LastWriteTime

$items = @(
    (Join-Path $Root 'src'),
    (Join-Path $Root '3rdparty'),
    (Join-Path $Root 'qwindows.pro'),
    (Join-Path $Root 'cursors.qrc'),
    (Join-Path $Root 'openglblacklists.qrc'),
    (Join-Path $Root 'build_qwindows.bat')
)
$sources = Get-ChildItem -LiteralPath $items -Recurse -File -ErrorAction SilentlyContinue
$newest = ($sources | Measure-Object -Property LastWriteTime -Maximum).Maximum

if ($newest -gt $dllTime) { exit 1 }
exit 0
