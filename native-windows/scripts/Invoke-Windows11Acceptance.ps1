[CmdletBinding()]
param(
    [string]$PlayerPath = ""
)

$ErrorActionPreference = "Stop"

function Get-SafeDeviceList {
    param([string]$Class)
    try {
        if (Get-Command Get-PnpDevice -ErrorAction SilentlyContinue) {
            return @(Get-PnpDevice -Class $Class -Status OK -ErrorAction Stop |
                Select-Object -First 40 FriendlyName, Class, Status)
        }
    } catch {
        return @()
    }
    return @()
}

$os = Get-CimInstance Win32_OperatingSystem
$gpus = @(Get-CimInstance Win32_VideoController |
    Select-Object Name, DriverVersion, VideoProcessor)
$audioEndpoints = Get-SafeDeviceList -Class "AudioEndpoint"
$bluetoothDevices = Get-SafeDeviceList -Class "Bluetooth"

if ([string]::IsNullOrWhiteSpace($PlayerPath)) {
    $candidate = Join-Path $PSScriptRoot "..\build\Release\InfinityPlayer.exe"
    if (Test-Path -LiteralPath $candidate) {
        $PlayerPath = (Resolve-Path -LiteralPath $candidate).Path
    }
}

$playerExists = -not [string]::IsNullOrWhiteSpace($PlayerPath) -and
    (Test-Path -LiteralPath $PlayerPath -PathType Leaf)

Write-Host ""
Write-Host "Infinity Player — Windows acceptance report" -ForegroundColor Cyan
Write-Host "OS: $($os.Caption) | Build: $($os.BuildNumber)"
Write-Host "GPU(s):"
foreach ($gpu in $gpus) {
    Write-Host "  - $($gpu.Name) | Driver $($gpu.DriverVersion)"
}
Write-Host "Active audio endpoints: $($audioEndpoints.Count)"
foreach ($endpoint in $audioEndpoints) {
    Write-Host "  - $($endpoint.FriendlyName)"
}
Write-Host "Bluetooth devices detected: $($bluetoothDevices.Count)"
Write-Host "Player EXE found: $playerExists"
if ($playerExists) {
    Write-Host "Player path: $PlayerPath"
}

$checks = @(
    @{ Id="WIN11-01"; Area="Install"; Prompt="On a clean Windows 11 account/machine, install the package and launch Infinity Player from the Start menu." },
    @{ Id="AUDIO-01"; Area="Local playback"; Prompt="Play local MP3/FLAC/WAV; confirm audible output, seek, volume, equalizer and spectrum." },
    @{ Id="VIDEO-01"; Area="Video UI"; Prompt="Play a local video; confirm video output, fullscreen auto-hide, mini-player and aspect/zoom controls." },
    @{ Id="IPTV-01"; Area="IPTV audio"; Prompt="Play your provider HLS/M3U channel; confirm audible audio, then switch every listed alternate audio rendition." },
    @{ Id="EPG-01"; Area="XMLTV / EPG"; Prompt="Import your provider XMLTV feed; verify tvg-id channel matching and programme times in the Windows local timezone." },
    @{ Id="YT-01"; Area="YouTube"; Prompt="Play a public YouTube video; verify audio/video sync, quality cap and English/Hindi CC timing. Do not paste or record signed stream URLs." },
    @{ Id="AUDIO-02"; Area="Bluetooth / USB"; Prompt="Switch from Windows default to a Bluetooth headset and a USB audio device; confirm audible output, disconnect/reconnect, then return to System default." },
    @{ Id="HEVC-01"; Area="HEVC decode"; Prompt="Play a known-good HEVC Main and Main10 sample; record whether VLC uses hardware or software decode. GT 710 Kepler should use software for HEVC." },
    @{ Id="PROFILE-01"; Area="Profile backup"; Prompt="Record several audio plays, export the profile, import into a new profile, and verify Most Played counts and playlist isolation." },
    @{ Id="SETTINGS-UI-04"; Area="Appearance studio"; Prompt="Set primary and companion accent colours, primary and surface background colours, and a wallpaper; restart the app and confirm the choices persist. Test Reset background." },
    @{ Id="SETTINGS-UI-05"; Area="Motion and click sound"; Prompt="Switch Motion & Wave Animation between Full, Subtle and Off; confirm wave seek and page transitions respond. Toggle UI Click Sound and confirm button feedback turns on/off." },
    @{ Id="SETTINGS-UI-06"; Area="Hue harmony / gradient background"; Prompt="Move both Quick Hue Harmony sliders through multiple hues, then choose custom colours manually; confirm paired accent and background gradient update and persist after restart." },
    @{ Id="PRIVACY-01"; Area="Privacy and storage"; Prompt="Turn Remember recent media off and play a track; confirm it is not added to Recent History. Turn it on, play again, then Clear history/play counts/favourites and verify Library files remain and original media are untouched." },
    @{ Id="MUSIC-04"; Area="Sub-bass"; Prompt="Play a known local audio file and move Sub-Bass Boost from 0 to 6 and 12 dB; verify the 60 Hz EQ band changes without clipping, then restore 0 dB." },
    @{ Id="MUSIC-05"; Area="Pitch preservation"; Prompt="Toggle Preserve Pitch, restart the app, and test 0.5x, 1x and 2x playback on a voice/music file. Confirm pitch behavior and setting persistence." },
    @{ Id="PLAYER-02"; Area="Player gestures"; Prompt="On the video surface, swipe horizontally to seek, swipe vertically on left for brightness and right for volume, use mouse wheel for volume, double-click for fullscreen, and test Ctrl+Up/Down, M, E and G." },
    @{ Id="PLAYER-03"; Area="Main and mini-player transport"; Prompt="Use main and mini-player Previous/Next, -10s/+10s, Play/Pause and volume controls; move either volume slider and verify the other follows, then close and reopen the mini-player." },
    @{ Id="VIDEO-EDGE-01"; Area="Independent 4-side video stretch"; Prompt="Play a local video, open 4-Side Stretch, change Top/Bottom/Left/Right separately in 0.1% steps, include positive and negative values, and confirm the child video remains clipped within its viewport. Restart and confirm all four values and zoom persist; Reset 100% must restore all edges and zoom." },
    @{ Id="VIDEO-FIT-01"; Area="Fit Fill Stretch display modes"; Prompt="Play a 4:3 and a 16:9 local video. Select Fit, Fill and Stretch separately; resize the main window, enter/exit fullscreen and reopen the player. Verify Fit preserves source/custom aspect, Fill crops to the current viewport ratio, Stretch forces the viewport ratio without crop, and the selected mode persists after restart. In Fit, verify the explicit Aspect and Crop selectors still apply; switch back from Fill/Stretch and confirm the saved manual choices return." },
    @{ Id="PACKAGE-01"; Area="Portable / uninstall"; Prompt="Extract and launch the portable ZIP, then uninstall the installed package and verify the app is removed cleanly." }
)

$results = @()
foreach ($check in $checks) {
    Write-Host ""
    Write-Host "[$($check.Id)] $($check.Area)" -ForegroundColor Yellow
    Write-Host $check.Prompt
    do {
        $answer = (Read-Host "Result: [P]ass / [F]ail / [S]kip").Trim().ToUpperInvariant()
    } while ($answer -notin @("P", "F", "S"))

    $status = switch ($answer) {
        "P" { "passed" }
        "F" { "failed" }
        default { "skipped" }
    }
    $note = ""
    if ($status -eq "failed") {
        $note = Read-Host "Short failure note (do not include passwords, tokens or signed URLs)"
        $note = [regex]::Replace($note, '(?i)https?://\S+', '[redacted-url]')
        $note = [regex]::Replace($note, '(?i)\b(token|key|sig|signature|auth|password)=([^&\s]+)', '$1=[redacted]')
    }
    $results += [pscustomobject]@{
        id = $check.Id
        area = $check.Area
        status = $status
        note = $note
    }
}

$windows11 = $os.Caption -match "Windows 11"
$failed = @($results | Where-Object status -eq "failed").Count
$skipped = @($results | Where-Object status -eq "skipped").Count
$overall = if (-not $windows11) { "not-windows-11" } elseif ($failed -gt 0) { "failed" } elseif ($skipped -gt 0) { "incomplete" } else { "passed" }

$playerReportPath = $null
if ($playerExists) {
    $playerReportPath = $PlayerPath
}

$report = [pscustomobject]@{
    schemaVersion = 1
    createdUtc = [DateTime]::UtcNow.ToString("o")
    operatingSystem = [pscustomobject]@{
        caption = $os.Caption
        version = $os.Version
        build = $os.BuildNumber
        isWindows11 = $windows11
    }
    player = [pscustomobject]@{
        path = $playerReportPath
        exists = $playerExists
    }
    gpus = $gpus
    audioEndpoints = $audioEndpoints
    bluetoothDevices = $bluetoothDevices
    summary = [pscustomobject]@{
        overall = $overall
        passed = @($results | Where-Object status -eq "passed").Count
        failed = $failed
        skipped = $skipped
    }
    results = $results
}

$documents = [Environment]::GetFolderPath("MyDocuments")
if ([string]::IsNullOrWhiteSpace($documents)) {
    $documents = $HOME
}
$stamp = Get-Date -Format "yyyyMMdd-HHmmss"
$reportPath = Join-Path $documents "InfinityPlayer-Windows11-Acceptance-$stamp.json"
$report | ConvertTo-Json -Depth 8 | Set-Content -LiteralPath $reportPath -Encoding UTF8

Write-Host ""
Write-Host "Overall: $overall | Passed: $($report.summary.passed) | Failed: $failed | Skipped: $skipped"
Write-Host "Report saved to: $reportPath" -ForegroundColor Green
Write-Host "Review the report before sharing; device names and paths are included, but no media URLs are collected."
if ($overall -eq "failed") { exit 1 }
if ($overall -ne "passed") { exit 2 }
exit 0
