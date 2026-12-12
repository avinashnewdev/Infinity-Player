param(
  [Parameter(Mandatory=$true)][string]$SourceRoot
)
$ErrorActionPreference = "Stop"
$main = Get-Content (Join-Path $SourceRoot "src/MainWindow.cpp") -Raw
$header = Get-Content (Join-Path $SourceRoot "src/MainWindow.h") -Raw
$media = Get-Content (Join-Path $SourceRoot "src/MediaController.cpp") -Raw
$checks = @(
  @{ Name="M3U tvg-id parser"; Pattern='tvg-id='; Text=$main },
  @{ Name="Profile playlist tvg-id persistence"; Pattern='tvgId'; Text=$main },
  @{ Name="XMLTV to M3U channel mapping"; Pattern='playlistPathByTvgId'; Text=$main },
  @{ Name="EPG programme launches matched channel"; Pattern='itemDoubleClicked.*openFile'; Text=$main },
  @{ Name="YouTube DASH separate audio/video selection"; Pattern='bestvideo.*bestaudio'; Text=$main },
  @{ Name="libVLC external audio slave"; Pattern=':input-slave='; Text=$media },
  @{ Name="LRC sidecar loading"; Pattern='\.lrc'; Text=$main },
  @{ Name="Synchronized lyric timeline"; Pattern='refreshSynchronizedLyrics'; Text=$main },
  @{ Name="Local album artwork candidates"; Pattern='cover\.jpg'; Text=$main }
)
$failed = @()
foreach ($check in $checks) {
  if ($check.Text -notmatch $check.Pattern) { $failed += $check.Name; Write-Error "Missing feature contract: $($check.Name)" }
  else { Write-Host "PASS: $($check.Name)" }
}
if ($failed.Count -gt 0) { throw "$($failed.Count) native feature contract checks failed." }
Write-Host "All native feature contract checks passed."
