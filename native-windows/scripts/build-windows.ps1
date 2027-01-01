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
$QtPlugins = Join-Path $QtRoot "plugins"
$DestinationPlugins = Join-Path (Split-Path $Exe) "plugins"
if (-not (Test-Path $WindeployQt)) { throw "windeployqt was not found: $WindeployQt" }
if (-not (Test-Path (Join-Path $QtPlugins "platforms\qwindows.dll"))) { throw "Qt Windows platform plugin is missing from the selected Qt installation." }
$LegacyQtPluginDirectories = @("generic", "iconengines", "imageformats", "multimedia", "networkinformation", "platforms", "styles", "tls")
$ApplicationDirectory = Split-Path $Exe
foreach ($pluginDirectory in $LegacyQtPluginDirectories) {
 $legacyPath = Join-Path $ApplicationDirectory $pluginDirectory
 if (Test-Path -LiteralPath $legacyPath -PathType Container) {
  Remove-Item -LiteralPath $legacyPath -Recurse -Force
 }
}
if (Test-Path -LiteralPath $DestinationPlugins -PathType Container) {
 Remove-Item -LiteralPath $DestinationPlugins -Recurse -Force
}
New-Item -ItemType Directory -Force -Path $DestinationPlugins | Out-Null
# Let windeployqt select the runtime plugins required by the Release executable.
# Do not copy the complete Qt SDK plugins tree: it includes debug/tooling plugins
# and duplicates the plugin families already discovered by deployment scanning.
& $WindeployQt --release --no-translations --plugindir $DestinationPlugins $Exe
if ($LASTEXITCODE -ne 0) { throw "windeployqt failed." }
if (-not (Test-Path (Join-Path $DestinationPlugins "platforms\qwindows.dll"))) { throw "Qt platform plugin staging failed under the app-local plugins directory." }
if ($VlcRuntime) {
 $outputDir = Split-Path $Exe
 $runtimeAllowlist = Join-Path $ProjectRoot "VLC-RUNTIME-DLL-ALLOWLIST.json"
 $runtimeStager = Join-Path $PSScriptRoot "Stage-VlcRuntimeDlls.ps1"
 $runtimeReport = Join-Path $outputDir "VLC-RUNTIME-DLL-ALLOWLIST-REPORT.json"
 if (-not (Test-Path $runtimeAllowlist) -or -not (Test-Path $runtimeStager)) { throw "VLC root runtime allowlist or staging script is missing." }
 & pwsh -NoProfile -ExecutionPolicy Bypass -File $runtimeStager -SourceRuntimeDirectory $VlcRuntime -DestinationRuntimeDirectory $outputDir -AllowlistFile $runtimeAllowlist -ReportFile $runtimeReport
 if ($LASTEXITCODE -ne 0) { throw "VLC root runtime DLL staging failed." }
 Copy-Item $runtimeAllowlist $outputDir -Force
 Copy-Item (Join-Path $ProjectRoot "VLC-RUNTIME-DLL-ALLOWLIST.md") $outputDir -Force
 $plugins = Join-Path $VlcRuntime "plugins"
 if (-not (Test-Path $plugins)) { throw "Missing VLC plugins: $plugins" }
 $allowlist = Join-Path $ProjectRoot "VLC-PLUGIN-ALLOWLIST.json"
 $stager = Join-Path $PSScriptRoot "Stage-VlcPluginAllowlist.ps1"
 $report = Join-Path $outputDir "VLC-PLUGIN-ALLOWLIST-REPORT.json"
 if (-not (Test-Path $allowlist) -or -not (Test-Path $stager)) { throw "VLC plugin allowlist or staging script is missing." }
 & pwsh -NoProfile -ExecutionPolicy Bypass -File $stager -SourcePluginDirectory $plugins -DestinationPluginDirectory (Join-Path $outputDir "vlc-plugins") -AllowlistFile $allowlist -ReportFile $report
 if ($LASTEXITCODE -ne 0) { throw "VLC plugin allowlist staging failed." }
 Copy-Item $allowlist $outputDir -Force
 Copy-Item (Join-Path $ProjectRoot "VLC-PLUGIN-ALLOWLIST.md") $outputDir -Force
} else { Write-Warning "VLC runtime not copied; set VLC_ROOT before packaging." }
Write-Host "Build output: $Exe"
