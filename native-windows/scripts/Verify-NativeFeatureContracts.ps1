param(
  [Parameter(Mandatory=$true)][string]$SourceRoot
)
$ErrorActionPreference = "Stop"
$main = Get-Content (Join-Path $SourceRoot "src/MainWindow.cpp") -Raw
$header = Get-Content (Join-Path $SourceRoot "src/MainWindow.h") -Raw
$media = Get-Content (Join-Path $SourceRoot "src/MediaController.cpp") -Raw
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
  @{ Name="Software-only decode is passed to each new VLC media with no-hw-dec"; Pattern='(?s)if\(!m_hardwareDecodingEnabled\).*libvlc_media_add_option\(media,":no-hw-dec"\)'; Text=$media },
  @{ Name="LibVLC instance starts with persisted H.264 and HEVC hardware policy"; Pattern='(?s)QSettings decoderSettings.*video/h264DecodeMode.*video/hevcDecodeMode.*m_hardwareDecodingEnabled=!softwareOnly.*hw-dec.*no-hw-dec.*plugin-path=.*libvlc_new\(5,args\)'; Text=$media },
  @{ Name="Decoder setting tells user restart is needed for LibVLC instance policy"; Pattern='(?s)Restart Infinity Player after changing these preferences.*shared libVLC instance policy'; Text=$main },
  @{ Name="Settings has separate General and Video Decoder tabs"; Pattern='(?s)settingsTabs.*addTab\(generalSettingsPage,tr\("General"\)\).*addTab\(decoderSettingsPage,tr\("Video Decoder"\)\)'; Text=$main },
  @{ Name="Settings mirrors original General, Music and Profile tabs and retains Video Decoder"; Pattern='(?s)addTab\(generalSettingsPage,tr\("General"\)\).*addTab\(decoderSettingsPage,tr\("Video Decoder"\)\).*insertTab\(1,musicSettingsPage.*insertTab\(2,profileSettingsPage'; Text=$main },
  @{ Name="All native settings sections use dedicated vertical scroll containers"; Pattern='(?s)wrapSettingsPage\(generalSettingsPage.*settingsGeneralScroll.*wrapSettingsPage\(musicSettingsPage.*settingsMusicScroll.*wrapSettingsPage\(profileSettingsPage.*settingsProfileScroll.*wrapSettingsPage\(decoderSettingsPage.*settingsDecoderScroll'; Text=$main },
  @{ Name="IPTV and Online Video action rows reflow vertically on compact windows"; Pattern='(?s)iptvActionLayout.*onlineActionLayout.*findChildren<QBoxLayout.*iptvActionLayout.*contentWidth<1080.*QBoxLayout::TopToBottom.*findChildren<QBoxLayout.*onlineActionLayout.*contentWidth<1080.*QBoxLayout::TopToBottom'; Text=$main },
  @{ Name="Home feature cards and media artwork grids reflow on window resize"; Pattern='(?s)homeFeatureLayout.*compact.*QBoxLayout::TopToBottom.*mediaFilterLayout.*audioLibraryResults.*videoLibraryResults.*setGridSize'; Text=$main },
  @{ Name="IPTV channel browser filters the shared queue and opens the selected channel"; Pattern='(?s)iptvChannelProxy.*QSortFilterProxyModel.*setSourceModel\(m_playlist->model\(\)\).*iptvChannelBrowser.*mapToSource.*playPlaylistRow'; Text=$main },
  @{ Name="IPTV channel browser exports selected visible channels as an M3U playlist"; Pattern='(?s)Export selected.*setSelectionMode\(QAbstractItemView::ExtendedSelection\).*selectionModel\(\)->selectedRows\(\).*QSaveFile.*#EXTM3U.*mapToSource.*tvg-id.*stream\.flush\(\).*QTextStream::Ok.*file\.commit\(\)'; Text=$main },
  @{ Name="IPTV page exposes a separate XMLTV guide card and URL refresh"; Pattern='(?s)epgImportCard.*XMLTV feed URL.*Import / Refresh URL.*importXmltvEpgUrl'; Text=$main },
  @{ Name="Online Video imports YouTube playlists into the shared queue and profile-scoped saved video playlists"; Pattern='(?s)Import YouTube playlist.*resolveYouTubePlaylist.*m_library\.saveNamedPlaylist\(savedPlaylistName,true,savedEntries\)'; Text=$main },
  @{ Name="Synchronized lyrics visually distinguish the active cue from the next cue"; Pattern='(?s)activeLine.*nextLine.*font-size:19px.*font-size:14px'; Text=$main },
  @{ Name="Qt and VLC plugin directories stay separate"; Pattern='(?s)pluginDirectory.*vlc-plugins.*libvlc_new\(5,args\)'; Text=$media },
  @{ Name="VLC plugin audit scans the isolated VLC plugin directory"; Pattern='Join-Path \$runtimeRoot "vlc-plugins"'; Text=$vlcImportAudit },
  @{ Name="VLC plugin staging manifest records the real app-local vlc-plugins path"; Pattern='path = "vlc-plugins/" \+ \$entry'; Text=(Get-Content (Join-Path $SourceRoot "scripts/Stage-VlcPluginAllowlist.ps1") -Raw) },
  @{ Name="Installer and portable packages require both Qt and VLC plugin folders"; Pattern='(?s)"plugins","vlc-plugins".*"plugins","vlc-plugins"'; Text=$workflow },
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
  @{ Name="History and Favourites navigation entries"; Pattern='navigation->addItem\(tr\("History"\)\).*navigation->addItem\(tr\("Favourites"\)\)'; Text=$main },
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
  @{ Name="Dedicated Playlists navigation and page mapping"; Pattern='(?s)savedPlaylistsPage.*navigation->addItem\(tr\("Playlists"\)\).*pageMap\[\]=\{1,2,3,4,5,0,6,7,8,9,10,10,11,12\}'; Text=$main },
  @{ Name="Dedicated Playlists page supports queue actions"; Pattern='(?s)Saved Playlists.*Load.*Save current queue.*Rename.*Delete'; Text=$main },
  @{ Name="Dedicated Playlists page filters by type and name"; Pattern='(?s)savedPlaylistType.*savedPlaylistSearch.*savedPlaylistNames'; Text=$main },
  @{ Name="Profile-scoped audio/video playlist persistence"; Pattern='(?s)savedPlaylistNames.*saveNamedPlaylist.*deleteNamedPlaylist'; Text=(Get-Content (Join-Path $SourceRoot "src/LibraryStore.cpp") -Raw) },
  @{ Name="Custom equalizer presets persist across launches"; Pattern='(?s)audio/customEqPresets.*QJsonDocument\(customPresets\)'; Text=$main },
  @{ Name="Custom equalizer presets can be saved and deleted"; Pattern='Save preset.*Delete preset'; Text=$main },
  @{ Name="Custom equalizer preset count is bounded"; Pattern='customPresets\.size\(\)>=32'; Text=$main },
  @{ Name="Equalizer preamp uses libVLC and persists"; Pattern='setEqualizerPreamp.*audio/eqPreamp'; Text=$main },
  @{ Name="Equalizer preamp restores at startup"; Pattern='setEqualizerPreamp\(static_cast<float>\(saved\.value\(QStringLiteral\("audio/eqPreamp"\)'; Text=$main },
  @{ Name="Native equalizer displays a live draggable 10-band response curve connected to the actual sliders"; Pattern='(?s)class EqualizerCurveWidget.*setEditCallback.*mousePressEvent.*mouseMoveEvent.*drawPath\(response\).*void MainWindow::openEqualizer.*curve->setEditCallback.*sliders\.at\(index\)->setValue'; Text=$main },
  @{ Name="Equalizer dialog uses a scroll area so all controls remain reachable on short windows"; Pattern='(?s)void MainWindow::openEqualizer.*QScrollArea.*equalizerSettingsScroll.*setWidgetResizable\(true\).*scroll->setWidget\(content\).*dialogLayout->addWidget\(scroll\)'; Text=$main },
  @{ Name="Live Wave Test writes a bounded 20-frequency WAV and mixes it alongside the existing track"; Pattern='(?s)void MainWindow::playEqualizerTestSignal.*frequencies\{20\.0,31\.5,50\.0,80\.0.*20000\.0\}.*QDataStream.*QSaveFile.*playAuxiliaryTestAudio\(testPath,m_currentVolume\).*m_eqTestSignalTimer.*auxiliaryTestAudioFinished.*cleanupEqualizerTestSignal'; Text=$main },
  @{ Name="Live Wave Test auxiliary player uses the same libVLC instance and live EQ"; Pattern='(?s)playAuxiliaryTestAudio.*m_testPlayer=libvlc_media_player_new\(m_instance\).*libvlc_media_player_set_equalizer\(m_testPlayer,m_equalizer\).*libvlc_media_player_play\(m_testPlayer\).*reapplyAudioOutputDevice'; Text=$media },
param(
  [Parameter(Mandatory=$true)][string]$SourceRoot
)
$ErrorActionPreference = "Stop"
$main = Get-Content (Join-Path $SourceRoot "src/MainWindow.cpp") -Raw
$header = Get-Content (Join-Path $SourceRoot "src/MainWindow.h") -Raw
$media = Get-Content (Join-Path $SourceRoot "src/MediaController.cpp") -Raw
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
  @{ Name="Software-only decode is passed to each new VLC media with no-hw-dec"; Pattern='(?s)if\(!m_hardwareDecodingEnabled\).*libvlc_media_add_option\(media,":no-hw-dec"\)'; Text=$media },
  @{ Name="LibVLC instance starts with persisted H.264 and HEVC hardware policy"; Pattern='(?s)QSettings decoderSettings.*video/h264DecodeMode.*video/hevcDecodeMode.*m_hardwareDecodingEnabled=!softwareOnly.*hw-dec.*no-hw-dec.*plugin-path=.*libvlc_new\(5,args\)'; Text=$media },
  @{ Name="Decoder setting tells user restart is needed for LibVLC instance policy"; Pattern='(?s)Restart Infinity Player after changing these preferences.*shared libVLC instance policy'; Text=$main },
  @{ Name="Settings has separate General and Video Decoder tabs"; Pattern='(?s)settingsTabs.*addTab\(generalSettingsPage,tr\("General"\)\).*addTab\(decoderSettingsPage,tr\("Video Decoder"\)\)'; Text=$main },
  @{ Name="Settings mirrors original General, Music and Profile tabs and retains Video Decoder"; Pattern='(?s)addTab\(generalSettingsPage,tr\("General"\)\).*addTab\(decoderSettingsPage,tr\("Video Decoder"\)\).*insertTab\(1,musicSettingsPage.*insertTab\(2,profileSettingsPage'; Text=$main },
  @{ Name="All native settings sections use dedicated vertical scroll containers"; Pattern='(?s)wrapSettingsPage\(generalSettingsPage.*settingsGeneralScroll.*wrapSettingsPage\(musicSettingsPage.*settingsMusicScroll.*wrapSettingsPage\(profileSettingsPage.*settingsProfileScroll.*wrapSettingsPage\(decoderSettingsPage.*settingsDecoderScroll'; Text=$main },
  @{ Name="IPTV and Online Video action rows reflow vertically on compact windows"; Pattern='(?s)iptvActionLayout.*onlineActionLayout.*findChildren<QBoxLayout.*iptvActionLayout.*contentWidth<1080.*QBoxLayout::TopToBottom.*findChildren<QBoxLayout.*onlineActionLayout.*contentWidth<1080.*QBoxLayout::TopToBottom'; Text=$main },
  @{ Name="Home feature cards and media artwork grids reflow on window resize"; Pattern='(?s)homeFeatureLayout.*compact.*QBoxLayout::TopToBottom.*mediaFilterLayout.*audioLibraryResults.*videoLibraryResults.*setGridSize'; Text=$main },
  @{ Name="IPTV channel browser filters the shared queue and opens the selected channel"; Pattern='(?s)iptvChannelProxy.*QSortFilterProxyModel.*setSourceModel\(m_playlist->model\(\)\).*iptvChannelBrowser.*mapToSource.*playPlaylistRow'; Text=$main },
  @{ Name="IPTV channel browser exports selected visible channels as an M3U playlist"; Pattern='(?s)Export selected.*setSelectionMode\(QAbstractItemView::ExtendedSelection\).*selectionModel\(\)->selectedRows\(\).*QSaveFile.*#EXTM3U.*mapToSource.*tvg-id.*stream\.flush\(\).*QTextStream::Ok.*file\.commit\(\)'; Text=$main },
  @{ Name="IPTV page exposes a separate XMLTV guide card and URL refresh"; Pattern='(?s)epgImportCard.*XMLTV feed URL.*Import / Refresh URL.*importXmltvEpgUrl'; Text=$main },
  @{ Name="Online Video imports YouTube playlists into the shared queue and profile-scoped saved video playlists"; Pattern='(?s)Import YouTube playlist.*resolveYouTubePlaylist.*m_library\.saveNamedPlaylist\(savedPlaylistName,true,savedEntries\)'; Text=$main },
  @{ Name="Synchronized lyrics visually distinguish the active cue from the next cue"; Pattern='(?s)activeLine.*nextLine.*font-size:19px.*font-size:14px'; Text=$main },
  @{ Name="Qt and VLC plugin directories stay separate"; Pattern='(?s)pluginDirectory.*vlc-plugins.*libvlc_new\(5,args\)'; Text=$media },
  @{ Name="VLC plugin audit scans the isolated VLC plugin directory"; Pattern='Join-Path \$runtimeRoot "vlc-plugins"'; Text=$vlcImportAudit },
  @{ Name="VLC plugin staging manifest records the real app-local vlc-plugins path"; Pattern='path = "vlc-plugins/" \+ \$entry'; Text=(Get-Content (Join-Path $SourceRoot "scripts/Stage-VlcPluginAllowlist.ps1") -Raw) },
  @{ Name="Installer and portable packages require both Qt and VLC plugin folders"; Pattern='(?s)"plugins","vlc-plugins".*"plugins","vlc-plugins"'; Text=$workflow },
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
  @{ Name="History and Favourites navigation entries"; Pattern='navigation->addItem\(tr\("History"\)\).*navigation->addItem\(tr\("Favourites"\)\)'; Text=$main },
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
  @{ Name="Dedicated Playlists navigation and page mapping"; Pattern='(?s)savedPlaylistsPage.*navigation->addItem\(tr\("Playlists"\)\).*pageMap\[\]=\{1,2,3,4,5,0,6,7,8,9,10,10,11,12\}'; Text=$main },
  @{ Name="Dedicated Playlists page supports queue actions"; Pattern='(?s)Saved Playlists.*Load.*Save current queue.*Rename.*Delete'; Text=$main },
  @{ Name="Dedicated Playlists page filters by type and name"; Pattern='(?s)savedPlaylistType.*savedPlaylistSearch.*savedPlaylistNames'; Text=$main },
  @{ Name="Profile-scoped audio/video playlist persistence"; Pattern='(?s)savedPlaylistNames.*saveNamedPlaylist.*deleteNamedPlaylist'; Text=(Get-Content (Join-Path $SourceRoot "src/LibraryStore.cpp") -Raw) },
  @{ Name="Custom equalizer presets persist across launches"; Pattern='(?s)audio/customEqPresets.*QJsonDocument\(customPresets\)'; Text=$main },
  @{ Name="Custom equalizer presets can be saved and deleted"; Pattern='Save preset.*Delete preset'; Text=$main },
  @{ Name="Custom equalizer preset count is bounded"; Pattern='customPresets\.size\(\)>=32'; Text=$main },
  @{ Name="Equalizer preamp uses libVLC and persists"; Pattern='setEqualizerPreamp.*audio/eqPreamp'; Text=$main },
  @{ Name="Equalizer preamp restores at startup"; Pattern='setEqualizerPreamp\(static_cast<float>\(saved\.value\(QStringLiteral\("audio/eqPreamp"\)'; Text=$main },
  @{ Name="Native equalizer displays a live draggable 10-band response curve connected to the actual sliders"; Pattern='(?s)class EqualizerCurveWidget.*setEditCallback.*mousePressEvent.*mouseMoveEvent.*drawPath\(response\).*void MainWindow::openEqualizer.*curve->setEditCallback.*sliders\.at\(index\)->setValue'; Text=$main },
  @{ Name="Equalizer dialog uses a scroll area so all controls remain reachable on short windows"; Pattern='(?s)void MainWindow::openEqualizer.*QScrollArea.*equalizerSettingsScroll.*setWidgetResizable\(true\).*scroll->setWidget\(content\).*dialogLayout->addWidget\(scroll\)'; Text=$main },
  @{ Name="Live Wave Test writes a bounded 20-frequency WAV and mixes it alongside the existing track"; Pattern='(?s)void MainWindow::playEqualizerTestSignal.*frequencies\{20\.0,31\.5,50\.0,80\.0.*20000\.0\}.*QDataStream.*QSaveFile.*playAuxiliaryTestAudio\(testPath,m_currentVolume\).*m_eqTestSignalTimer.*auxiliaryTestAudioFinished.*cleanupEqualizerTestSignal'; Text=$main },
  @{ Name="Live Wave Test auxiliary player uses the same libVLC instance and live EQ"; Pattern='(?s)playAuxiliaryTestAudio.*m_testPlayer=libvlc_media_player_new\(m_instance\).*libvlc_media_player_set_equalizer\(m_testPlayer,m_equalizer\).*libvlc_media_player_play\(m_testPlayer\).*reapplyAudioOutputDevice'; Text=$media },
  @{ Name="Equalizer Bypass disables native processing and choosing a preset re-enables it"; Pattern='(?s)QCheckBox\(tr\("Bypass"\).*setEqualizerEnabled\(!bypass->isChecked\(\)\).*audio/equalizerEnabled.*bypass->setChecked\(false\)'; Text=$main },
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
  @{ Name="Sub-bass boost modifies the libVLC 60 Hz equalizer band"; Pattern='m_equalizerBaseBands\[0\].*m_subBassBoostDb'; Text=$media },
  @{ Name="Pitch preservation preference selects VLC audio time stretch"; Pattern='--audio-time-stretch'; Text=$media },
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
  @{ Name="Video viewport transform regression test is registered in CTest"; Pattern='(?s)VideoViewportTransformTests.*add_test\(NAME VideoViewportTransformTests'; Text=$cmake }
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
  "HOME-00", "ARTWORK-01", "HOME-02", "LIB-11", "SEARCH-10", "SEARCH-11", "SETTINGS-RESPONSIVE-01", "NETWORK-UI-RESPONSIVE-01", "APP-PLUGIN-DIRS-01", "PLAYLIST-17",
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
if ($requiredAcceptanceIds.Count -ne 38 -or $acceptanceContent -notmatch 'total = \$results\.Count') {
  throw "Windows 11 acceptance checklist/report does not contain all 38 required checks and total count."
}
Write-Host "PASS: Windows 11 acceptance checklist contains all 38 required test IDs."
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
$mediaControllerPath = Join-Path $SourceRoot "src/MediaController.cpp"
$mediaControllerContent = Get-Content $mediaControllerPath -Raw
if ($mediaControllerContent -notmatch '--plugin-path=%1' -or $mediaControllerContent -notmatch 'vlc-plugins' -or $mediaControllerContent -notmatch 'libvlc_new\(5,args\)') {
  throw "Native libVLC startup must bind to the application-local plugins directory."
}
$workflowPath = Join-Path (Split-Path $SourceRoot -Parent) ".github/workflows/native-windows.yml"
$workflowContent = Get-Content $workflowPath -Raw
if ($workflowContent -notmatch 'Stage-VlcPluginAllowlist\.ps1' -or $workflowContent -notmatch 'build/Release/vlc-plugins' -or
    $workflowContent -notmatch 'Stage-VlcRuntimeDlls\.ps1' -or
    $workflowContent.IndexOf('Remove CI-only VLC output plugins before packaging') -lt 0 -or
    $workflowContent.IndexOf('Remove CI-only VLC output plugins before packaging') -gt $workflowContent.IndexOf('Generate dependency inventory and package notices')) {
  throw "Native Windows workflow must stage the candidate, then remove CI-only output plugins before dependency inventory and packaging."
}
Write-Host "PASS: Native VLC plugin path, CI-only outputs and production restaging are wired."
$vlcImportAuditPath = Join-Path $SourceRoot "scripts/Audit-VlcPluginImports.ps1"
$vlcAuditTokens = $null
$vlcAuditParseErrors = $null
[void][System.Management.Automation.Language.Parser]::ParseFile($vlcImportAuditPath, [ref]$vlcAuditTokens, [ref]$vlcAuditParseErrors)
if ($vlcAuditParseErrors.Count -gt 0) { throw "VLC dependency audit script has PowerShell syntax errors: $($vlcAuditParseErrors -join "; ")" }
Write-Host "PASS: VLC dependency audit script parses with PowerShell."
if ($main -match '\b(homeStats|libraryCount|historyCount|favouriteCount)\b') { throw "Home must not add a separate Library/History/Favourites stats row absent from the original HTML Home." }
Write-Host "PASS: Home does not add an extra Library/History/Favourites stats row."
Write-Host "All native feature contract checks passed."
; Text=$main },
  @{ Name="Equalizer Bypass disables native processing and choosing a preset re-enables it"; Pattern='(?s)QCheckBox\(tr\("Bypass"\).*setEqualizerEnabled\(!bypass->isChecked\(\)\).*audio/equalizerEnabled.*bypass->setChecked\(false\)'; Text=$main },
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
  @{ Name="Sub-bass boost modifies the libVLC 60 Hz equalizer band"; Pattern='m_equalizerBaseBands\[0\].*m_subBassBoostDb'; Text=$media },
  @{ Name="Pitch preservation preference selects VLC audio time stretch"; Pattern='--audio-time-stretch'; Text=$media },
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
  @{ Name="Video viewport transform regression test is registered in CTest"; Pattern='(?s)VideoViewportTransformTests.*add_test\(NAME VideoViewportTransformTests'; Text=$cmake }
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
  "HOME-00", "ARTWORK-01", "HOME-02", "LIB-11", "SEARCH-10", "SEARCH-11", "SETTINGS-RESPONSIVE-01", "NETWORK-UI-RESPONSIVE-01", "APP-PLUGIN-DIRS-01", "PLAYLIST-17",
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
if ($requiredAcceptanceIds.Count -ne 38 -or $acceptanceContent -notmatch 'total = \$results\.Count') {
  throw "Windows 11 acceptance checklist/report does not contain all 38 required checks and total count."
}
Write-Host "PASS: Windows 11 acceptance checklist contains all 38 required test IDs."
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
$mediaControllerPath = Join-Path $SourceRoot "src/MediaController.cpp"
$mediaControllerContent = Get-Content $mediaControllerPath -Raw
if ($mediaControllerContent -notmatch '--plugin-path=%1' -or $mediaControllerContent -notmatch 'vlc-plugins' -or $mediaControllerContent -notmatch 'libvlc_new\(5,args\)') {
  throw "Native libVLC startup must bind to the application-local plugins directory."
}
$workflowPath = Join-Path (Split-Path $SourceRoot -Parent) ".github/workflows/native-windows.yml"
$workflowContent = Get-Content $workflowPath -Raw
if ($workflowContent -notmatch 'Stage-VlcPluginAllowlist\.ps1' -or $workflowContent -notmatch 'build/Release/vlc-plugins' -or
    $workflowContent -notmatch 'Stage-VlcRuntimeDlls\.ps1' -or
    $workflowContent.IndexOf('Remove CI-only VLC output plugins before packaging') -lt 0 -or
    $workflowContent.IndexOf('Remove CI-only VLC output plugins before packaging') -gt $workflowContent.IndexOf('Generate dependency inventory and package notices')) {
  throw "Native Windows workflow must stage the candidate, then remove CI-only output plugins before dependency inventory and packaging."
}
Write-Host "PASS: Native VLC plugin path, CI-only outputs and production restaging are wired."
$vlcImportAuditPath = Join-Path $SourceRoot "scripts/Audit-VlcPluginImports.ps1"
$vlcAuditTokens = $null
$vlcAuditParseErrors = $null
[void][System.Management.Automation.Language.Parser]::ParseFile($vlcImportAuditPath, [ref]$vlcAuditTokens, [ref]$vlcAuditParseErrors)
if ($vlcAuditParseErrors.Count -gt 0) { throw "VLC dependency audit script has PowerShell syntax errors: $($vlcAuditParseErrors -join "; ")" }
Write-Host "PASS: VLC dependency audit script parses with PowerShell."
if ($main -match '\b(homeStats|libraryCount|historyCount|favouriteCount)\b') { throw "Home must not add a separate Library/History/Favourites stats row absent from the original HTML Home." }
Write-Host "PASS: Home does not add an extra Library/History/Favourites stats row."
Write-Host "All native feature contract checks passed."
