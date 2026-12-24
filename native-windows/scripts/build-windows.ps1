[CmdletBinding()]
param(
 [string]$QtRoot = $env:QT_ROOT,
 [string]$VlcSdk = $env:VLC_SDK,
 [string]$VlcRuntime = $env:VLC_ROOT,
 [string]$Configuration = "Release"
)
$ErrorActionPreference = "Stop"
$ProjectRoot = Split-Path -Parent $PSScriptRoot
$BuildDir = Join-Path $ProjectRoot "build"
if (-not $QtRoot -or -not (Test-Path $QtRoot)) { throw "Set QT_ROOT to the Qt MSVC installation." }
if (-not $VlcSdk -or -not (Test-Path (Join-Path $VlcSdk "include\vlc\vlc.h"))) { throw "Set VLC_SDK to a folder containing include\vlc\vlc.h." }
if (-not (Get-Command cmake -ErrorAction SilentlyContinue)) { throw "CMake is not installed or not on PATH." }
cmake -S $ProjectRoot -B $BuildDir -A x64 "-DCMAKE_PREFIX_PATH=$QtRoot" "-DVLC_SDK_ROOT=$VlcSdk"
if ($LASTEXITCODE -ne 0) { throw "CMake configure failed." }
cmake --build $BuildDir --config $Configuration
if ($LASTEXITCODE -ne 0) { throw "Native build failed." }
$Exe = Join-Path $BuildDir "$Configuration\InfinityPlayer.exe"
if (-not (Test-Path $Exe)) { throw "Executable not found: $Exe" }
$WindeployQt = Join-Path $QtRoot "bin\windeployqt.exe"
if (Test-Path $WindeployQt) {
 & $WindeployQt --release --no-translations $Exe
 if ($LASTEXITCODE -ne 0) { throw "windeployqt failed." }
}
if ($VlcRuntime) {
 $outputDir = Split-Path $Exe
 $runtimeDlls = Get-ChildItem -Path $VlcRuntime -Filter "*.dll" -File
 if (-not ($runtimeDlls | Where-Object Name -eq "libvlc.dll")) { throw "libvlc.dll missing in VLC runtime." }
 foreach ($dll in $runtimeDlls) { Copy-Item $dll.FullName $outputDir -Force }
 $plugins = Join-Path $VlcRuntime "plugins"
 if (-not (Test-Path $plugins)) { throw "Missing VLC plugins: $plugins" }
 $allowlist = Join-Path $ProjectRoot "VLC-PLUGIN-ALLOWLIST.json"
 $stager = Join-Path $PSScriptRoot "Stage-VlcPluginAllowlist.ps1"
 $report = Join-Path $outputDir "VLC-PLUGIN-ALLOWLIST-REPORT.json"
 if (-not (Test-Path $allowlist) -or -not (Test-Path $stager)) { throw "VLC plugin allowlist or staging script is missing." }
 & pwsh -NoProfile -ExecutionPolicy Bypass -File $stager -SourcePluginDirectory $plugins -DestinationPluginDirectory (Join-Path $outputDir "plugins") -AllowlistFile $allowlist -ReportFile $report
 if ($LASTEXITCODE -ne 0) { throw "VLC plugin allowlist staging failed." }
 Copy-Item $allowlist $outputDir -Force
 Copy-Item (Join-Path $ProjectRoot "VLC-PLUGIN-ALLOWLIST.md") $outputDir -Force
} else { Write-Warning "VLC runtime not copied; set VLC_ROOT before packaging." }
Write-Host "Build output: $Exe"
