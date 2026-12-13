param(
  [Parameter(Mandatory=$true)][string]$SourceRoot
)
$ErrorActionPreference = "Stop"
$main = Get-Content (Join-Path $SourceRoot "src/MainWindow.cpp") -Raw
$header = Get-Content (Join-Path $SourceRoot "src/MainWindow.h") -Raw
$media = Get-Content (Join-Path $SourceRoot "src/MediaController.cpp") -Raw
$matcher = Get-Content (Join-Path $SourceRoot "src/EpgChannelMatcher.cpp") -Raw
$store = Get-Content (Join-Path $SourceRoot "src/LibraryStore.cpp") -Raw
$cmake = Get-Content (Join-Path $SourceRoot "CMakeLists.txt") -Raw
$checks = @(
  @{ Name="LibraryStore regression test registered with CTest"; Pattern="add_test\(NAME LibraryStoreTests"; Text=$cmake },
  @{ Name="Qt Network component linked by CMake"; Pattern="Qt6::Network"; Text=$cmake },
  @{ Name="QNetworkAccessManager implementation include"; Pattern="#include\s+<QNetworkAccessManager>"; Text=$main },
  @{ Name="QNetworkRequest implementation include"; Pattern="#include\s+<QNetworkRequest>"; Text=$main },
  @{ Name="QNetworkReply implementation include"; Pattern="#include\s+<QNetworkReply>"; Text=$main },
  @{ Name="M3U tvg-id parser"; Pattern='tvg-id='; Text=$main },
  @{ Name="Profile playlist tvg-id persistence"; Pattern='tvgId'; Text=$main },
  @{ Name="XMLTV to M3U channel mapping"; Pattern='matchXmltvChannels'; Text=$main },
  @{ Name="EPG matcher regression test registered with CTest"; Pattern='add_test\(NAME EpgChannelMatcherTests'; Text=$cmake },
  @{ Name="XMLTV normalized channel-name fallback"; Pattern='(?s)normalizeChannelName.*playlistPathByName'; Text=$matcher },
  @{ Name="Ambiguous duplicate channel names are not auto-matched"; Pattern='ambiguousPlaylistNames'; Text=$matcher },
  @{ Name="EPG programme launches matched channel"; Pattern='itemDoubleClicked.*openFile'; Text=$main },
  @{ Name="YouTube DASH separate audio/video selection"; Pattern='bestvideo.*bestaudio'; Text=$main },
  @{ Name="libVLC external audio slave"; Pattern=':input-slave='; Text=$media },
  @{ Name="LRC sidecar loading"; Pattern='\.lrc'; Text=$main },
  @{ Name="Synchronized lyric timeline"; Pattern='refreshSynchronizedLyrics'; Text=$main },
  @{ Name="Local album artwork candidates"; Pattern='cover\.jpg'; Text=$main },
  @{ Name="Dedicated Recently Played page"; Pattern='makeMediaListPage\(tr\("Recently Played"\)'; Text=$main },
  @{ Name="Dedicated Favourites page"; Pattern='makeMediaListPage\(tr\("Favourites"\)'; Text=$main },
  @{ Name="Library list favourite action"; Pattern='Add / remove Favourite'; Text=$main },
  @{ Name="Library list remove action"; Pattern='removeSelected.*removeFromHistory.*removeFavourite'; Text=$main },
  @{ Name="Playback counts persist per item"; Pattern='(?s)recordPlayback.*playCount'; Text=$store },
  @{ Name="Playback positions persist for resume"; Pattern='(?s)savePlaybackProgress.*positionMs.*durationMs'; Text=$store },
  @{ Name="Daily Mix uses real audio play history"; Pattern='dailyMixItems.*mostPlayedItems\(limit, true\)'; Text=$store },
  @{ Name="Home renders Daily Mix, Continue Listening and Most Played"; Pattern='(?s)Daily Mix.*Continue Listening.*Most Played'; Text=$main },
  @{ Name="Home checkpoints playback every five seconds"; Pattern='now-m_lastPlaybackCheckpointAt>=5000.*savePlaybackProgress'; Text=$main },
  @{ Name="Playback counts persist per item"; Pattern='(?s)recordPlayback.*playCount'; Text=$store },
  @{ Name="Playback positions persist for resume"; Pattern='(?s)savePlaybackProgress.*positionMs.*durationMs'; Text=$store },
  @{ Name="Daily Mix uses real audio play history"; Pattern='dailyMixItems.*mostPlayedItems\(limit, true\)'; Text=$store },
  @{ Name="Home renders Daily Mix, Continue Listening and Most Played"; Pattern='Daily Mix.*Continue Listening.*Most Played'; Text=$main },
  @{ Name="Home checkpoints playback every five seconds"; Pattern='now-m_lastPlaybackCheckpointAt>=5000.*savePlaybackProgress'; Text=$main },
  @{ Name="History and Favourites navigation entries"; Pattern='navigation->addItem\(tr\("History"\)\).*navigation->addItem\(tr\("Favourites"\)\)'; Text=$main },
  @{ Name="Video zoom uses 0.1x steps"; Pattern='setSingleStep\(10\)'; Text=$main },
  @{ Name="Video zoom preference persistence"; Pattern='video/zoom'; Text=$main },
  @{ Name="Aspect ratio preference persistence"; Pattern='video/aspectRatio'; Text=$main },
  @{ Name="Crop geometry preference persistence"; Pattern='video/cropGeometry'; Text=$main },
  @{ Name="Folder indexing uses background worker"; Pattern='(?s)QFutureWatcher.*QtConcurrent::run.*cancelled'; Text=$main },
  @{ Name="Folder indexing supports cancellation"; Pattern='QProgressDialog.*canceled.*cancelled.store\(true\)'; Text=$main },
  @{ Name="Profile selector"; Pattern='profileBox->addItems\(m_library\.profiles\(\)\)'; Text=$main },
  @{ Name="Create profile action"; Pattern='setActiveProfile\(name\)'; Text=$main },
  @{ Name="Delete profile action"; Pattern='removeProfile\(name\)'; Text=$main },
  @{ Name="Profile backup export implementation"; Pattern='exportActiveProfileBackup'; Text=$store },
  @{ Name="Profile-scoped saved playlist persistence"; Pattern='(?s)saveNamedPlaylist.*writeSavedPlaylists'; Text=$store },
  @{ Name="Saved playlist rename and delete"; Pattern='(?s)renameNamedPlaylist.*deleteNamedPlaylist'; Text=$store },
  @{ Name="Saved playlist UI queue save/load"; Pattern='(?s)saveQueueAsNamedPlaylist.*loadNamedPlaylist'; Text=$main },
  @{ Name="Home shows profile saved playlists"; Pattern='homeSavedPlaylists.*savedPlaylistNames'; Text=$main },
  @{ Name="Saved playlists included in profile backups"; Pattern='(?s)savedPlaylists.*saved-playlists\.json'; Text=$store },
  @{ Name="Profile backup import implementation"; Pattern='importProfileBackup'; Text=$store },
  @{ Name="Profile backup validates schema and size"; Pattern='(?s)InfinityPlayerProfileBackup.*20 \* 1024 \* 1024'; Text=$store },
  @{ Name="Profile backup stages files before import"; Pattern='(?s)\.import-.*QSaveFile.*profilesDirectory\.rename'; Text=$store },
  @{ Name="Profile backup includes avatar image data"; Pattern='avatarPngBase64'; Text=$store },
  @{ Name="Profile backup validates image dimensions and format"; Pattern='(?s)QImageReader.*512.*setDecideFormatFromContent'; Text=$store },
  @{ Name="Profile backup writes avatar inside imported profile"; Pattern='avatar\.png'; Text=$store },
  @{ Name="Profile backup UI actions"; Pattern='Export profile.*Import profile'; Text=$main },
  @{ Name="Editable IPTV channel metadata"; Pattern='Edit channel metadata'; Text=$main },
  @{ Name="Playlist tvg-id editor"; Pattern='TVG ID \(XMLTV match\)'; Text=$main },
  @{ Name="Playlist metadata persistence"; Pattern='m_playlistTvgIds\[row\]=tvgId->text\(\)\.trimmed\(\).*savePlaylist\(\)'; Text=$main },
  @{ Name="Named audio/video playlist save and CRUD UI"; Pattern='(?s)saveQueueAsNamedPlaylist.*loadNamedPlaylist.*renameNamedPlaylist.*deleteNamedPlaylist'; Text=$main },
  @{ Name="Saved playlists quick access on Home"; Pattern='Saved Playlists.*homeSavedPlaylists.*loadNamedPlaylist'; Text=$main },
  @{ Name="Profile-scoped audio/video playlist persistence"; Pattern='savedPlaylistNames.*saveNamedPlaylist.*deleteNamedPlaylist'; Text=(Get-Content (Join-Path $SourceRoot "src/LibraryStore.cpp") -Raw) },
  @{ Name="Custom equalizer presets persist across launches"; Pattern='(?s)audio/customEqPresets.*QJsonDocument\(customPresets\)'; Text=$main },
  @{ Name="Custom equalizer presets can be saved and deleted"; Pattern='Save preset.*Delete preset'; Text=$main },
  @{ Name="Custom equalizer preset count is bounded"; Pattern='customPresets\.size\(\)>=32'; Text=$main },
  @{ Name="Equalizer preamp uses libVLC and persists"; Pattern='setEqualizerPreamp.*audio/eqPreamp'; Text=$main },
  @{ Name="Equalizer preamp restores at startup"; Pattern='setEqualizerPreamp\(static_cast<float>\(saved\.value\(QStringLiteral\("audio/eqPreamp"\)'; Text=$main },
  @{ Name="Built-in equalizer presets reset preamp"; Pattern='setEqualizerPreamp\(0\.0f\).*audio/eqPreamp.*setEqualizerBand'; Text=$main },
  @{ Name="libVLC equalizer preamp API is used"; Pattern='libvlc_audio_equalizer_set_preamp'; Text=$media },
  @{ Name="Custom EQ presets retain preamp and bands"; Pattern='(?s)audio/customEqPresets.*preamp.*bands'; Text=$main },
  @{ Name="Persistent playlist shuffle preference"; Pattern='playlist/shuffle'; Text=$main },
  @{ Name="Shuffle avoids repeats until a cycle ends"; Pattern='(?s)m_shufflePlayedRows.*Playback finished'; Text=$main },
  @{ Name="Shuffle repeats only when repeat playlist is enabled"; Pattern='(?s)m_repeatPlaylist.*m_shufflePlayedRows'; Text=$main },
  @{ Name="Randomized next-item selection"; Pattern='QRandomGenerator::global\(\)->bounded'; Text=$main },
  @{ Name="Shuffle advances to a different queue item"; Pattern='m_shufflePlaylist&&m_playlistPaths.size\(\)>1'; Text=$main }
)
$failed = @()
foreach ($check in $checks) {
  if ($check.Text -notmatch $check.Pattern) { $failed += $check.Name; Write-Error "Missing feature contract: $($check.Name)" }
  else { Write-Host "PASS: $($check.Name)" }
}
if ($failed.Count -gt 0) { throw "$($failed.Count) native feature contract checks failed." }
Write-Host "All native feature contract checks passed."
