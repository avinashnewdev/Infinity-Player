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
  @{ Name="Home mood shortcuts apply built-in EQ presets"; Pattern='(?s)homeMoods.*applyMusicPreset\(mood\.second\)'; Text=$main },
  @{ Name="Daily Mix is audio-only and randomized"; Pattern='(?s)playDailyMix.*audioExtensions.*QRandomGenerator.*playPlaylistRow\(0\)'; Text=$main },
  @{ Name="Home Continue tile reads persisted playback state"; Pattern='(?s)Continue Listening.*resume/positionMs'; Text=$main },
  @{ Name="Home local artwork uses bounded image reads"; Pattern='(?s)localMediaArtworkIcon.*8 \* 1024 \* 1024.*QImageReader.*20000000'; Text=$main },
  @{ Name="Home artwork decoding count is capped per refresh"; Pattern='homeArtworkCount<8'; Text=$main },
  @{ Name="Home recent media thumbnails use sidecar artwork"; Pattern='(?s)homeAdded.*localMediaArtworkIcon.*homeRecent.*localMediaArtworkIcon'; Text=$main },
  @{ Name="Resume position is saved with throttling"; Pattern='(?s)savePlaybackResume.*8000.*resume/durationMs'; Text=$main },
  @{ Name="Resume seek waits for known duration"; Pattern='(?s)refreshPlaybackUi.*m_pendingResumeSeek.*m_media->seek'; Text=$main },
  @{ Name="Resume button reopens the last media"; Pattern='(?s)continueLastPlayback.*openFile\(location\)'; Text=$main },
  @{ Name="Continue preserves the selected saved position"; Pattern='(?s)m_pendingResumeSeek.*p==m_pendingResumeLocation.*savePlaybackResume\(true\)'; Text=$main },
  @{ Name="HLS reconnect is capped at three backoff attempts"; Pattern='(?s)scheduleNetworkReconnect.*m_reconnectAttempts>=3.*1<<m_reconnectAttempts'; Text=$main },
  @{ Name="Reconnect retries the same HLS location"; Pattern='(?s)m_reconnectTimer.*endsWith\(QStringLiteral\("\.m3u8"\)\).*m_media->open\(location\)'; Text=$main },
  @{ Name="Manual Stop cancels HLS reconnect"; Pattern='(?s)barStop.*m_reconnectTimer->stop\(\).*m_media->stop\(\)'; Text=$main },
  @{ Name="Manual Stop suppresses delayed reconnect errors"; Pattern='barStop.*m_reconnectSuppressed=true'; Text=$main },
  @{ Name="Opening new media re-enables reconnect"; Pattern='(?s)openFile.*m_reconnectSuppressed=false.*m_reconnectAttempts=0'; Text=$main },
  @{ Name="Failed HLS open does not retry the previous URL"; Pattern='(?s)previousLocation.*m_currentMediaLocation=p.*m_media->open.*m_currentMediaLocation=previousLocation'; Text=$main },
  @{ Name="Failed initial HLS open shows a clear error"; Pattern='IPTV playback.*HLS stream could not be opened'; Text=$main },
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
  @{ Name="Dedicated Playlists navigation and page mapping"; Pattern='(?s)savedPlaylistsPage.*navigation->addItem\(tr\("Playlists"\)\).*pageMap\[\]=\{1,2,3,4,5,0,6,7,8,9,10,11,12,13\}'; Text=$main },
  @{ Name="Dedicated Playlists page supports queue actions"; Pattern='(?s)Saved Playlists.*Load.*Save current queue.*Rename.*Delete'; Text=$main },
  @{ Name="Dedicated Playlists page filters by type and name"; Pattern='(?s)savedPlaylistType.*savedPlaylistSearch.*savedPlaylistNames'; Text=$main },
  @{ Name="Dedicated Playlists navigation and page mapping"; Pattern='(?s)savedPlaylistsPage.*navigation->addItem\(tr\("Playlists"\)\).*pageMap\[\]=\{1,2,3,4,5,0,6,7,8,9,10,11,12,13\}'; Text=$main },
  @{ Name="Dedicated Playlists page supports queue actions"; Pattern='(?s)Saved Playlists.*Load.*Save current queue.*Rename.*Delete'; Text=$main },
  @{ Name="Dedicated Playlists page filters by type and name"; Pattern='(?s)savedPlaylistType.*savedPlaylistSearch.*savedPlaylistNames'; Text=$main },
  @{ Name="Profile-scoped audio/video playlist persistence"; Pattern='(?s)savedPlaylistNames.*saveNamedPlaylist.*deleteNamedPlaylist'; Text=(Get-Content (Join-Path $SourceRoot "src/LibraryStore.cpp") -Raw) },
  @{ Name="Custom equalizer presets persist across launches"; Pattern='(?s)audio/customEqPresets.*QJsonDocument\(customPresets\)'; Text=$main },
  @{ Name="Custom equalizer presets can be saved and deleted"; Pattern='Save preset.*Delete preset'; Text=$main },
  @{ Name="Custom equalizer preset count is bounded"; Pattern='customPresets\.size\(\)>=32'; Text=$main },
  @{ Name="Equalizer preamp uses libVLC and persists"; Pattern='setEqualizerPreamp.*audio/eqPreamp'; Text=$main },
  @{ Name="Equalizer preamp restores at startup"; Pattern='setEqualizerPreamp\(static_cast<float>\(saved\.value\(QStringLiteral\("audio/eqPreamp"\)'; Text=$main },
  @{ Name="Built-in equalizer presets reset preamp"; Pattern='(?s)setEqualizerPreamp\(0\.0f\).*audio/eqPreamp.*setEqualizerBand'; Text=$main },
  @{ Name="libVLC equalizer preamp API is used"; Pattern='libvlc_audio_equalizer_set_preamp'; Text=$media },
  @{ Name="Custom EQ presets retain preamp and bands"; Pattern='(?s)audio/customEqPresets.*preamp.*bands'; Text=$main },
  @{ Name="Persistent playlist shuffle preference"; Pattern='playlist/shuffle'; Text=$main },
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
