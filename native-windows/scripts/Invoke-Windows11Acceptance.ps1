[CmdletBinding()]
param(
    [string]$PlayerPath = "",
    [string]$InstallerPath = ""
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
$playerFileVersion = $null
$playerSha256 = $null
$playerSignatureStatus = $null
$playerSignerSubject = $null
if ($playerExists) {
    $playerFileVersion = (Get-Item -LiteralPath $PlayerPath).VersionInfo.FileVersion
    $playerSha256 = (Get-FileHash -LiteralPath $PlayerPath -Algorithm SHA256).Hash.ToLowerInvariant()
    $signature = Get-AuthenticodeSignature -FilePath $PlayerPath
    $playerSignatureStatus = [string]$signature.Status
    if ($signature.SignerCertificate) {
        $playerSignerSubject = $signature.SignerCertificate.Subject
    }
}

$installerExists = -not [string]::IsNullOrWhiteSpace($InstallerPath) -and
    (Test-Path -LiteralPath $InstallerPath -PathType Leaf)
$installerFileVersion = $null
$installerSha256 = $null
$installerSignatureStatus = $null
$installerSignerSubject = $null
if ($installerExists) {
    $installerFileVersion = (Get-Item -LiteralPath $InstallerPath).VersionInfo.FileVersion
    $installerSha256 = (Get-FileHash -LiteralPath $InstallerPath -Algorithm SHA256).Hash.ToLowerInvariant()
    $installerSignature = Get-AuthenticodeSignature -FilePath $InstallerPath
    $installerSignatureStatus = [string]$installerSignature.Status
    if ($installerSignature.SignerCertificate) {
        $installerSignerSubject = $installerSignature.SignerCertificate.Subject
    }
}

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
Write-Host "Installer found: $installerExists"
if ($installerExists) {
    Write-Host "Installer path: $InstallerPath"
}

$checks = @(
    @{ Id="HOME-00"; Area="Home layout and shortcuts"; Prompt="Open Home in morning, afternoon and evening; verify greeting, mood shortcuts, saved-playlist chips, Daily Mix, Continue progress and single-click playlist loading." },
    @{ Id="ARTWORK-01"; Area="Embedded and sidecar artwork"; Prompt="Test MP3 ID3 APIC, FLAC PICTURE, MP4/M4A covr, same-name JPG/JPEG/PNG/WebP sidecars, cover/folder/front image variants and a file without artwork. Confirm bounded artwork appears with a safe fallback when missing." },
    @{ Id="ARTWORK-02"; Area="Opt-in online missing album art"; Prompt="Enable Look up missing album art online, play a local audio track with no embedded/sidecar cover but valid title/artist tags, and confirm a title/artist-matching cover appears (not an unrelated first search result). Disable the option and repeat; confirm no network lookup occurs. Also test no-match metadata and a network-offline case without playback failure." },
    @{ Id="HOME-02"; Area="Home rails and responsive layout"; Prompt="Add and play several tracks; verify Most Played, Recently Added and Recently Played order. Resize Home across the compact threshold; confirm Daily Mix and Continue cards stack cleanly, artwork scales without clipping and no extra stats row appears." },
    @{ Id="LAYOUT-RESP-01"; Area="Wide desktop Recent Played rail and mini-player placement"; Prompt="At 1280 px or wider, verify the Recent Played rail appears to the right of the page content, shows profile history and Clear empties only that profile history. Verify the bottom mini-player spans the page and right rail but does not extend under the left navigation sidebar. Resize below 1280 px and confirm the right rail hides while the mini-player remains below the page content. Resize back above 1280 px and confirm the rail returns without losing history or playback." },
    @{ Id="LIB-11"; Area="Library folders and profile isolation"; Prompt="Add and scan two folders, switch profiles, rescan and Forget one registration. Verify folder lists stay profile-scoped, scans remain bounded, and no source media file or existing Library entry is deleted." },
    @{ Id="SEARCH-10"; Area="Master Search and Artists/Albums"; Prompt="Test All/Audio/Video/Other/Playlists filters and Library/Recently Played/Favourites scopes. Search artists/albums, open a group, Play group and Add group to queue; check same-name albums by different artists stay separate." },
    @{ Id="SEARCH-11"; Area="Responsive search and artwork-first groups"; Prompt="Resize the app to a narrow window and verify Search filter chips remain reachable through horizontal scrolling without clipping. Switch Audio Browse between Tracks, Artists and Albums; verify artwork cards, labels and track counts render, and switching back to Tracks restores the track grid." },
    @{ Id="SETTINGS-RESPONSIVE-01"; Area="Settings tabs on short and narrow windows"; Prompt="Open Settings at a short window height and narrow width. Scroll General & Appearance, Music Settings, Profile & Folders and Video Decoder independently; confirm the last controls on every tab remain reachable, tab labels remain selectable, and horizontal scrolling is not forced by long content." },
    @{ Id="NETWORK-UI-RESPONSIVE-01"; Area="IPTV and Online Video narrow-window controls"; Prompt="Resize IPTV and Online Video below the compact-width threshold. Verify M3U import/URL/play controls and YouTube quality/Play/playlist controls reflow vertically, remain reachable and do not clip; confirm URL fields stay full-width and the separate XMLTV URL import remains reachable." },
    @{ Id="APP-PLUGIN-DIRS-01"; Area="Qt and VLC plugin directory separation"; Prompt="Inspect the installed and portable package. Confirm Qt's plugins/platforms/qwindows.dll and other Qt plugins remain under plugins/, VLC category folders exist under vlc-plugins/, axvlc.dll is absent, and the app starts with the explicit vlc-plugins path." },
    @{ Id="PLAYLIST-17"; Area="Saved playlists and M3U8 round-trip"; Prompt="Create Audio and Video playlists, add files, load, rename, delete, shuffle and repeat. Export a playlist as M3U8 and re-import it; verify EXTINF title, group, logo, tvg-id and relative URL metadata are preserved." },
    @{ Id="AUDIO-01"; Area="Local audio playback"; Prompt="Play local MP3, FLAC and WAV files. Confirm audible output, seek, volume, Previous/Next and stable playback after navigating between pages." },
    @{ Id="EQ-01"; Area="Equalizer and spectrum"; Prompt="Test the scrollable EQ dialog on a short-height window; verify Bypass, all seven built-in presets, Custom mode, preamp and save/load/delete custom presets. Check the Equalizer page label: when it reports Open 20-band Equalizer, move every one of the twenty actual PCM-DSP sliders and drag every graph point; confirm edits change the corresponding audible frequency band. When it reports Open 10-band VLC fallback Equalizer, verify all ten fallback bands and record that the native PCM audio engine could not initialize on this device. Enable the live spectrum and confirm the smooth gradient waveform responds using 64 logarithmic FFT bins; play a steady 1.25 kHz tone and verify it appears in the expected frequency region. Fallback mode should identify VLC spectrum mode instead. Load a preset and Reset flat to verify graph refresh. Run Live Wave Test with media playing and then paused: approve the confirmation and verify the low-volume 20-step reference sweep plays alongside the original track without replacing it. Change EQ sliders and volume during the sweep and confirm the test player follows them. Click Live Wave Test again, use main-player Stop and Mini Player > Stop in separate trials; each must end the auxiliary sweep and remove its temporary WAV. Select a different track during a sweep and confirm cleanup. Confirm all band values persist after restart and audio remains clean. Open Settings > Music Settings and test stereo balance with a stereo file at Left 100%, Centre and Right 100%; verify only the opposite channel is attenuated at each extreme, Centre is unchanged, mono content is unchanged, and the selection persists after restart. The 10-band fallback must show the balance control disabled." },
    @{ Id="MUSIC-03"; Area="Sleep timer"; Prompt="Set the 15, 30, 60 and 90 minute sleep timer where available; use a short test interval if offered. Confirm playback stops at expiry and Off cancels the timer." },
    @{ Id="MUSIC-04"; Area="Sub-bass"; Prompt="Play a known local audio file and move Sub-Bass Boost from 0 to 6 and 12 dB; verify the 60 Hz EQ band changes without clipping, then restore 0 dB." },
    @{ Id="MUSIC-05"; Area="Pitch preservation"; Prompt="Toggle Preserve Pitch, restart the app, and test 0.5x, 1x and 2x playback on a voice/music file. Confirm pitch behavior and setting persistence." },
    @{ Id="IPTV-M3U-01"; Area="M3U import and channel metadata"; Prompt="Import local and hosted M3U playlists. Verify EXTINF names, group-title, tvg-id, tvg-logo and relative URLs; confirm each imported channel list is saved under Playlists > Video with a unique name. Use IPTV channel search to filter the shared queue, multi-select channels and Export selected to M3U/M3U8, then double-click a channel to play it. Confirm the XMLTV guide is a separate card." },
    @{ Id="IPTV-01"; Area="IPTV/HLS audio and alternate tracks"; Prompt="Play your provider HLS/M3U channel; confirm audible audio and video, then switch every listed alternate audio rendition. Do not include signed stream URLs in notes." },
    @{ Id="IPTV-02"; Area="IPTV reconnect and stop behavior"; Prompt="Interrupt the network during a live HLS stream, restore it during the retry window, then repeat and press Stop during a retry delay. Verify recovery works and Stop suppresses late retries/errors." },
    @{ Id="CC-01"; Area="Online captions and offline subtitles"; Prompt="Play YouTube with captions and IPTV with embedded subtitle tracks. Verify the single streaming CC control toggles those captions, while local SRT/VTT subtitle loading remains a separate action." },
    @{ Id="EPG-01"; Area="XMLTV / EPG"; Prompt="Import your provider XMLTV feed; verify tvg-id channel matching, current/upcoming programme titles, double-click-to-channel behavior and programme times in the Windows local timezone." },
    @{ Id="YT-01"; Area="YouTube DASH, quality and captions"; Prompt="Use Import YouTube playlist on a public unrestricted playlist, review the shared queue, then navigate to Playlists > Video and confirm a profile-scoped saved playlist exists with the same entries. Import the same playlist again and confirm a duplicate name is preserved as a separate entry set rather than overwritten. Test Play video, all quality caps, separate DASH A/V sync and English/Hindi caption timing. Do not record signed URLs." },
    @{ Id="LYRICS-01"; Area="Lyrics and LRCLIB"; Prompt="Test same-name LRC, manual LRC/SRT/VTT/TXT loading and online LRCLIB search. During playback, verify the current cue is visually prominent and the next cue is secondary; also test plain-text fallback, no-result/instrumental and rate-limit states." },
    @{ Id="VIDEO-01"; Area="Video UI and local playback"; Prompt="Play local 4:3 and 16:9 videos; verify video output, seek, volume, audio/video/subtitle track selectors, persistent playback bar and navigation between pages." },
    @{ Id="PLAYER-01"; Area="Fullscreen and mini-player"; Prompt="Enter fullscreen; leave the pointer idle for five seconds; verify controls/cursor hide and reappear on movement. Test Esc, open/resize/close Mini Player and verify playback continues. Open Mini Player > More and test Favourite persistence, Shuffle, Repeat, Equalizer, Show queue and Always on top toggle, close/reopen Mini Player and restart the app to confirm the choice persists. Treat this as a floating always-on-top mini-window, not OS-integrated Windows PiP." },
    @{ Id="PLAYER-02"; Area="Player gestures and shortcuts"; Prompt="On the video surface, swipe horizontally to seek, swipe vertically on left for brightness and right for volume, use mouse wheel for volume, double-click for fullscreen, and test Ctrl+Up/Down, M, E and G outside text fields." },
    @{ Id="PLAYER-03"; Area="Main and mini-player transport"; Prompt="Use main and mini-player Previous/Next, -10s/+10s, Play/Pause and volume controls; move either volume slider and verify the other follows, then close and reopen the mini-player." },
    @{ Id="VIDEO-EDGE-01"; Area="Independent 4-side video stretch"; Prompt="Play a local video, open 4-Side Stretch, change Top/Bottom/Left/Right separately in 0.1% steps, include positive and negative values, and confirm the child video remains clipped within its viewport. Restart and confirm all four values and zoom persist; Reset 100% must restore all edges and zoom." },
    @{ Id="VIDEO-FIT-01"; Area="Fit Fill Stretch display modes"; Prompt="Play a 4:3 and a 16:9 local video. Select Fit, Fill and Stretch separately; resize the main window, enter/exit fullscreen and reopen the player. Verify Fit preserves source/custom aspect, Fill crops to the current viewport ratio, Stretch forces the viewport ratio without crop, and the selected mode persists after restart. In Fit, verify Aspect and Crop selectors still apply." },
    @{ Id="HEVC-01"; Area="H.264 and HEVC decoder modes"; Prompt="Set H.264 and H.265 independently to Automatic, then set either to Software only and restart. Play known-good H.264, HEVC Main 8-bit and Main10 10-bit files; record actual decoder path, GPU, driver, bit depth and chroma format. GT 710 Kepler should use software for HEVC." },
    @{ Id="AUDIO-02"; Area="Bluetooth / USB audio"; Prompt="Switch from Windows default to a Bluetooth headset and a USB audio device; confirm audible output, disconnect/reconnect, refresh/select devices and return to System default." },
    @{ Id="PROFILE-01"; Area="Profile backup and isolation"; Prompt="Create and edit profiles, set an avatar and bio, record several audio plays, set custom covers on an Audio and Video playlist, export a profile, import it under a new name and verify Most Played counts, resume state, folder/playlist isolation and restored custom covers." },
    @{ Id="PRIVACY-01"; Area="Privacy and storage"; Prompt="Turn Remember recent media off and play a track; confirm it is not added to Recent History. Turn it on, play again, then Clear history/play counts/favourites and verify Library records and original media are untouched." },
    @{ Id="SETTINGS-UI-04"; Area="Appearance and Aurora"; Prompt="Set primary/companion accent colours, primary/surface background colours and wallpaper; restart and confirm persistence. Test the Home Aurora backdrop in Full/Subtle/Off, scrolling/resizing and Reset background; check text contrast." },
    @{ Id="PROFILE-UI-03"; Area="Profile manager dialogs"; Prompt="Open Profiles, inspect avatar rows and selection, switch/create/edit/delete a test profile, and check the manager/editor dialogs at 100–150% display scaling. Do not delete Default." },
    @{ Id="DIAG-01"; Area="Playback diagnostics"; Prompt="Open Settings → playback diagnostics log. Confirm warnings are readable and URL query values, user-info, Bearer credentials and common tokens/secrets are redacted before sharing." },
    @{ Id="WIN11-01"; Area="Clean Windows 11 installation"; Prompt="On a clean Windows 11 x64 account/machine without developer SDKs, install the package, launch from Start, play a local file, close and relaunch, then uninstall cleanly." },
    @{ Id="PACKAGE-01"; Area="Portable package"; Prompt="Extract the portable ZIP into a non-admin writable folder, launch Infinity Player and play a local sample. Confirm prerequisites are handled and the package works without a developer SDK." },
    @{ Id="SIGN-01"; Area="Authenticode signing"; Prompt="Check Get-AuthenticodeSignature for the installed InfinityPlayer.exe and the final installer. Record whether both are signed with a trusted certificate and show Status=Valid; skip only while signing is intentionally disabled." }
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
    if ($status -eq "passed" -and $check.Id -eq "SIGN-01") {
        if (-not $playerExists -or -not $installerExists) {
            $status = "failed"
            $note = "SIGN-01 Pass requires both -PlayerPath and -InstallerPath to reference existing files."
        } elseif ($playerSignatureStatus -ne "Valid" -or $installerSignatureStatus -ne "Valid") {
            $status = "failed"
            $note = "Authenticode status is not Valid: player=$playerSignatureStatus; installer=$installerSignatureStatus."
        }
    }
    if ($status -eq "failed" -and [string]::IsNullOrWhiteSpace($note)) {
        $note = Read-Host "Short failure note (do not include passwords, tokens or signed URLs)"
    } elseif ($status -eq "passed" -and $check.Id -eq "HEVC-01") {
        $note = Read-Host "Record GPU, driver, codec profile/bit depth and actual VLC decoder path (no URLs or secrets)"
    }
    if (-not [string]::IsNullOrWhiteSpace($note)) {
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
$installerReportPath = $null
if ($installerExists) {
    $installerReportPath = $InstallerPath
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
        fileVersion = $playerFileVersion
        sha256 = $playerSha256
        signatureStatus = $playerSignatureStatus
        signerSubject = $playerSignerSubject
    }
    installer = [pscustomobject]@{
        path = $installerReportPath
        exists = $installerExists
        fileVersion = $installerFileVersion
        sha256 = $installerSha256
        signatureStatus = $installerSignatureStatus
        signerSubject = $installerSignerSubject
    }
    gpus = $gpus
    audioEndpoints = $audioEndpoints
    bluetoothDevices = $bluetoothDevices
    summary = [pscustomobject]@{
        overall = $overall
        total = $results.Count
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
