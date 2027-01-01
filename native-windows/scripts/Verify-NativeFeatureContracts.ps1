param(
  [Parameter(Mandatory=$true)][string]$SourceRoot
)
$ErrorActionPreference = "Stop"
$main = Get-Content (Join-Path $SourceRoot "src/MainWindow.cpp") -Raw
$header = Get-Content (Join-Path $SourceRoot "src/MainWindow.h") -Raw
$media = Get-Content (Join-Path $SourceRoot "src/MediaController.cpp") -Raw
$dsp = Get-Content (Join-Path $SourceRoot "src/AudioDspProcessor.h") -Raw
$audioOutput = Get-Content (Join-Path $SourceRoot "src/NativeAudioOutput.cpp") -Raw
$audioOutputHeader = Get-Content (Join-Path $SourceRoot "src/NativeAudioOutput.h") -Raw
$ringBuffer = Get-Content (Join-Path $SourceRoot "src/AudioPcmRingBuffer.h") -Raw
$audioDspTests = Get-Content (Join-Path $SourceRoot "tests/AudioDspProcessorTests.cpp") -Raw
$audioRingTests = Get-Content (Join-Path $SourceRoot "tests/AudioPcmRingBufferTests.cpp") -Raw
$videoTransform = Get-Content (Join-Path $SourceRoot "src/VideoViewportTransform.h") -Raw
$videoTransformTests = Get-Content (Join-Path $SourceRoot "tests/VideoViewportTransformTests.cpp") -Raw
$redactor = Get-Content (Join-Path $SourceRoot "src/DiagnosticRedactor.cpp") -Raw
$redactorTests = Get-Content (Join-Path $SourceRoot "tests/DiagnosticRedactorTests.cpp") -Raw
$matcher = Get-Content (Join-Path $SourceRoot "src/EpgChannelMatcher.cpp") -Raw
$store = Get-Content (Join-Path $SourceRoot "src/LibraryStore.cpp") -Raw
$assets = Get-Content (Join-Path $SourceRoot "src/ProfileAssetStore.cpp") -Raw
$profileState = Get-Content (Join-Path $SourceRoot "src/ProfileStateStore.cpp") -Raw
$query = Get-Content (Join-Path $SourceRoot "src/MediaLibraryQuery.cpp") -Raw
$tagReader = Get-Content (Join-Path $SourceRoot "src/MediaTagReader.cpp") -Raw
$onlineLyrics = Get-Content (Join-Path $SourceRoot "src/OnlineLyricsClient.cpp") -Raw
$onlineLyricsTests = Get-Content (Join-Path $SourceRoot "tests/OnlineLyricsClientTests.cpp") -Raw
$mediaTagTests = Get-Content (Join-Path $SourceRoot "tests/MediaTagReaderTests.cpp") -Raw
$xmltvTime = Get-Content (Join-Path $SourceRoot "src/XmltvTimeParser.cpp") -Raw
$xmltvFeed = Get-Content (Join-Path $SourceRoot "src/XmltvFeedParser.cpp") -Raw
$xmltvFeedTests = Get-Content (Join-Path $SourceRoot "tests/XmltvFeedParserTests.cpp") -Raw
$cmake = Get-Content (Join-Path $SourceRoot "CMakeLists.txt") -Raw
$installer = Get-Content (Join-Path $SourceRoot "installer/InfinityPlayer.iss") -Raw
$resolvedSourceRoot = (Resolve-Path -LiteralPath $SourceRoot).Path
$repoRoot = Split-Path -Parent $resolvedSourceRoot
$vlcImportAudit = Get-Content (Join-Path $SourceRoot "scripts/Audit-VlcPluginImports.ps1") -Raw
$workflow = Get-Content (Join-Path $repoRoot ".github/workflows/native-windows.yml") -Raw
$windows11Acceptance = Get-Content (Join-Path $SourceRoot "scripts/Invoke-Windows11Acceptance.ps1") -Raw
$checks = @(
  @{ Name="Software-only decode is passed to each new VLC media with avcodec-hw=none"; Pattern='(?s)if\(!m_hardwareDecodingEnabled\).*libvlc_media_add_option\(media,":avcodec-hw=none"\)'; Text=$media },
  @{ Name="LibVLC instance starts with the exact supported startup options and matching argument count"; Pattern='(?s)const char \* const args\[\]=\{"--no-video-title-show","--quiet","--reset-plugins-cache"\};\s*m_instance=libvlc_new\(3,args\)'; Text=$media },
  @{ Name="Decoder setting tells user restart is needed for LibVLC instance policy"; Pattern='(?s)Restart Infinity Player after changing these preferences.*shared libVLC instance policy'; Text=$main },
  @{ Name="Settings has separate General and Video Decoder tabs"; Pattern='(?s)settingsTabs.*addTab\(generalSettingsPage,tr\("General"\)\).*addTab\(decoderSettingsPage,tr\("Video Decoder"\)\)'; Text=$main },
  @{ Name="Settings mirrors original General, Music and Profile tabs and retains Video Decoder"; Pattern='(?s)addTab\(generalSettingsPage,tr\("General"\)\).*addTab\(decoderSettingsPage,tr\("Video Decoder"\)\).*insertTab\(1,musicSettingsPage.*insertTab\(2,profileSettingsPage'; Text=$main },
  @{ Name="All native settings sections use dedicated vertical scroll containers"; Pattern='(?s)wrapSettingsPage\(generalSettingsPage.*settingsGeneralScroll.*wrapSettingsPage\(musicSettingsPage.*settingsMusicScroll.*wrapSettingsPage\(profileSettingsPage.*settingsProfileScroll.*wrapSettingsPage\(decoderSettingsPage.*settingsDecoderScroll'; Text=$main },
  @{ Name="IPTV and Online Video action rows reflow vertically on compact windows"; Pattern='(?s)iptvActionLayout.*onlineActionLayout.*findChildren<QBoxLayout.*iptvActionLayout.*contentWidth<1080.*QBoxLayout::TopToBottom.*findChildren<QBoxLayout.*onlineActionLayout.*contentWidth<1080.*QBoxLayout::TopToBottom'; Text=$main },
  @{ Name="Home feature cards and media artwork grids reflow on window resize"; Pattern='(?s)homeFeatureLayout.*compact.*QBoxLayout::TopToBottom.*mediaFilterLayout.*audioLibraryResults.*videoLibraryResults.*setGridSize'; Text=$main },
  @{ Name="IPTV channel browser filters the shared queue and opens the selected channel"; Pattern='(?s)iptvChannelProxy.*QSortFilterProxyModel.*setSourceModel\(m_playlist->model\(\)\).*iptvChannelBrowser.*mapToSource.*playPlaylistRow'; Text=$main },
  @{ Name="IPTV playlist model is initialized before proxy construction"; Pattern='(?s)m_playlist=new QListWidget\(this\).*iptvChannelProxy=new QSortFilterProxyModel.*setSourceModel\(m_playlist->model\(\)\)'; Text=$main },
  @{ Name="IPTV channel browser exports selected visible channels as an M3U playlist"; Pattern='(?s)Export selected.*setSelectionMode\(QAbstractItemView::ExtendedSelection\).*selectionModel\(\)->selectedRows\(\).*QSaveFile.*#EXTM3U.*mapToSource.*tvg-id.*stream\.flush\(\).*QTextStream::Ok.*file\.commit\(\)'; Text=$main },
  @{ Name="IPTV page exposes a separate XMLTV guide card and URL refresh"; Pattern='(?s)epgImportCard.*XMLTV feed URL.*Import / Refresh URL.*importXmltvEpgUrl'; Text=$main },
  @{ Name="Online Video imports YouTube playlists into the shared queue and profile-scoped saved video playlists"; Pattern='(?s)Import YouTube playlist.*resolveYouTubePlaylist.*m_library\.saveNamedPlaylist\(savedPlaylistName,true,savedEntries\)'; Text=$main },
  @{ Name="Synchronized lyrics visually distinguish the active cue from the next cue"; Pattern='(?s)activeLine.*nextLine.*font-size:19px.*font-size:14px'; Text=$main },
  @{ Name="Qt and VLC plugin directories stay separate"; Pattern='(?s)QT_PLUGIN_PATH.*plugins.*VLC_PLUGIN_PATH.*vlc-plugins'; Text=$workflow },
  @{ Name="VLC plugin audit scans the isolated VLC plugin directory"; Pattern='Join-Path \$runtimeRoot "vlc-plugins"'; Text=$vlcImportAudit },
  @{ Name="VLC plugin staging manifest records the real app-local vlc-plugins path"; Pattern='path = "vlc-plugins/" \+ \$entry'; Text=(Get-Content (Join-Path $SourceRoot "scripts/Stage-VlcPluginAllowlist.ps1") -Raw) },
  @{ Name="Installer and portable packages require Qt, Multimedia and VLC plugin folders"; Pattern='(?s)"plugins","plugins/multimedia","vlc-plugins".*"plugins","plugins/multimedia","vlc-plugins"'; Text=$workflow },
  @{ Name="Music Settings navigation opens the matching Settings tab and preserves shifted page routing"; Pattern='(?s)pageMap\[\].*10,10,11,12.*settingsTabs->setCurrentIndex\(row==11\?1:0\)'; Text=$main },
  @{ Name="Custom accent picker validates, persists and applies the selected colour"; Pattern='(?s)QColorDialog::getColor.*appearance/customAccent.*applyNativeTheme\(\)'; Text=$main },
  @{ Name="Profile and folder Settings tab opens existing manager and safe folder workflows"; Pattern='(?s)Manage profiles & backups.*Manage Library folders.*Add folder & scan.*newProfile->click.*manageLibraryFolders.*addFolderToLibrary'; Text=$main },
  @{ Name="Home greeting follows the original local-time morning/afternoon/evening states"; Pattern='(?s)homeTitle->setText\(hour<12\?tr\("Good morning"\):hour<17\?tr\("Good afternoon"\):tr\("Good evening"\)\)'; Text=$main },
  @{ Name="Native app starts on Home like the original player"; Pattern='navigation->setCurrentRow\(0\)'; Text=$main },
  @{ Name="Custom background colour and bounded wallpaper options are saved and applied"; Pattern='(?s)QColorDialog::getColor.*appearance/customBackground.*QFileDialog::getOpenFileName.*20\*1024\*1024.*20000000.*appearance/backgroundImage.*border-image:url'; Text=$main },
  @{ Name="H.264 AVC decoder preference is persisted independently"; Pattern='(?s)video/h264DecodeMode.*H\.264 / AVC.*h264Mode'; Text=$main },
  @{ Name="H.265 HEVC decoder preference is persisted independently"; Pattern='(?s)video/hevcDecodeMode.*H\.265 / HEVC.*hevcMode'; Text=$main },
  @{ Name="Software-only request from either codec applies safe shared software decoding"; Pattern='(?s)h264==QStringLiteral\("software"\)\|\|hevc==QStringLiteral\("software"\).*setHardwareDecodingEnabled\(!softwareOnly\)'; Text=$main },
  @{ Name="Decoder settings explain codec source and shared libVLC hardware policy"; Pattern='(?s)codec is built into the video file or stream.*do not convert H\.264.*GT 710.*one shared hardware-decoding switch'; Text=$main },
  @{ Name="Windows 11 acceptance script inventories OS, GPU, audio endpoints and Bluetooth devices"; Pattern='(?s)Get-CimInstance Win32_OperatingSystem.*Win32_VideoController.*AudioEndpoint.*Bluetooth'; Text=$windows11Acceptance },
  @{ Name="Windows 11 acceptance script covers IPTV, EPG, YouTube, Bluetooth/USB, HEVC and profile backup"; Pattern='(?s)IPTV-01.*EPG-01.*YT-01.*HEVC-01.*AUDIO-02.*PROFILE-01'; Text=$windows11Acceptance },
  @{ Name="SIGN-01 cannot pass unless player and installer signatures are Valid"; Pattern='(?s)(?=.*SIGN-01)(?=.*status -eq "passed")(?=.*playerExists)(?=.*installerExists)(?=.*playerSignatureStatus -ne "Valid")(?=.*installerSignatureStatus -ne "Valid")'; Text=$windows11Acceptance },
  @{ Name="Windows 11 acceptance report captures player and installer Authenticode metadata"; Pattern='(?s)^(?=.*InstallerPath)(?=.*Get-AuthenticodeSignature -FilePath \$InstallerPath)(?=.*installerSha256)(?=.*installerSignatureStatus)(?=.*installerSignerSubject)(?=.*SIGN-01)'; Text=$windows11Acceptance },
  @{ Name="Windows 11 acceptance report redacts URLs and token-like failure notes before JSON export"; Pattern='(?s)redacted-url.*\[redacted\].*ConvertTo-Json'; Text=$windows11Acceptance },
  @{ Name="VLC plugin dependency audit reads PE imports using dumpbin"; Pattern='(?s)\$Dumpbin /nologo /dependents.*Image has the following dependencies'; Text=$vlcImportAudit },
  @{ Name="VLC plugin dependency audit captures PE delay-load imports separately"; Pattern='(?s)/nologo /imports.*delayLoadImports.*delay-load import tables.*LoadLibrary'; Text=$vlcImportAudit },
  @{ Name="VLC plugin dependency audit classifies staged, API-set, Windows system and unresolved imports"; Pattern='(?s)windows-api-set.*windows-system.*unresolved'; Text=$vlcImportAudit },
  @{ Name="Native CI runs the VLC plugin PE import audit"; Pattern='Audit-VlcPluginImports\.ps1.*VLC-PLUGIN-PE-DEPENDENCIES\.json'; Text=$workflow },
  @{ Name="Native CI generates an ffprobe-verified HEVC Main10 10-bit sample"; Pattern='(?s)hevc-main10-test\.mkv.*-profile:v main10.*-pix_fmt yuv420p10le.*ffprobe\.exe.*profile=Main 10.*pix_fmt=yuv420p10le'; Text=$workflow },
  @{ Name="Native CI software-decodes HEVC Main and Main10 samples"; Pattern='(?s)Verify VLC playback with staged plugin candidate.*avcodec-hw=none.*HLS-AAC.*HLS-Alternate-Audio.*HEVC-Main.*HEVC-Main10.*MP3.*FLAC.*WAV.*MP4-H264-AAC'; Text=$workflow },
  @{ Name="Native CI uploads the PE dependency map with the licensing audit"; Pattern='VLC-PLUGIN-PE-DEPENDENCIES\.json'; Text=$workflow },
  @{ Name="Installer only allows x64-compatible Windows"; Pattern='ArchitecturesAllowed=x64compatible'; Text=$installer },
  @{ Name="Installer enables 64-bit mode on x64-compatible Windows"; Pattern='ArchitecturesInstallIn64BitMode=x64compatible'; Text=$installer },
  @{ Name="LibraryStore regression test registered with CTest"; Pattern="add_test\(NAME LibraryStoreTests"; Text=$cmake },
  @{ Name="Qt Network component linked by CMake"; Pattern="Qt6::Network"; Text=$cmake },
  @{ Name="QNetworkAccessManager implementation include"; Pattern="#include\s+<QNetworkAccessManager>"; Text=$main },
  @{ Name="QNetworkRequest implementation include"; Pattern="#include\s+<QNetworkRequest>"; Text=$main },
  @{ Name="QNetworkReply implementation include"; Pattern="#include\s+<QNetworkReply>"; Text=$main },
  @{ Name="M3U tvg-id parser"; Pattern='tvg-id='; Text=$main },
  @{ Name="Imported IPTV M3U channel lists are saved as uniquely named profile-scoped video playlists"; Pattern='(?s)void MainWindow::importM3uText.*QJsonArray importedEntries.*m_library.saveNamedPlaylist\(savedPlaylistName,true,importedEntries\).*Playlists > Video'; Text=$main },
  @{ Name="Remote M3U relative paths use validated final redirect URL"; Pattern='(?s)importM3uUrl.*reply->url\(\).*finalUrl.*finalScheme.*importM3uText\(body,finalUrl'; Text=$main },
  @{ Name="Profile playlist tvg-id persistence"; Pattern='tvgId'; Text=$main },
  @{ Name="XMLTV to M3U channel mapping"; Pattern='matchXmltvChannels'; Text=$main },
  @{ Name="XMLTV programme start and stop use the strict UTC timezone parser"; Pattern='(?s)XmltvTimeParser::parseUtc.*XmltvTimeParser::parseUtc'; Text=$xmltvFeed },
  @{ Name="XMLTV timezone parser validates full timestamp and offset ranges"; Pattern='(?s)QDateTime parseUtc.*QDateTime::fromString.*Qt::UTC.*hours > 23.*minutes > 59'; Text=$xmltvTime },
  @{ Name="XMLTV timezone parser regression tests are registered with CTest"; Pattern='add_test\(NAME XmltvTimeParserTests COMMAND XmltvTimeParserTests\)'; Text=$cmake },
  @{ Name="XMLTV feed parser uses strict UTC timestamp conversion"; Pattern='XmltvTimeParser::parseUtc'; Text=$xmltvFeed },
  @{ Name="XMLTV feed parser caps document size, entity expansion and programme count"; Pattern='(?s)xmlData\.size\(\) > 25.*maximumProgrammes < 1.*setEntityExpansionLimit\(256\).*result\.programmes\.size\(\) < maximumProgrammes'; Text=$xmltvFeed },
  @{ Name="Local XMLTV file and remote URL use the shared feed parser"; Pattern='(?s)importXmltvEpg\(\).*showXmltvEpgData\(data.*importXmltvEpgUrl.*showXmltvEpgData\(data.*XmltvFeedParser::parse'; Text=$main },
  @{ Name="Remote XMLTV feed accepts HTTP(S) only and rejects credentials/fragments"; Pattern='(?s)importXmltvEpgUrl.*scheme.*http.*https.*userInfo\(\).*fragment\(\)'; Text=$main },
  @{ Name="Remote XMLTV feed uses a hard deadline, redirect cap, response limit and safe redirect policy"; Pattern='(?s)importXmltvEpgUrl.*setTransferTimeout\(20000\).*setMaximumRedirectsAllowed\(5\).*NoLessSafeRedirectPolicy.*QTimer::singleShot\(20000.*xmltvTimedOut.*25\*1024\*1024.*finalScheme.*userInfo\(\)'; Text=$main },
  @{ Name="IPTV page exposes a separate remote XMLTV import and refresh control"; Pattern='(?s)XMLTV feed URL.*Import / Refresh URL.*importXmltvEpgUrl'; Text=$main },
  @{ Name="XMLTV feed parser regression tests are registered with CTest"; Pattern='add_test\(NAME XmltvFeedParserTests COMMAND XmltvFeedParserTests\)'; Text=$cmake },
  @{ Name="XMLTV feed parser tests cover UTC, entity expansion, DTD, malformed XML and size limits"; Pattern='(?s)XMLTV programme offset should be normalized to UTC.*Malformed XMLTV.*External DTD declarations should be accepted.*Internal entity expansion above.*25 MB'; Text=$xmltvFeedTests },
  @{ Name="EPG matcher regression test registered with CTest"; Pattern='add_test\(NAME EpgChannelMatcherTests'; Text=$cmake },
  @{ Name="XMLTV normalized channel-name fallback"; Pattern='(?s)normalizeChannelName.*playlistPathByName'; Text=$matcher },
  @{ Name="Ambiguous duplicate channel names are not auto-matched"; Pattern='ambiguousPlaylistNames'; Text=$matcher },
  @{ Name="EPG programme launches matched channel"; Pattern='itemDoubleClicked.*openFile'; Text=$main },
  @{ Name="YouTube DASH separate audio/video selection"; Pattern='bestvideo.*bestaudio'; Text=$main },
  @{ Name="Manual media selection cancels a pending YouTube resolver"; Pattern='(?s)void MainWindow::openFile.*if\(!youtube&&m_ytdlpProcess\).*pending->kill\(\)'; Text=$main },
  @{ Name="YouTube resolver extraction has a hard timeout"; Pattern='QTimer::singleShot\(60000,process,\[process\].*process->kill'; Text=$main },
  @{ Name="YouTube captions extraction has a hard timeout"; Pattern='(?s)fetchYouTubeSubtitles.*QTimer::singleShot\(60000,process,\[process\].*process->kill'; Text=$main },
  @{ Name="YouTube playlist extraction has a hard timeout"; Pattern='(?s)resolveYouTubePlaylist.*QTimer::singleShot\(60000,process,\[process\].*process->kill'; Text=$main },
  @{ Name="YouTube extraction retries are bounded"; Pattern='--retries.*--fragment-retries.*--extractor-retries'; Text=$main },
  @{ Name="YouTube quality caps include 1440p and 4K"; Pattern='1440p.*2160p / 4K'; Text=$main },
  @{ Name="libVLC diagnostic log redacts messages before writing to disk"; Pattern='(?s)DiagnosticRedactor::redactSensitiveData.*safeMessage.*QTextStream'; Text=$media },
  @{ Name="Diagnostic redactor removes URL user-info, query, authorization and named secrets"; Pattern='(?s)urlCredentials.*queryValues.*authorizationValues.*bearerCredentials.*namedSecrets'; Text=$redactor },
  @{ Name="Diagnostic redactor regression covers signed URLs and prefixed API hashes"; Pattern='(?s)Signed URL should retain parameter names.*OVDT_TELEGRAM_API_HASH.*Prefixed API hash'; Text=$redactorTests },
  @{ Name="Diagnostic redactor CTest target is registered"; Pattern='add_test\(NAME DiagnosticRedactorTests COMMAND DiagnosticRedactorTests\)'; Text=$cmake },
  @{ Name="Audio output device enumeration releases native device list"; Pattern='(?s)libvlc_audio_output_device_enum.*libvlc_audio_output_device_list_release'; Text=$media },
  @{ Name="Audio output device selection is persisted by Settings"; Pattern='audio/outputDevice.*setAudioOutputDevice'; Text=$main },
  @{ Name="Track menu refresh preserves active audio, video and subtitle IDs"; Pattern='(?s)void MainWindow::refreshTrackMenus\(\).*currentAudioTrack\(\).*currentVideoTrack\(\).*currentSubtitleTrack\(\).*findData'; Text=$main },
  @{ Name="IPTV track menus explain when no audio rendition is available"; Pattern='(?s)void MainWindow::refreshTrackMenus\(\).*setEnabled\(!audios\.isEmpty\(\)\).*No audio tracks detected'; Text=$main },
  @{ Name="Clearing audio output selection requests the system default device"; Pattern='(?s)void MediaController::reapplyAudioOutputDevice.*m_audioOutputDeviceId.isEmpty\(\)\?nullptr:encoded.constData\(\).*libvlc_audio_output_device_set'; Text=$media },
  @{ Name="Selected audio output is reapplied after VLC reports playback started"; Pattern='(?s)libvlc_MediaPlayerPlaying.*connect\(this.*playbackStarted.*reapplyAudioOutputDevice.*m_audioOutputDeviceId.*libvlc_audio_output_device_set'; Text=$media },
  @{ Name="YouTube resolver carries the separate audio URL to libVLC input-slave"; Pattern='(?s)m_pendingYouTubeAudioUrl=audioStream.*openFile\(videoStream\).*const QString audioSlave=m_pendingYouTubeAudioUrl.*m_media->open\(p,.*audioSlave'; Text=$main },
  @{ Name="libVLC input-slave accepts validated HTTP(S) external audio URL"; Pattern='(?s)if\(!audioSlave.isEmpty\(\)\).*slaveUrl.scheme\(\)==QStringLiteral\("https"\).*slaveUrl.scheme\(\)==QStringLiteral\("http"\).*:input-slave='; Text=$media },
  @{ Name="Online LRCLIB endpoints are HTTPS and use fixed v1 API paths"; Pattern='(?s)https://lrclib\.net/api/search.*https://lrclib\.net/api/get'; Text=$onlineLyrics },
  @{ Name="Online lyrics only trust LRCLIB HTTPS origin, default port and no user-info"; Pattern='(?s)isTrustedResponseUrl.*https.*lrclib\.net.*url\.port.*url\.userInfo'; Text=$onlineLyrics },
  @{ Name="Online lyrics request sets User-Agent, transfer timeout and manual redirects"; Pattern='(?s)makeRequest.*UserAgentHeader.*InfinityPlayer.*setTransferTimeout\(15000\).*ManualRedirectPolicy'; Text=$onlineLyrics },
  @{ Name="Online lyrics UI validates search and fetch response origins"; Pattern='(?s)makeRequest.*OnlineLyricsClient::isTrustedResponseUrl\(reply->url\(\)\).*OnlineLyricsClient::isTrustedResponseUrl\(reply->url\(\)\)'; Text=$main },
  @{ Name="Online lyrics request tests reject HTTP, lookalike hosts, user-info and non-standard ports"; Pattern='(?s)isTrustedResponseUrl.*http://lrclib\.net.*lrclib\.net\.evil\.example.*evil\.example@lrclib\.net.*lrclib\.net:8443'; Text=$onlineLyricsTests },
  @{ Name="Online lyrics request tests cover User-Agent, timeout and redirect policy"; Pattern='(?s)UserAgentHeader.*transferTimeout\(\).*ManualRedirectPolicy'; Text=$onlineLyricsTests },
  @{ Name="Online lyrics regression target links Qt Network"; Pattern='OnlineLyricsClientTests PRIVATE Qt6::Core Qt6::Network'; Text=$cmake },
  @{ Name="LRC sidecar loading"; Pattern='\.lrc'; Text=$main },
  @{ Name="Synchronized lyric timeline"; Pattern='refreshSynchronizedLyrics'; Text=$main },
  @{ Name="Now Playing has one streaming CC toggle separate from offline subtitle loading"; Pattern='(?s)m_onlineCcButton=new QPushButton\(tr\("CC"\).*Toggle YouTube captions.*embedded captions for online IPTV streams.*fetchYouTubeSubtitles'; Text=$main },
  @{ Name="Streaming CC enables for YouTube and IPTV embedded tracks but not offline media"; Pattern='(?s)void MainWindow::refreshTrackMenus.*m_onlineCcButton->setEnabled\(youtube\|\|\(onlineStream&&!subtitles\.isEmpty\(\)\)\).*selectedSubtitle'; Text=$main },
  @{ Name="Now Playing exposes manual synchronized LRC selection"; Pattern='(?s)m_lyricsLabel=new QLabel.*Load lyrics….*chooseLyricsFile'; Text=$main },
  @{ Name="External lyrics loader is bounded, UTF-8 aware and uses the shared parser"; Pattern='(?s)void MainWindow::loadLyricsFile.*setTextFormat\(Qt::PlainText\).*2\*1024\*1024.*QChar::ByteOrderMark.*LyricsParser::parseTimedLyrics'; Text=$main },
  @{ Name="Manual lyrics chooser supports LRC, SRT, WebVTT and text"; Pattern='(?s)Load lyrics.*SubRip.*WebVTT.*Text lyrics'; Text=$main },
  @{ Name="Same-name lyric sidecars support LRC, SRT, WebVTT and text"; Pattern='(?s)lyricExtensions.*lrc.*srt.*vtt.*txt.*loadLyricsFile'; Text=$main },
  @{ Name="Lyrics parser supports SRT and WebVTT cue formats"; Pattern='normalized == QStringLiteral\("srt"\).*normalized == QStringLiteral\("vtt"\)'; Text=(Get-Content (Join-Path $SourceRoot "src/LyricsParser.cpp") -Raw) },
  @{ Name="Lyrics parser regression tests are registered with CTest"; Pattern='add_test\(NAME LyricsParserTests COMMAND LyricsParserTests\)'; Text=$cmake },
  @{ Name="Embedded artwork metadata is queried through libVLC"; Pattern='libvlc_media_get_meta\(media,libvlc_meta_ArtworkURL\)'; Text=$media },
  @{ Name="Local embedded artwork metadata parse is asynchronous"; Pattern='(?s)libvlc_media_fetch_local.*libvlc_media_parse_with_options\(media,parseFlags,1000\)'; Text=$media },
  @{ Name="Sidecar and embedded artwork use bounded image decoding"; Pattern='(?s)loadNowPlayingMetadata.*8\*1024\*1024.*boundedImageIcon.*loadEmbeddedArtwork'; Text=$main },
  @{ Name="Embedded artwork rejects remote URLs and restricts local files to VLC cache roots"; Pattern='(?s)Do not fetch remote artwork.*isWithinAllowedDirectories\(localPath,allowedArtworkRoots\)'; Text=$main },
  @{ Name="Local album artwork candidates"; Pattern='cover\.jpg'; Text=$main },
  @{ Name="LibraryStore records and ranks profile-scoped per-track play counts"; Pattern='(?s)void LibraryStore::recordPlayback.*playCounts.*lastPlayedUtc.*QStringList LibraryStore::mostPlayedItems.*stable_sort'; Text=$store },
  @{ Name="Profile backup validates bounded playback-count records"; Pattern='(?s)playCounts.*uniquePlayCountLocations.*lastPlayedUtc.*9007199254740991'; Text=$store },
  @{ Name="Actual Playing event records per-track playback count exactly once"; Pattern='(?s)connect\(m_media,&MediaController::playbackStarted.*m_currentPlaybackCounted.*m_media->isPlaying\(\).*m_currentPlaybackCounted=true.*recordPlayback\(m_currentMediaLocation\)'; Text=$main },
  @{ Name="Home Most played rail displays persisted play counts"; Pattern='(?s)Most played.*homeMostPlayed.*mostPlayedItems\(100\).*playbackCount\(path\)'; Text=$main },
  @{ Name="Daily Mix includes Most played tracks before favourite and recent sources"; Pattern='(?s)void MainWindow::playDailyMix.*mostPlayedItems\(12\).*favouriteItems\(\).*historyItems\(\).*libraryItems\(\)'; Text=$main },
  @{ Name="Home Daily Mix and Continue cards are separate feature cards"; Pattern='(?s)homeDailyMix->setText\(tr\("Play Daily Mix"\)\).*homeFeatureDailyMix.*homeFeatureResume.*Continue listening / watching'; Text=$main },
  @{ Name="Dedicated Recently Played page"; Pattern='makeMediaListPage\(tr\("Recently Played"\)'; Text=$main },
  @{ Name="Dedicated Favourites page"; Pattern='makeMediaListPage\(tr\("Favourites"\)'; Text=$main },
  @{ Name="Library list favourite action"; Pattern='Add / remove Favourite'; Text=$main },
  @{ Name="Library list remove action"; Pattern='(?s)removeSelected.*removeFromHistory.*removeFavourite'; Text=$main },
  @{ Name="History and Favourites navigation entries"; Pattern='(?s)navigation->addItem\(tr\("History"\)\).*navigation->addItem\(tr\("Favourites"\)\)'; Text=$main },
  @{ Name="Video zoom uses 0.1x steps"; Pattern='setSingleStep\(10\)'; Text=$main },
  @{ Name="Video zoom preference persistence"; Pattern='video/zoom'; Text=$main },
  @{ Name="Aspect ratio preference persistence"; Pattern='video/aspectRatio'; Text=$main },
  @{ Name="Crop geometry preference persistence"; Pattern='video/cropGeometry'; Text=$main },
  @{ Name="Folder indexing uses background worker"; Pattern='(?s)QFutureWatcher.*QtConcurrent::run.*cancelled'; Text=$main },
  @{ Name="Folder indexing supports cancellation"; Pattern='QProgressDialog.*canceled.*cancelled.store\(true\)'; Text=$main },
  @{ Name="Saved library folder roots are isolated by active profile"; Pattern='ProfileStateStore::settingsKey\(m_library\.activeProfile\(\),QStringLiteral\("library/folders"\)\)'; Text=$main },
  @{ Name="Saved library folder list is bounded per profile"; Pattern='folders\.size\(\)>=256.*maximum of 256 saved Library folders'; Text=$main },
  @{ Name="Library manager exposes the saved folder manager without adding a toolbar control"; Pattern='(?s)void MainWindow::showLibraryManager.*Manage folders….*manageLibraryFolders'; Text=$main },
  @{ Name="Library folder manager supports manual re-scan and forget"; Pattern='(?s)void MainWindow::manageLibraryFolders(?=.*?Forget selected)(?=.*?scanFolderIntoLibrary)(?=.*?Existing Library entries and files will not be deleted)'; Text=$main },
  @{ Name="Profile export includes saved library folder roots"; Pattern='(?s)QStringList\s+savedFolderRoots\s*=\s*settings\.value\(\s*ProfileStateStore::settingsKey\(activeProfile\(\),\s*QStringLiteral\("library/folders"\)\)\)\.toStringList\(\).*backup\.insert\(QStringLiteral\("libraryFolders"\),\s*libraryFolders\)'; Text=$store },
  @{ Name="Profile import validates and restores folder roots without scanning"; Pattern='(?s)libraryFoldersValue.*QDir::isAbsolutePath.*settings\.setValue\(ProfileStateStore::settingsKey\(clean, QStringLiteral\("library/folders"\)\), libraryFolders\)'; Text=$store },
  @{ Name="Deleting a profile removes its profile-scoped settings"; Pattern='ProfileStateStore::settingsKey\(storedName, QString\(\)\)'; Text=$store },
  @{ Name="Folder re-scan preserves bounded and cancellable background indexing"; Pattern='(?s)void MainWindow::scanFolderIntoLibrary.*found\.size\(\)<10000.*cancelled\.load\(\)'; Text=$main },
  @{ Name="Rescan progress is parented to the active Library folders dialog"; Pattern='(?s)scanFolderIntoLibrary\(const QString &folder,QWidget \*progressParent\).*dialogParent=progressParent\?progressParent:this.*QProgressDialog progress.*dialogParent'; Text=$main },
  @{ Name="Rescan callback captures the Library dialog used as progress parent"; Pattern='(?s)connect\(rescan,&QPushButton::clicked,&dialog,\[this,list,&dialog\].*scanFolderIntoLibrary.*,&dialog\)'; Text=$main },
  @{ Name="Master Search supports Library, Recent and Favourite source scopes"; Pattern='scopeFilter->addItem.*Recently played.*Favourites'; Text=$main },
  @{ Name="Master Search source scope selects profile-isolated data sources"; Pattern='(?s)scope==QStringLiteral\("library"\).*m_library\.libraryItems.*scope==QStringLiteral\("recent"\).*historyItems.*favouriteItems'; Text=$main },
  @{ Name="Audio and Video library pages use shared URL-aware media type matching"; Pattern='(?s)MediaLibraryQuery::matchesMediaType\(p,QStringLiteral\("audio"\)\).*MediaLibraryQuery::matchesMediaType\(p,QStringLiteral\("video"\)\)'; Text=$main },
  @{ Name="Shared media type matching reads URL path extensions"; Pattern='(?s)bool matchesMediaType.*candidateExtension\(candidate,\s*url\).*audioExtensions\(\).*videoExtensions\(\)'; Text=$query },
  @{ Name="Audio and Video pages expose folder and sort selectors"; Pattern='(?s)Audio Library.*Video Library.*folderFilter.*All folders.*Name A–Z'; Text=$main },
  @{ Name="Audio and Video pages render cover/poster cards in native icon grids"; Pattern='(?s)artworkGrid.*setViewMode\(QListView::IconMode\).*setGridSize.*localMediaArtworkIcon'; Text=$main },
  @{ Name="Audio and Video grid cards use bounded artwork reads and fallback icons"; Pattern='(?s)artworkChecks<\(artworkGrid\?64:8\).*QStyle::SP_MediaVolume.*QStyle::SP_FileIcon'; Text=$main },
  @{ Name="Audio and Video pages build folder scopes from accepted library items"; Pattern='(?s)folderScopes\(accepted\).*findData\(previousFolder\).*currentData\(\)\.toString\(\).*filterItems\(accepted,search->text\(\),kind,sort,folder\)'; Text=$main },
  @{ Name="Folder query helper separates local directories from remote hosts"; Pattern='(?s)folderScopeForCandidate.*remote://.*url.host.*QFileInfo\(path\)\.absolutePath'; Text=$query },
  @{ Name="Master Search has distinct Other and saved Playlists filter values"; Pattern='typeFilter->addItem.*Other.*other.*Playlists.*playlists'; Text=$main },
  @{ Name="Media query classifies URL extensions from URL path"; Pattern='(?s)candidateExtension.*QFileInfo.*url.path'; Text=$query },
  @{ Name="Media query keeps HTTP URL paths case-sensitive and host normalized"; Pattern='(?s)normalizedUrl.setScheme.*normalizedUrl.setHost.*FullyEncoded'; Text=$query },
  @{ Name="Master Search media types and name sort options"; Pattern='Name A–Z.*name-asc.*Name Z–A.*name-desc'; Text=$main },
  @{ Name="Master Search displays result count and empty state"; Pattern='(?s)resultsLabel->setText.*emptyState->setVisible\(empty\)'; Text=$main },
  @{ Name="Master Search exposes exclusive All/Audio/Video/Other/Playlists/Artists & Albums pill filters"; Pattern='(?s)typeChipGroup->setExclusive\(true\).*chipOptions.*"All".*"Audio".*"Video".*"Other".*"Playlists".*"Artists & Albums".*QPushButton:checked'; Text=$main },
  @{ Name="Artists & Albums Search uses indexed metadata groups rather than filename placeholders"; Pattern='(?s)kind==QStringLiteral\("artists"\).*ensureMediaTagIndex\(accepted\).*tags\.artist.*tags\.album.*tag-group'; Text=$main },
  @{ Name="Audio Library exposes Tracks, Artists and Albums browse modes"; Pattern='(?s)Audio Library.*audioBrowseFilter.*addItem\(tr\("Tracks"\),"tracks"\).*addItem\(tr\("Artists"\),"artists"\).*addItem\(tr\("Albums"\),"albums"\)'; Text=$main },
  @{ Name="Audio Library Artists and Albums use the folder-filtered local audio tag index"; Pattern='(?s)audioGrid&&audioBrowse!=QStringLiteral\("tracks"\).*MediaLibraryQuery::filterItems\(accepted.*QStringLiteral\("audio"\).*ensureMediaTagIndex\(audioCandidates\).*m_mediaTagIndex\.value\(path\).*tag-group'; Text=$main },
  @{ Name="Audio browse selector refreshes the page when its mode changes"; Pattern='audioBrowseFilter.*currentIndexChanged.*\[refresh\]'; Text=$main },
  @{ Name="Artist/album tag indexing runs asynchronously and is profile scoped"; Pattern='(?s)void MainWindow::ensureMediaTagIndex.*m_mediaTagStamps.*QtConcurrent::run\(\[pending\].*MediaTagReader::readLocalFile'; Text=$main },
  @{ Name="Artist/album groups can be queued and played"; Pattern='(?s)void MainWindow::showMediaTagGroup.*addPlaylistEntry\(path,title,group\).*playPlaylistRow\(firstAdded\)'; Text=$main },
  @{ Name="Native media tag reader parses ID3v2 title/artist/album frames"; Pattern='(?s)TIT2.*TT2.*TPE1.*TP1.*TALB.*TAL'; Text=$tagReader },
  @{ Name="Native media tag reader parses FLAC Vorbis comments"; Pattern='(?s)parseFlacComments.*TITLE.*ARTIST.*ALBUM'; Text=$tagReader },
  @{ Name="Native media tag reader parses MP4 text metadata atoms"; Pattern='(?s)void parseMp4Item.*dataType == 1 \|\| dataType == 2.*QByteArrayLiteral\("nam"\).*QByteArrayLiteral\("ART"\).*QByteArrayLiteral\("alb"\).*void parseMp4Boxes'; Text=$tagReader },
  @{ Name="Native media tag reader extracts bounded ID3 APIC FLAC PICTURE and MP4 covr artwork"; Pattern='(?s)parseId3PictureFrame.*APIC.*readFlacArtwork.*blockType == 6.*parseMp4CoverAtom.*QByteArrayLiteral\("covr"\).*readMp4Artwork.*readEmbeddedArtwork'; Text=$tagReader },
  @{ Name="Artist and album views use a shared case-folded, duplicate-safe grouping helper"; Pattern='(?s)groupLocalFiles.*toCaseFolded\(\).*toCaseFolded\(\).*!it->paths.contains\(path\).*GroupMode::ArtistsAndAlbums'; Text=$tagReader },
  @{ Name="Master Search and Audio Library share the same grouping helper"; Pattern='(?s)groupLocalFiles\(matchingPaths.*GroupMode::Artist.*GroupMode::Album.*groupLocalFiles\(matchingPaths.*GroupMode::ArtistsAndAlbums'; Text=$main },
  @{ Name="Audio Library Artist and Album cards render bounded representative embedded or sidecar artwork"; Pattern='(?s)audioBrowse==QStringLiteral\("artists"\).*groupLocalFiles.*localMediaArtworkIcon\(group.paths.first\(\),QSize\(112,96\)\).*item->setIcon\(groupArtwork\)'; Text=$main },
  @{ Name="Master Search Artists and Albums cards render bounded representative artwork"; Pattern='(?s)GroupMode::ArtistsAndAlbums\).*localMediaArtworkIcon\(group.paths.first\(\),QSize\(112,96\)\).*item->setIcon\(groupArtwork\)'; Text=$main },
  @{ Name="Grouping regression tests cover duplicate paths, artist casing and albums by different artists"; Pattern='(?s)groupLocalFiles.*case-only names and duplicate paths.*Same-name albums by different artists.*Combined artist/album grouping'; Text=$mediaTagTests },
  @{ Name="MediaTagReader regression test registered with CTest"; Pattern='add_test\(NAME MediaTagReaderTests COMMAND MediaTagReaderTests\)'; Text=$cmake },
  @{ Name="MediaTagReader test covers ID3v2.4 Unicode and large FLAC picture blocks"; Pattern='(?s)makeId3V24Utf16.*Björk Artist.*makeFlacWithLargePicture.*8 \* 1024 \* 1024'; Text=(Get-Content (Join-Path $SourceRoot "tests/MediaTagReaderTests.cpp") -Raw) },
  @{ Name="Saved Playlists filter searches active-profile Audio and Video playlist names"; Pattern='(?s)currentData\(\)\.toString\(\)==QStringLiteral\("playlists"\).*savedPlaylistNames\(video\).*loadNamedPlaylist'; Text=$main },
  @{ Name="Deleting a saved playlist search result requires confirmation"; Pattern='(?s)Delete the %1 playlist.*QMessageBox::question.*deleteNamedPlaylist'; Text=$main },
  @{ Name="Search deduplicates Windows media paths case-insensitively"; Pattern='(?s)path\.toCaseFolded\(\).*seen\.contains\(identity\)'; Text=$query },
  @{ Name="Search supports audio and video extension filtering"; Pattern='(?s)audioExtensions\(\)\.contains\(extension\).*videoExtensions\(\)\.contains\(extension\)'; Text=$query },
  @{ Name="Search matches display name and full path without case sensitivity"; Pattern='(?s)displayName\.contains\(needle, Qt::CaseInsensitive\).*path\.contains\(needle, Qt::CaseInsensitive\)'; Text=$query },
  @{ Name="Search supports ascending and descending name sort"; Pattern='(?s)name-asc.*name-desc.*std::stable_sort'; Text=$query },
  @{ Name="Media library query unit tests registered with CTest"; Pattern='add_test\(NAME MediaLibraryQueryTests COMMAND MediaLibraryQueryTests\)'; Text=$cmake },
  @{ Name="Profile selector"; Pattern='profileBox->addItems\(m_library\.profiles\(\)\)'; Text=$main },
  @{ Name="Profile resume settings use hashed profile identity"; Pattern='(?s)settingsKey.*profile-state/%1/%2'; Text=$profileState },
  @{ Name="Legacy resume values migrate into Default without overwriting"; Pattern='(?s)migrateLegacyResume.*Default.*defaultLocationKey.*!settings\.contains\(defaultLocationKey\).*settings\.remove'; Text=$profileState },
  @{ Name="Profile state unit tests registered with CTest"; Pattern='add_test\(NAME ProfileStateStoreTests COMMAND ProfileStateStoreTests\)'; Text=$cmake },
  @{ Name="Legacy shared resume values migrate into Default profile"; Pattern='ProfileStateStore::migrateLegacyResume\(resumeMigration\)'; Text=$main },
  @{ Name="Home Continue tile reads only the active profile resume state"; Pattern='(?s)refreshHome=.*ProfileStateStore::settingsKey\(m_library\.activeProfile\(\),QStringLiteral\("resume/location"\)\).*ProfileStateStore::settingsKey\(m_library\.activeProfile\(\),QStringLiteral\("resume/positionMs"\)\)'; Text=$main },
  @{ Name="Background playback from another profile does not overwrite active Home resume tile"; Pattern='(?s)savePlaybackResume.*updatesVisibleResume.*m_library\.activeProfile\(\).*m_continueButton&&updatesVisibleResume'; Text=$main },
  @{ Name="Playback resume is attributed to the profile that opened the media"; Pattern='(?s)savePlaybackResume.*m_currentMediaProfile.*ProfileStateStore::settingsKey\(resumeProfile'; Text=$main },
  @{ Name="Continue playback reads the active profile state"; Pattern='(?s)continueLastPlayback.*m_library\.activeProfile\(\).*ProfileStateStore::settingsKey\(resumeProfile'; Text=$main },
  @{ Name="Profile avatars reject oversized source files"; Pattern='(?s)maximumSourceBytes\s*=\s*8\s*\*\s*1024\s*\*\s*1024'; Text=$assets },
  @{ Name="Profile avatars reject oversized decoded dimensions"; Pattern='(?s)maximumPixels\s*=\s*16.?000.?000.*maximumEdge\s*=\s*4096'; Text=$assets },
  @{ Name="Profile avatars are normalized to 512px PNG using atomic save"; Pattern='(?s)maximumAvatarEdge\s*=\s*512.*QSaveFile.*image\.save\(&output, "PNG"\).*output\.commit'; Text=$assets },
  @{ Name="Embedded artwork file paths are canonicalized under allowed cache roots"; Pattern='(?s)canonicalFile.*canonicalDirectory.*startsWith\(prefix'; Text=$assets },
  @{ Name="Media artwork opens only paths inside VLC art cache roots"; Pattern='ProfileAssetStore::isWithinAllowedDirectories\(localPath,allowedArtworkRoots\)'; Text=$main },
  @{ Name="Profile avatar validation unit tests registered with CTest"; Pattern='add_test\(NAME ProfileAssetStoreTests COMMAND ProfileAssetStoreTests\)'; Text=$cmake },
  @{ Name="Profile bio length is bounded"; Pattern='bioText\.size\(\)>2048'; Text=$main },
  @{ Name="Profile names enforce safe length and path rules"; Pattern='(?s)static bool isValidProfileName.*clean\.size\(\)\s*>\s*64.*Other_Control.*Other_Format.*QLatin1Char'; Text=$store },
  @{ Name="Profile selection uses case-insensitive canonical names"; Pattern='(?s)bool LibraryStore::setActiveProfile.*isValidProfileName.*matchingProfileName.*settings\.sync'; Text=$store },
  @{ Name="Profile removal resolves canonical stored name"; Pattern='(?s)bool LibraryStore::removeProfile.*matchingProfileName.*storedName.*profileDirectoryKey\(storedName\)'; Text=$store },
  @{ Name="Profile removal keeps legacy invalid names deletable"; Pattern='(?s)bool LibraryStore::removeProfile.*if \(clean\.isEmpty\(\)\) return false;.*matchingProfileName\(clean, names\).*profileDirectoryKey\(storedName\)'; Text=$store },
  @{ Name="Profile import rejects case-insensitive duplicate names"; Pattern='(?s)bool LibraryStore::importProfileBackup.*matchingProfileName\(clean, profiles\(\)\)'; Text=$store },
  @{ Name="Profile creation reports invalid name and selects canonical profile"; Pattern='(?s)Create profile.*profileBox->setCurrentText\(m_library\.activeProfile\(\)\).*Profile names must be 1'; Text=$main },
  @{ Name="Create profile action"; Pattern='setActiveProfile\(name\)'; Text=$main },
  @{ Name="Delete profile action"; Pattern='removeProfile\(name\)'; Text=$main },
  @{ Name="Profile backup export implementation"; Pattern='exportActiveProfileBackup'; Text=$store },
  @{ Name="Profile-scoped saved playlist persistence"; Pattern='(?s)saveNamedPlaylist.*writeSavedPlaylists'; Text=$store },
  @{ Name="Saved playlist rename and delete"; Pattern='(?s)renameNamedPlaylist.*deleteNamedPlaylist'; Text=$store },
  @{ Name="Saved playlist UI queue save/load"; Pattern='(?s)saveQueueAsNamedPlaylist.*loadNamedPlaylist'; Text=$main },
  @{ Name="Home shows profile saved playlists"; Pattern='(?s)homeSavedPlaylists.*savedPlaylistNames'; Text=$main },
  @{ Name="Home mood chips share the saved-playlist rail and apply EQ presets"; Pattern='(?s)homeMoods.*moodChip.*homeSavedPlaylists,&QListWidget::itemClicked.*action==QStringLiteral\("mood"\).*applyMusicPreset\(preset\)'; Text=$main },
  @{ Name="Daily Mix is audio-only and randomized"; Pattern='(?s)playDailyMix.*audioExtensions.*QRandomGenerator.*playPlaylistRow\(0\)'; Text=$main },
  @{ Name="Home Continue tile reads persisted playback state"; Pattern='(?s)Continue Listening.*resume/positionMs'; Text=$main },
  @{ Name="Home Daily Mix uses a dynamic 2x2 local artwork mosaic"; Pattern='(?s)homeDailyMixArtwork.*homeDailyArtTiles.*appendDailyArtwork.*localMediaArtworkIcon.*tile->setPixmap'; Text=$main },
  @{ Name="Home Continue card shows saved resume progress and bounded local artwork"; Pattern='(?s)homeResumeArtwork.*homeResumeSummary.*homeArtworkCount<8.*localMediaArtworkIcon\(resumeFile,QSize\(128,128\)\).*homeResumeArtwork->setPixmap'; Text=$main },
  @{ Name="Home Continue card renders saved playback progress"; Pattern='(?s)homeResumeProgress.*setRange\(0,1000\).*resumePosition.*resumeDuration.*homeResumeProgress->setValue.*homeResumeProgress->setVisible\(true\)'; Text=$main },
  @{ Name="Home recent sections are vertically stacked in HTML order"; Pattern='(?s)auto \*homeLists=new QVBoxLayout.*homeLists->addLayout\(addedColumn\);homeLists->addLayout\(recentColumn\);homeLayout->addLayout\(homeLists'; Text=$main },
  @{ Name="Home Import section follows Recently Played and wires file folder and play-all actions"; Pattern='(?s)homeRecentlyPlayed.*homeImportTitle.*Add File.*Add Folder.*Play All Audio.*addFolderToLibrary.*playAllAudio'; Text=$main },
  @{ Name="Profile backup embeds and restores bounded saved playlist cover PNGs"; Pattern='(?s)^(?=.*savedPlaylistCovers)(?=.*pngBase64)(?=.*8\*1024\*1024)(?=.*AbortOnBase64DecodingErrors)(?=.*saveSavedPlaylistArtworkBytes)(?=.*20\*1024\*1024)'; Text=$main },
  @{ Name="Playlist artwork replacement compares canonical paths before removing previous files"; Pattern='(?s)^(?=.*QFileInfo\(destination\)\.canonicalFilePath\(\))(?=.*QString::compare\(previous,\s*current,\s*pathCase\))(?=.*Qt::CaseInsensitive)(?=.*QFile::remove)'; Text=$main },
  @{ Name="Saved playlists support validated profile-scoped custom cover artwork and safe reset"; Pattern='(?s)^(?=.*savedPlaylistArtworkDigest)(?=.*savedPlaylistArtworkProfileIndexKey)(?=.*8 \* 1024 \* 1024)(?=.*8192)(?=.*20000000)(?=.*QSaveFile)(?=.*savedPlaylistSetCoverButton)(?=.*savedPlaylistResetCoverButton)(?=.*savedPlaylistArtworkIcon)(?=.*clearSavedPlaylistArtworkForProfile)'; Text=$main },
  @{ Name="Saved playlist manager uses matching themed dialog and accessible actions"; Pattern='(?s)^(?=.*savedPlaylistManagerDialog)(?=.*savedPlaylistManagerList)(?=.*savedPlaylistLoadButton)(?=.*savedPlaylistAddFilesButton)(?=.*savedPlaylistRenameButton)(?=.*savedPlaylistDeleteButton)(?=.*QDialog#savedPlaylistManagerDialog)(?=.*QListWidget#savedPlaylistManagerList::item:selected)'; Text=$main },
  @{ Name="Profile manager and editor use named themed dialogs and accessible profile rows"; Pattern='(?s)^(?=.*profileManagerDialog)(?=.*profileManagerList)(?=.*profileCreateButton)(?=.*profileUseButton)(?=.*profileDeleteButton)(?=.*QDialog#profileManagerDialog)(?=.*QListWidget#profileManagerList::item:selected)'; Text=$main },
  @{ Name="Home has a transparent, animated Aurora backdrop that respects motion settings"; Pattern='(?s)^(?=.*class AuroraBackdrop)(?=.*WA_TransparentForMouseEvents)(?=.*QRadialGradient)(?=.*appearance/motion)(?=.*homeAuroraBackdrop)(?=.*setMotionMode\(mode\))(?=.*setAccentColours)'; Text=$main },
  @{ Name="Home playlist and imported-folder rails use valid shared themed list styles"; Pattern='(?s)QListWidget#homePlaylistCards,QListWidget#homeImportedFolders.*QListWidget#homeRecentlyAdded::item,QListWidget#homePlaylistCards::item,QListWidget#homeImportedFolders::item'; Text=$main },
  @{ Name="Home lists active-profile imported folders and refreshes after folder management"; Pattern='(?s)refreshHomeFolders.*library/folders.*importedFolders.*homeFoldersManager.*manageLibraryFolders.*QTimer::singleShot\(0,this,refreshHomeFolders\).*refreshHomeFolders\(\)'; Text=$main },
  @{ Name="Home has a separate horizontal saved-playlist chip rail with type icons and single-click loading"; Pattern='(?s)homePlaylistCards.*setViewMode\(QListView::ListMode\).*setFlow\(QListView::LeftToRight\).*savedPlaylistNames.*QStyle::SP_MediaPlay.*itemClicked.*loadNamedPlaylist'; Text=$main },
  @{ Name="Home saved playlists appear as horizontal single-click chips"; Pattern='(?s)Your Saved Playlists.*homeSavedPlaylists->setFlow\(QListView::LeftToRight\).*homeSavedPlaylists->setWrapping\(false\).*homeSavedPlaylists,&QListWidget::itemClicked'; Text=$main },
  @{ Name="Home rail exposes a Create Playlist chip"; Pattern='(?s)createPlaylistChip.*QStringLiteral\("create"\).*createNamedPlaylist\(\)'; Text=$main },
  @{ Name="Home local artwork uses bounded image reads"; Pattern='(?s)localMediaArtworkIcon.*8 \* 1024 \* 1024.*QImageReader.*20000000'; Text=$main },
  @{ Name="Home artwork decoding count is capped per refresh"; Pattern='homeArtworkCount<8'; Text=$main },
  @{ Name="Home page is scrollable and recently-added media uses a horizontal artwork rail"; Pattern='(?s)homePage=new QScrollArea.*homePage->setWidgetResizable\(true\).*homeAdded->setViewMode\(QListView::IconMode\).*homeAdded->setWrapping\(false\).*homePage->setWidget\(homeContent\)'; Text=$main },
  @{ Name="Playlist artwork rejects oversized decoded images"; Pattern='(?s)static QIcon boundedImageIcon.*dimensions\.width\(\)\s*>\s*8192.*dimensions\.height\(\)\s*>\s*8192.*20000000.*reader.setScaledSize.*reader.read\(\)'; Text=$main },
  @{ Name="Remote playlist logo bytes use the bounded image decoder"; Pattern='(?s)QBuffer buffer.*buffer.setData\(bytes\).*boundedImageIcon\(&buffer'; Text=$main },
  @{ Name="Recently Played thumbnails obey the Home artwork budget"; Pattern='(?s)for\(const QString &path:history\).*homeArtworkCount<8.*localMediaArtworkIcon'; Text=$main },
  @{ Name="Home recent media thumbnails use sidecar artwork"; Pattern='(?s)homeAdded.*localMediaArtworkIcon.*homeRecent.*localMediaArtworkIcon'; Text=$main },
  @{ Name="Resume position is saved with throttling"; Pattern='(?s)savePlaybackResume.*8000.*resume/durationMs'; Text=$main },
  @{ Name="Resume seek waits for known duration"; Pattern='(?s)refreshPlaybackUi.*m_pendingResumeSeek.*m_media->seek'; Text=$main },
  @{ Name="Resume button reopens the last media"; Pattern='(?s)continueLastPlayback.*openFile\(location\)'; Text=$main },
  @{ Name="Continue preserves the selected saved position"; Pattern='(?s)m_pendingResumeSeek.*p==m_pendingResumeLocation.*savePlaybackResume\(true\)'; Text=$main },
  @{ Name="HLS reconnect is capped at three backoff attempts"; Pattern='(?s)scheduleNetworkReconnect.*m_reconnectAttempts>=3.*1<<m_reconnectAttempts'; Text=$main },
  @{ Name="libVLC HLS elementary-stream events refresh available audio tracks"; Pattern='(?s)libvlc_MediaPlayerESAdded.*libvlc_MediaPlayerESDeleted.*tracksChanged'; Text=$media },
  @{ Name="Native player refreshes audio menus after elementary-stream changes"; Pattern='connect\(m_media,&MediaController::tracksChanged,this,&MainWindow::refreshTrackMenus\)'; Text=$main },
  @{ Name="Native audio selector forwards the selected stream ID to libVLC"; Pattern='(?s)connect\(m_audioTracks,qOverload<int>\(&QComboBox::activated\),this,\[this\]\(int i\)\{if\(i>=0\)m_media->selectAudioTrack\(m_audioTracks->itemData\(i\)\.toInt\(\)\);\}\)'; Text=$main },
  @{ Name="Native audio selector is populated from libVLC audio stream descriptions"; Pattern='(?s)void MainWindow::refreshTrackMenus\(\).*m_media->audioTracks\(\).*m_audioTracks->addItem'; Text=$main },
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
  @{ Name="Saved playlists quick access on Home"; Pattern='(?s)Saved Playlists.*homeSavedPlaylists.*m_library\.savedPlaylistNames.*connect\(homeSavedPlaylists.*loadNamedPlaylist'; Text=$main },
  @{ Name="Dedicated Playlists navigation and page mapping"; Pattern='(?s)savedPlaylistsPage.*navigation->addItem\(tr\("Playlists"\)\).*pageMap\[\]=\{1,2,3,4,5,0,6,7,8,9,10,10,11,12\}'; Text=$main },
  @{ Name="Dedicated Playlists page supports queue actions"; Pattern='(?s)Saved Playlists.*Load.*Save current queue.*Rename.*Delete'; Text=$main },
  @{ Name="Saved playlist M3U8 export button is wired"; Pattern='(?s)savedPlaylistExport.*Export M3U8.*exportNamedPlaylist'; Text=$main },
  @{ Name="Saving existing playlist confirms case-insensitive replacement"; Pattern='(?s)saveQueueAsNamedPlaylist.*savedPlaylistNames.*compare.*Replace saved playlist.*saveNamedPlaylist.*overwrite'; Text=$main },
  @{ Name="Saved playlist M3U8 export preserves EXTINF metadata"; Pattern='(?s)exportNamedPlaylist.*savedPlaylistEntries.*QSaveFile.*#EXTM3U.*group-title.*tvg-logo.*tvg-id.*file.commit'; Text=$main },
  @{ Name="Saved playlist export strips URL line breaks"; Pattern='(?s)exportNamedPlaylist.*url.remove.*QLatin1Char'; Text=$main },
  @{ Name="Dedicated Playlists page filters by type and name"; Pattern='(?s)savedPlaylistType.*savedPlaylistSearch.*savedPlaylistNames'; Text=$main },
  @{ Name="Profile-scoped audio/video playlist persistence"; Pattern='(?s)savedPlaylistNames.*saveNamedPlaylist.*deleteNamedPlaylist'; Text=(Get-Content (Join-Path $SourceRoot "src/LibraryStore.cpp") -Raw) },
  @{ Name="Custom equalizer presets persist across launches"; Pattern='(?s)audio/customEqPresets.*QJsonDocument\(customPresets\)'; Text=$main },
  @{ Name="Custom equalizer presets can be saved and deleted"; Pattern='Save preset.*Delete preset'; Text=$main },
  @{ Name="Custom equalizer preset count is bounded"; Pattern='customPresets\.size\(\)>=32'; Text=$main },
  @{ Name="Equalizer preamp uses libVLC and persists"; Pattern='setEqualizerPreamp.*audio/eqPreamp'; Text=$main },
  @{ Name="Equalizer preamp restores at startup"; Pattern='setEqualizerPreamp\(static_cast<float>\(saved\.value\(QStringLiteral\("audio/eqPreamp"\)'; Text=$main },
  @{ Name="Native equalizer displays a live draggable response curve connected to all available DSP bands"; Pattern='(?s)class EqualizerCurveWidget.*setEditCallback.*mousePressEvent.*mouseMoveEvent.*drawPath\(response\).*void MainWindow::openEqualizer.*curve->setEditCallback.*sliders\.at\(index\)->setValue'; Text=$main },
  @{ Name="Equalizer dialog uses a scroll area so all controls remain reachable on short windows"; Pattern='(?s)void MainWindow::openEqualizer.*QScrollArea.*equalizerSettingsScroll.*setWidgetResizable\(true\).*scroll->setWidget\(content\).*dialogLayout->addWidget\(scroll\)'; Text=$main },
  @{ Name="Live Wave Test writes a bounded 20-frequency WAV and mixes it alongside the existing track"; Pattern='(?s)void MainWindow::playEqualizerTestSignal.*frequencies\{20\.0,31\.5,50\.0,80\.0.*20000\.0\}.*QDataStream.*QSaveFile.*playAuxiliaryTestAudio\(testPath,m_currentVolume\).*m_eqTestSignalTimer.*auxiliaryTestAudioFinished.*cleanupEqualizerTestSignal'; Text=$main },
  @{ Name="Live Wave Test has a hard ten-second timeout that releases its auxiliary player and temporary file"; Pattern='(?s)playEqualizerTestSignal.*QTimer::singleShot\(10000.*activeTestPath.*cleanupEqualizerTestSignal\(250\)'; Text=$main },
  @{ Name="Live Wave Test auxiliary player uses the same libVLC instance and live EQ"; Pattern='(?s)playAuxiliaryTestAudio.*m_testPlayer=libvlc_media_player_new\(m_instance\).*libvlc_media_player_set_equalizer\(m_testPlayer,m_equalizer\).*libvlc_media_player_play\(m_testPlayer\).*reapplyAudioOutputDevice'; Text=$media },
  @{ Name="Live Wave Test mirrors live EQ and output settings while remaining volume-bounded"; Pattern='(?s)(?=.*setEqualizerEnabled.*m_testPlayer)(?=.*setEqualizerBand.*m_testPlayer)(?=.*setEqualizerPreamp.*m_testPlayer)(?=.*setSubBassBoost.*m_testPlayer)(?=.*resetEqualizer.*m_testPlayer)(?=.*setVolume.*m_testPlayer)(?=.*reapplyAudioOutputDevice.*m_testPlayer)'; Text=$media },
  @{ Name="Live Wave Test uses the auxiliary player without opening its WAV as main media"; Pattern='(?s)(?=.*void MainWindow::playEqualizerTestSignal.*playAuxiliaryTestAudio\(testPath,m_currentVolume\))(?=.*void MainWindow::openFile.*cleanupEqualizerTestSignal)'; Text=$main },
  @{ Name="Live Wave Test stops cleanly when the user stops playback or changes media"; Pattern='(?s)(?=.*void MainWindow::openFile.*cleanupEqualizerTestSignal)(?=.*void MainWindow::playEqualizerTestSignal.*cleanupEqualizerTestSignal)(?=.*connect\(stop,&QPushButton::clicked,this,\[this\].*cleanupEqualizerTestSignal)'; Text=$main },
  @{ Name="Mini-player Stop explicitly cancels and cleans the auxiliary Live Wave Test"; Pattern='connect\(stop,&QPushButton::clicked,this,\[this\].*m_media->stop\(\).*m_eqTestSignalActive.*cleanupEqualizerTestSignal'; Text=$main },
  @{ Name="MediaController releases the auxiliary player on destruction, main media replacement and Stop"; Pattern='(?s)MediaController::~MediaController\(\).*stopAuxiliaryTestAudio\(\).*bool MediaController::open\(.*stopAuxiliaryTestAudio\(\).*void MediaController::stop\(\).*stopAuxiliaryTestAudio\(\)'; Text=$media },
  @{ Name="Equalizer Bypass disables native processing and choosing a preset re-enables it"; Pattern='(?s)QCheckBox\(tr\("Bypass"\).*setEqualizerEnabled\(!bypass->isChecked\(\)\).*audio/equalizerEnabled.*bypass->setChecked\(false\)'; Text=$main },
  @{ Name="Spectrum visualizer toggles stay synchronized across Equalizer and Settings pages"; Pattern='(?s)(?=.*void MainWindow::setSpectrumVisualizerEnabled\(bool enabled\).*m_media->setVisualizerEnabled\(enabled\).*audio/visualizerEnabled.*QSignalBlocker)(?=.*m_visualizerToggles\.append\(viz\).*connect\(viz,&QCheckBox::toggled,this,&MainWindow::setSpectrumVisualizerEnabled\))(?=.*m_visualizerToggles\.append\(visualizerBox\).*connect\(visualizerBox,&QCheckBox::toggled,this,&MainWindow::setSpectrumVisualizerEnabled\))'; Text=$main },
  @{ Name="Built-in equalizer presets reset preamp"; Pattern='(?s)setEqualizerPreamp\(0\.0f\).*audio/eqPreamp.*setEqualizerBand'; Text=$main },
  @{ Name="libVLC equalizer preamp API is used"; Pattern='libvlc_audio_equalizer_set_preamp'; Text=$media },
  @{ Name="Custom EQ presets retain preamp and bands"; Pattern='(?s)audio/customEqPresets.*preamp.*bands'; Text=$main },
  @{ Name="Persistent playlist shuffle preference"; Pattern='playlist/shuffle'; Text=$main },
  @{ Name="Randomized next-item selection"; Pattern='QRandomGenerator::global\(\)->bounded'; Text=$main },
  @{ Name="Shuffle advances to a different queue item"; Pattern='m_shufflePlaylist&&m_playlistPaths.size\(\)>1'; Text=$main },
  @{ Name="Companion accent colour is persisted"; Pattern='appearance/customAccentCompanion'; Text=$main },
  @{ Name="Secondary background surface colour is persisted"; Pattern='appearance/customBackgroundSurface'; Text=$main },
  @{ Name="Motion animation supports full subtle and off modes"; Pattern='appearance/motion'; Text=$main },
  @{ Name="Motion mode powers native animated waveform seek sliders"; Pattern='class WaveSeekSlider'; Text=$main },
  @{ Name="UI click sound has a saved user toggle"; Pattern='appearance/uiClickSound'; Text=$main },
  @{ Name="UI click feedback uses native byte-buffer audio playback without wide-string pointer conversion"; Pattern='PlaySoundA\(reinterpret_cast<LPCSTR>\(wave.constData\(\)\),nullptr,SND_MEMORY'; Text=$main },
  @{ Name="Sub-bass boost is persisted"; Pattern='audio/subBassBoostDb'; Text=$main },
  @{ Name="Sub-bass boost modifies the native 50 Hz DSP band and retains the VLC fallback mapping"; Pattern='(?s)m_equalizerBaseBands\.value\(2,0\.0f\).*m_audioDsp\.setBandGain\(2.*m_subBassBoostDb.*m_equalizerBaseBands\.value\(0,0\.0f\)'; Text=$media },
  @{ Name="Pitch preservation preference selects VLC audio time stretch"; Pattern=':audio-time-stretch.*:no-audio-time-stretch'; Text=$media },
  @{ Name="Pitch preservation setting is saved"; Pattern='audio/preservePitch'; Text=$main },
  @{ Name="Video brightness uses libVLC adjustment API"; Pattern='libvlc_video_set_adjust_float'; Text=$media },
  @{ Name="Video player supports horizontal seek gestures"; Pattern='m_gestureMode==QStringLiteral\("seek"\)'; Text=$main },
  @{ Name="Video player supports brightness and volume swipes"; Pattern='(?s)m_gestureMode==QStringLiteral\("volume"\).*m_gestureMode==QStringLiteral\("brightness"\)'; Text=$main },
  @{ Name="Video player wheel gesture changes volume"; Pattern='(?s)QEvent::Wheel.*setMasterVolume'; Text=$main },
  @{ Name="Video player displays a transient gesture HUD"; Pattern='showGestureHud\(const QString &message\)'; Text=$main },
  @{ Name="Player shortcuts include volume mute and brightness"; Pattern='(?s)Ctrl\+Up.*Ctrl\+Down.*Qt::Key_M.*Qt::Key_E.*Qt::Key_G'; Text=$main },
  @{ Name="Accent hue harmony generates a saved custom colour pair"; Pattern='(?s)QColor::fromHsv.*appearance/customAccentCompanion'; Text=$main },
  @{ Name="Background hue harmony generates a saved gradient pair"; Pattern='appearance/backgroundHue.*appearance/customBackgroundSurface'; Text=$main },
  @{ Name="Custom background pair is rendered as a Qt linear gradient"; Pattern='qlineargradient\(x1:0,y1:0,x2:1,y2:1'; Text=$main },
  @{ Name="Remember recent media preference gates history writes"; Pattern='(?s)privacy/rememberRecent.*m_library\.addToHistory'; Text=$main },
  @{ Name="Profile activity clear removes history favourites and play counts"; Pattern='clearPersonalActivity'; Text=(Get-Content (Join-Path $SourceRoot "src/LibraryStore.cpp") -Raw) },
  @{ Name="Privacy settings warn that source media is not deleted"; Pattern='Your Library files and original media will not be deleted'; Text=$main },
  @{ Name="Storage summary measures app-owned data only"; Pattern='QStandardPaths::AppDataLocation.*QDirIterator'; Text=$main },
  @{ Name="Main transport exposes ten-second backward and forward seek"; Pattern='barBack10.*barForward10'; Text=$main },
  @{ Name="Mini player exposes previous next and ten-second seek"; Pattern='auto \*previous=.*auto \*next='; Text=$main },
  @{ Name="Mini player volume stays synchronized and is unregistered on close"; Pattern='(?s)m_volumeSliders\.append\(miniVolume\).*m_volumeSliders\.removeAll\(miniVolume\)'; Text=$main },
  @{ Name="Native desktop shell places pages beside a profile-scoped Recent Played rail"; Pattern='(?s)contentRowLayout->addWidget\(m_pages,1\);.*contentRowLayout->addWidget\(wideRecentRail\);\s*wideRecentRail->setVisible\(width\(\)>=1280\);.*m_pageRefreshers\.append\(refreshWideRecent\)'; Text=$main },
  @{ Name="Native Recent Played rail lists profile history and supports clearing it"; Pattern='(?s)refreshWideRecent=.*m_library\.historyItems\(\).*m_pageRefreshers\.append\(refreshWideRecent\).*m_library\.clearHistory\(\)'; Text=$main },
  @{ Name="Native bottom mini-player is placed below main content and the wide Recent Played rail"; Pattern='(?s)appShellLayout->addWidget\(contentRow,1\);.*auto \*transport=new QToolBar\(tr\("Playback"\),appShell\);.*appShellLayout->addWidget\(transport\)'; Text=$main },
  @{ Name="Native bottom mini-player is not registered as a full-window QMainWindow toolbar"; Pattern='(?s)(?!.*addToolBar\(Qt::BottomToolBarArea,transport\)).*appShellLayout->addWidget\(transport\)'; Text=$main },
  @{ Name="Native Recent Played rail follows the 1280-pixel wide desktop breakpoint"; Pattern='(?s)rightRail->setVisible\(width\(\)>=1280\)'; Text=$main },
  @{ Name="Recent Played rail preserves Windows drive-letter paths and only parses HTTP(S) as URLs"; Pattern='(?s)mediaUrl\.isLocalFile\(\)\?mediaUrl\.toLocalFile\(\):\(\(mediaUrl\.scheme\(\)==QStringLiteral\("http"\)\|\|mediaUrl\.scheme\(\)==QStringLiteral\("https"\)\)\?mediaUrl\.path\(\):path\)'; Text=$main },
  @{ Name="Recent Played tooltips show safe display titles rather than raw stream URLs"; Pattern='(?s)auto \*item=new QListWidgetItem\(title,rightRecent\);\s*item->setToolTip\(title\);\s*item->setData\(Qt::UserRole,path\)'; Text=$main },
  @{ Name="Mini player exposes favourite shuffle repeat equalizer queue and persistent always-on-top controls"; Pattern='(?s)void MainWindow::openMiniPlayer.*miniPlayerAlwaysOnTop.*auto \*moreControls.*favouriteAction.*aboutToShow.*QSignalBlocker.*shuffleAction.*repeatAction.*m_shufflePlaylist.*m_repeatPlaylist.*equalizerAction.*queueAction.*pipAction.*QSettings\(\)\.setValue\(QStringLiteral\("window/miniPlayerAlwaysOnTop"\)'; Text=$main },
  @{ Name="Native video surface is hosted inside a clipped viewport"; Pattern='(?s)m_videoViewport=new QWidget\(root\).*m_videoSurface=new QWidget\(m_videoViewport\)'; Text=$main },
  @{ Name="Independent four-edge stretch values are loaded and clamped"; Pattern='(?s)video/stretch/t.*video/stretch/b.*video/stretch/l.*video/stretch/r'; Text=$main },
  @{ Name="Four-edge transform changes native video surface geometry"; Pattern='m_videoSurface->setGeometry\(geometry\)'; Text=$main },
  @{ Name="Four-edge stretch panel supports 0.1 percent precision"; Pattern='slider->setRange\(-500,1000\).*slider->setSingleStep\(1\)'; Text=$main },
  @{ Name="Four-edge reset restores zoom and every edge"; Pattern='video/stretch/.*zoom->setValue\(0\).*applyVideoTransform'; Text=$main },
  @{ Name="Gesture coordinates are mapped to the clipped video viewport"; Pattern='mapTo\(m_videoViewport'; Text=$main },
  @{ Name="Zoom changes use the native viewport transform"; Pattern='(?s)void MainWindow::applyVideoZoom\(int value\).*applyVideoTransform'; Text=$main },
  @{ Name="MainWindow delegates video geometry to the tested transform helper"; Pattern='VideoViewportTransform::geometry'; Text=$main },
  @{ Name="Video viewport transform clamps zoom and four independent edges"; Pattern='(?s)qBound<qreal>\(0.5.*qBound<qreal>\(-50.0'; Text=$videoTransform },
  @{ Name="Video viewport transform prevents zero-sized geometry"; Pattern='(?s)viewport.width\(\) <= 0.*return \{\}'; Text=$videoTransform },
  @{ Name="Video viewport transform tests cover zoom edges clamping and empty bounds"; Pattern='(?s)default fit.*2x zoom.*left-edge stretch.*asymmetric horizontal stretch.*clamped.*empty viewport'; Text=$videoTransformTests },
  @{ Name="Video viewport transform regression test is registered in CTest"; Pattern='(?s)VideoViewportTransformTests.*add_test\(NAME VideoViewportTransformTests'; Text=$cmake },
  @{ Name="Native audio DSP defines exactly twenty peaking EQ bands across 20 Hz to 20 kHz"; Pattern='(?s)BandCount = 20.*20\.0f, 31\.5f.*18000\.0f, 20000\.0f.*setBandGain.*setPreamp.*void process'; Text=$dsp },
  @{ Name="Native 20-band DSP calculates a 4096-sample FFT and exposes sixty-four logarithmic spectrum bins"; Pattern='(?s)BandCount = 20.*SpectrumCount = 64.*FftSize = 4096.*Spectrum = std::array<float, SpectrumCount>.*calculateSpectrum.*logRange.*m_smoothedSpectrum\[band\]'; Text=$dsp },
  @{ Name="Native 20-band DSP regression test is registered with CTest"; Pattern='(?s)AudioDspProcessorTests.*add_test\(NAME AudioDspProcessorTests COMMAND AudioDspProcessorTests\)'; Text=$cmake },
  @{ Name="Qt Multimedia is linked for the native PCM output sink"; Pattern='(?s)find_package\(Qt6 6\.5 REQUIRED COMPONENTS.*Multimedia.*Qt6::Multimedia'; Text=$cmake },
  @{ Name="Windows CI installs the Qt Multimedia module"; Pattern='(?s)install-qt-action@v4.*modules: qtmultimedia'; Text=$workflow },
  @{ Name="Qt Multimedia backend plugin is staged and required by installer and portable packages"; Pattern='(?s)multimediaPluginDirectory.*multimediaPluginCount.*Qt Multimedia audio backend plugin is missing.*plugins/multimedia.*plugins/multimedia'; Text=$workflow },
  @{ Name="Native audio output sink enumerates devices and starts a Qt audio sink with stable LibVLC float PCM"; Pattern='(?s)QMediaDevices::audioOutputs.*QAudioFormat::Float.*QAudioFormat::Int16.*QAudioSink.*start\(&m_ring\)'; Text=$audioOutput },
  @{ Name="Native audio output uses a bounded thread-safe PCM ring buffer with partial sequential reads"; Pattern='(?s)class AudioPcmRingBuffer.*QIODevice::ReadOnly.*void enqueue.*bytesAvailable.*readData.*return static_cast<qint64>\(available\)'; Text=$ringBuffer },
  @{ Name="LibVLC callback input remains FL32 when audio devices use Float or Int16 output"; Pattern='vlcSampleFormat\(\) const noexcept \{ return "FL32"; \}'; Text=$audioOutputHeader },
  @{ Name="LibVLC decoded audio is routed through the native 20-band PCM DSP callback"; Pattern='(?s)libvlc_audio_set_callbacks.*libvlc_audio_set_format.*audioPlayCallback.*m_audioDsp\.process.*writeFloatSamples'; Text=$media },
  @{ Name="Custom audio output exposes twenty actual DSP bands and the fallback keeps ten VLC bands"; Pattern='(?s)m_customAudioOutputEnabled.*AudioDspProcessor::BandCount.*libvlc_audio_equalizer_get_band_count.*nativeNames.*vlcNames'; Text=$media },
  @{ Name="Equalizer page selects the native 20-band engine when Qt audio output is available"; Pattern='(?s)hasTwentyBandAudioEngine.*Open 20-band Equalizer.*Open 10-band VLC fallback Equalizer'; Text=$main },
  @{ Name="Equalizer page exposes the live FFT spectrum widget and audio signal"; Pattern='(?s)class SpectrumAnalyzerWidget.*setNativeFftSupported.*Open 20-band Equalizer.*m_media,&MediaController::spectrumFrameReady.*spectrum->setLevels'; Text=$main },
  @{ Name="Native spectrum analyzer renders the decoded FFT levels as a smooth gradient waveform, not replacement bar meters"; Pattern='(?s)class SpectrumAnalyzerWidget.*QPainterPath wave.*QLinearGradient lineGradient.*drawPath\(wave\).*LIVE FFT'; Text=$main },
  @{ Name="Legacy 10-band settings and custom presets migrate to twenty native bands"; Pattern='(?s)const int anchors\[10\]=\{2,4,6,7,8,10,12,16,17,18\}.*audio/eq/19.*bands\.size\(\)==10&&sliders\.size\(\)==20'; Text=$main },
  @{ Name="Spectrum visualizer toggles synchronize with the live FFT analyzer"; Pattern='(?s)void MainWindow::setSpectrumVisualizerEnabled.*m_spectrumWidget->setActive\(enabled\).*m_visualizerToggles'; Text=$main },
  @{ Name="Native audio PCM ring buffer regression target is registered with CTest"; Pattern='(?s)AudioPcmRingBufferTests.*add_test\(NAME AudioPcmRingBufferTests COMMAND AudioPcmRingBufferTests\)'; Text=$cmake },
  @{ Name="Native audio PCM ring buffer tests cover ordered reads and bounded overflow"; Pattern='(?s)Audio ring buffer did not preserve partial sequential PCM reads.*overflow did not retain the newest.*returned bytes after it was drained'; Text=$audioRingTests },
  @{ Name="Native DSP regression tests cover gain response bypass and logarithmic 64-bin FFT mapping"; Pattern='(?s)sixty-four independent spectrum bins.*twenty-band DSP changes the signal.*bypass leaves PCM unchanged.*expected logarithmic spectrum bin'; Text=$audioDspTests },
  @{ Name="Saved 20-band EQ gains and preamp restore automatically during media controller startup"; Pattern='(?s)audio/eq/19.*m_audioDsp\.setBandGain.*audio/eqPreamp.*audio/equalizerEnabled.*m_audioDsp\.setEnabled'; Text=$media },
  @{ Name="Native stereo balance DSP clamps pan and applies independent left/right channel gains"; Pattern='(?s)setStereoBalance.*std::clamp\(balance, -1\.0f, 1\.0f\).*leftBalanceGain.*rightBalanceGain.*value \*= leftBalanceGain.*value \*= rightBalanceGain'; Text=$dsp },
  @{ Name="Native stereo balance controller restores and applies the persisted value"; Pattern='(?s)audio/stereoBalance.*m_audioDsp\.setStereoBalance\(m_stereoBalance\).*MediaController::setStereoBalance.*m_audioDsp\.setStereoBalance\(m_stereoBalance\)'; Text=$media },
  @{ Name="Music Settings stereo balance slider persists values and is disabled for the ten-band fallback"; Pattern='(?s)Stereo Balance.*balanceSlider->setRange\(-100,100\).*audio/stereoBalance.*balanceSlider->setEnabled\(m_media&&m_media->hasTwentyBandAudioEngine\(\)\)'; Text=$main },
  @{ Name="Stereo balance regression tests cover centre, both extremes, clamping and mono input"; Pattern='(?s)centre stereo balance leaves both channels unchanged.*full-right balance mutes only the left channel.*full-left balance mutes only the right channel.*stereo balance clamps to the supported range.*stereo balance leaves mono audio unchanged'; Text=$audioDspTests }
  @{ Name="Online album artwork lookup is opt-in and persisted in Music Settings"; Pattern='(?s)onlineArtworkBox.*music/onlineAlbumArt.*false.*onlineAlbumArt.*toggled'; Text=$main },
  @{ Name="Online album artwork fallback runs only after local sidecar and embedded artwork paths"; Pattern='(?s)if\(!sidecarArtworkLoaded\).*loadEmbeddedArtwork\(location,3\).*3800.*lookupOnlineAlbumArtwork\(location\)'; Text=$main },
  @{ Name="Online album artwork search uses local title and artist tags with filename fallback"; Pattern='(?s)lookupOnlineAlbumArtwork.*MediaTagReader::readLocalFile.*tags\.title.*completeBaseName.*tags\.artist.*itunes\.apple\.com/search'; Text=$main },
  @{ Name="Online album artwork metadata request is HTTPS-only, redirect-blocked and size/time bounded"; Pattern='(?s)itunes\.apple\.com/search.*ManualRedirectPolicy.*setTransferTimeout\(10000\).*512\*1024'; Text=$main },
  @{ Name="Online album artwork image accepts only HTTPS Apple CDN responses and bounded image decoding"; Pattern='(?s)mzstatic\.com.*ManualRedirectPolicy.*2\*1024\*1024.*image/.*boundedImageIcon'; Text=$main }

  @{ Name="Now Playing checks common same-name JPG JPEG PNG and WebP artwork before online fallback"; Pattern='(?s)QStringList artworkCandidates.*base.*\.jpg.*\.jpeg.*\.png.*\.webp.*cover\.jpg.*cover\.jpeg.*cover\.png.*cover\.webp.*folder\.jpg.*folder\.jpeg.*folder\.png.*folder\.webp.*front\.jpg.*front\.jpeg.*front\.png.*front\.webp'; Text=$main }

  @{ Name="Online artwork selects a title-and-artist-matching iTunes result and rejects credentialed or nonstandard-port CDN URLs"; Pattern='(?s)limit.*5.*expectedTitle.*expectedArtist.*trackName.*artistName.*titleMatches.*artistMatches.*imageUrl\.userInfo\(\).*imageUrl\.port\(\).*imageUrl\.fragment\(\)'; Text=$main }

  @{ Name="Enabling online album artwork during playback schedules lookup for the current missing-cover track"; Pattern='(?s)onlineArtworkBox.*toggled,this,\[this\].*if\(enabled.*m_currentMediaLocation.*QTimer::singleShot\(3800.*lookupOnlineAlbumArtwork\(location\)'; Text=$main }

  @{ Name="Online artwork validates final CDN response credentials port and fragment as well as its hostname"; Pattern='(?s)const QUrl finalUrl.*trustedImage.*finalUrl\.userInfo\(\).*finalUrl\.port\(\).*finalUrl\.fragment\(\)'; Text=$main }

  @{ Name="Spectrum gradient uses the widget bounds center instead of an undefined coordinate"; Pattern='QLinearGradient lineGradient\(area\.left\(\),area\.center\(\)\.y\(\),area\.right\(\),area\.center\(\)\.y\(\)\)'; Text=$main }

)
$failed = @()
foreach ($check in $checks) {
  if ($check.Text -notmatch $check.Pattern) { $failed += $check.Name; Write-Error "Missing feature contract: $($check.Name)" }
  else { Write-Host "PASS: $($check.Name)" }
}
if ($failed.Count -gt 0) { throw "$($failed.Count) native feature contract checks failed." }
$acceptancePath = Join-Path $SourceRoot "scripts/Invoke-Windows11Acceptance.ps1"
$acceptanceTokens = $null
$acceptanceParseErrors = $null
[void][System.Management.Automation.Language.Parser]::ParseFile($acceptancePath, [ref]$acceptanceTokens, [ref]$acceptanceParseErrors)
if ($acceptanceParseErrors.Count -gt 0) { throw "Windows 11 acceptance script has PowerShell syntax errors: $($acceptanceParseErrors -join "; ")" }
Write-Host "PASS: Windows 11 acceptance script parses with PowerShell."
$acceptanceContent = Get-Content $acceptancePath -Raw
$requiredAcceptanceIds = @(
  "HOME-00", "ARTWORK-01", "ARTWORK-02", "HOME-02", "LIB-11", "SEARCH-10", "SEARCH-11", "SETTINGS-RESPONSIVE-01", "NETWORK-UI-RESPONSIVE-01", "APP-PLUGIN-DIRS-01", "PLAYLIST-17",
  "AUDIO-01", "EQ-01", "MUSIC-03", "MUSIC-04", "MUSIC-05", "IPTV-M3U-01",
  "IPTV-01", "IPTV-02", "CC-01", "EPG-01", "YT-01", "LYRICS-01",
  "VIDEO-01", "PLAYER-01", "PLAYER-02", "PLAYER-03", "VIDEO-EDGE-01",
  "VIDEO-FIT-01", "HEVC-01", "AUDIO-02", "PROFILE-01", "PRIVACY-01",
  "SETTINGS-UI-04", "PROFILE-UI-03", "DIAG-01", "WIN11-01", "PACKAGE-01", "SIGN-01"
)
foreach ($testId in $requiredAcceptanceIds) {
  $escapedId = [regex]::Escape($testId)
  $idPattern = 'Id\s*=\s*["' + "'" + ']' + $escapedId + '["' + "'" + ']'
  if ($acceptanceContent -notmatch $idPattern) {
    throw "Windows 11 acceptance checklist is missing required test ID: $testId"
  }
}
if ($requiredAcceptanceIds.Count -ne 39 -or $acceptanceContent -notmatch 'total = \$results\.Count') {
  throw "Windows 11 acceptance checklist/report does not contain all 39 required checks and total count."
}
Write-Host "PASS: Windows 11 acceptance checklist contains all 39 required test IDs."
$pluginStagePath = Join-Path $SourceRoot "scripts/Stage-VlcPluginAllowlist.ps1"
$pluginStageTokens = $null
$pluginStageParseErrors = $null
[void][System.Management.Automation.Language.Parser]::ParseFile($pluginStagePath, [ref]$pluginStageTokens, [ref]$pluginStageParseErrors)
if ($pluginStageParseErrors.Count -gt 0) { throw "VLC plugin staging script has PowerShell syntax errors: $($pluginStageParseErrors -join "; ")" }
Write-Host "PASS: VLC plugin staging script parses with PowerShell."
$runtimeStagePath = Join-Path $SourceRoot "scripts/Stage-VlcRuntimeDlls.ps1"
$runtimeStageTokens = $null
$runtimeStageParseErrors = $null
[void][System.Management.Automation.Language.Parser]::ParseFile($runtimeStagePath, [ref]$runtimeStageTokens, [ref]$runtimeStageParseErrors)
if ($runtimeStageParseErrors.Count -gt 0) { throw "VLC root runtime staging script has PowerShell syntax errors: $($runtimeStageParseErrors -join "; ")" }
$runtimeAllowlist = Get-Content (Join-Path $SourceRoot "VLC-RUNTIME-DLL-ALLOWLIST.json") -Raw | ConvertFrom-Json
$runtimeFiles = @($runtimeAllowlist.productionFiles)
$runtimeExpected = @("libvlc.dll","libvlccore.dll","D3Dcompiler_47.dll","opengl32sw.dll")
if ($runtimeFiles.Count -ne 4 -or (Compare-Object -ReferenceObject $runtimeExpected -DifferenceObject $runtimeFiles)) {
  throw "VLC root runtime allowlist must contain only libVLC core, D3D compiler and software OpenGL fallback DLLs."
}
if (@($runtimeAllowlist.excludedFiles) -notcontains "axvlc.dll") { throw "Legacy VLC ActiveX wrapper must remain excluded from native Qt packaging." }
Write-Host "PASS: VLC root runtime staging script parses and has an exact four-DLL allowlist."
$pluginAllowlistPath = Join-Path $SourceRoot "VLC-PLUGIN-ALLOWLIST.json"
$pluginAllowlist = Get-Content $pluginAllowlistPath -Raw | ConvertFrom-Json
$productionPluginCount = 0
$productionPluginNames = @()
foreach ($pluginGroup in $pluginAllowlist.productionPlugins.PSObject.Properties) {
  $groupPlugins = @($pluginGroup.Value)
  $productionPluginCount += $groupPlugins.Count
  $productionPluginNames += $groupPlugins
}
if ($productionPluginCount -ne 138) { throw "Expected 138 production-candidate VLC plugins; found $productionPluginCount." }
if ($productionPluginNames -match '(?i)libx264(?:10b)?_plugin\.dll|libx265_plugin\.dll|libfaad_plugin\.dll') {
  throw "Encoder/FAAD plugins marked as excluded are present in the production candidate allowlist."
}
Write-Host "PASS: VLC plugin candidate contains 138 production plugins and excludes x264/x265/FAAD modules."
$testOnlyPluginCount = 0
foreach ($testPluginGroup in $pluginAllowlist.testOnlyPlugins.PSObject.Properties) {
  $testOnlyPluginCount += @($testPluginGroup.Value).Count
}
if ($testOnlyPluginCount -ne 2) { throw "Expected exactly two CI-only VLC dummy output plugins; found $testOnlyPluginCount." }
if ($main -match '\b(homeStats|libraryCount|historyCount|favouriteCount)\b') { throw "Home must not add a separate Library/History/Favourites stats row absent from the original HTML Home." }
Write-Host "PASS: Home does not add an extra Library/History/Favourites stats row."
Write-Host "All native feature contract checks passed."
