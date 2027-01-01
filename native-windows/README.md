# Infinity Player — Native Windows (work in progress)

Native target: Qt 6 Widgets + C++ + libVLC. No WebView, Electron, Chromium or browser runtime is embedded.

## Build requirements

- Windows 10/11 x64
- Visual Studio 2022 C++ workload
- Qt 6.5+ MSVC 2022 with Widgets, Network, Concurrent, Gui and Multimedia
- Matching VLC/libVLC SDK and runtime with plugins
- CMake 3.21+

Set `QT_ROOT` to the Qt MSVC installation, `VLC_SDK` to the SDK root containing `include\\vlc\\vlc.h` and `lib\\libvlc.lib`, and `VLC_ROOT` to the runtime root containing `libvlc.dll`, `libvlccore.dll` and `plugins\\`.

Run from the repository root in PowerShell 7 (pwsh):

```powershell
.\\native-windows\\scripts\\build-windows.ps1
```

## Implemented native functionality

- Native Qt window and libVLC video output surface; no embedded browser runtime.
- Local media picker and network URL input; play, pause, stop, seek, volume and playback speed.
- Audio, video and subtitle track selection; external subtitle loading.
- Native decoded-PCM 20-band peaking EQ (20 Hz–20 kHz), persistent stereo balance and 4096-sample / 64-bin logarithmic FFT waveform when Qt Multimedia output initializes; the explicitly labelled 10-band libVLC EQ remains the fallback. Seven built-in presets, preamp and up to 32 custom EQ presets persist.
- Video zoom in 0.1x steps, aspect-ratio presets and crop-geometry presets; zoom, aspect ratio and crop selection persist across restarts.
- Separate Settings → Video Decoder tab with independent H.264/AVC and H.265/HEVC Auto or Software-only preferences. libVLC 3 exposes one shared `hw-dec` hardware-decoding switch, so a Software-only selection for either codec conservatively applies to both; Automatic lets supported GPU paths run and falls back when unsupported. Saved preferences initialize the libVLC instance at launch; restart Infinity Player after changing them to guarantee the new global policy. Hardware capability is codec/profile/GPU specific, and NVIDIA GT 710 (GK208/Kepler) requires software HEVC decoding.
- VLC audio spectrum visualizer toggle (runtime/plugin validation on target hardware remains pending).
- Home uses a native, mouse-transparent animated Aurora backdrop behind its content; Full/Subtle/Off motion modes control the animation and custom primary/companion accent colours tint it.
- Native navigation pages for Home, Master Search, Audio, Video, Playlists, Now Playing, Library, Equalizer, Settings, IPTV and Online Video. Home is scrollable and includes a profile-scoped Saved Playlists/mood quick-access rail, side-by-side Daily Mix and Continue cards, a bounded 2×2 local artwork mosaic and a Continue progress bar, profile-scoped per-track play counts with a Most Played rail, vertically stacked Recently Added and Recently Played sections, an Import row (Add File, Add Folder and Audio chalao), the active profile’s registered folder list with a Manage folders entry point, and a separate horizontal playlist-chip rail with Audio/Video type icons and track counts. Daily Mix uses actual play-count ranking before favourites, recent audio and the remaining Library, then shuffles a deduplicated audio-only queue. Audio and Video library pages use responsive native Qt cover/poster grids with local sidecar or embedded ID3 APIC, FLAC PICTURE and MP4/M4A covr artwork, or safe fallback icons; encoded embedded covers are capped at 8 MiB and image decoding is bounded by 8,192-pixel edges and 20 million pixels, with scaled results cached.
- Searchable Library, Recently Played and Favourites manager; Master Search supports All sources/Library/Recently played/Favourites scopes and exclusive All/Audio/Video/Other/Playlists/Artists & Albums pills. Playlists searches saved Audio/Video playlist names in the active profile; double-click or Play loads the queue, while Remove selected asks for confirmation. Artists & Albums reads real local ID3v2, FLAC Vorbis-comment and MP4 text tags on a background worker, groups audio files by artist and album, displays bounded representative sidecar/embedded cover artwork on those group cards, opens a track list and can queue/play the group. The Audio Library also has Tracks/Artists/Albums browse modes with folder filtering, sort and search; both Audio Library and Master Search share one duplicate-safe, case-insensitive grouping helper, with same-name albums separated by artist. Untagged, unsupported and remote items are not assigned synthetic metadata; the tag index is cached per active profile for the session and refreshed when file size or modified time changes. Recursive folder scanning remains capped at 10,000 media files per scan; folder roots are saved per profile and can be manually rescanned or forgotten without deleting indexed media or files.
- Dedicated native navigation pages for Recently Played history and Favourites, with searchable lists and double-click / Play selected actions.
- Profile selector with create/delete controls; media Library, History and Favourites lists include play, favourite-toggle and remove actions.
- Profile manager with create, switch and delete (Default protected); profile-isolated library, history, favourites and playlist JSON stores. Continue Listening/Watching resume state is isolated by profile; legacy shared resume data migrates into Default with existing Default data preserved. Qt unit tests exercise profile key isolation and migration. Profile avatar edits validate the source file (8 MiB, 4096 px edge and 16 MP limits) and save a normalized 512 px PNG atomically; Qt unit tests cover normalization, invalid images and preservation of the previous avatar on failure. Profile bio is capped at 2048 characters. Versioned `.ipprofile` backup export/import creates a new profile without overwriting existing data; it includes library, history, favourites, playlist data, validated custom playlist cover PNGs (bounded to 2 MiB each and 8 MiB total), saved absolute Library folder roots, text metadata and a validated 512 px PNG avatar; folder roots are restored as registrations only (never auto-scanned), and media files themselves are not copied.
- Profile manager and profile editor use named dialogs styled to match the native theme, consistent avatar rows and distinct Create/Use/Edit/Delete actions.
- M3U/M3U8 import with EXTINF titles, group-title, tvg-logo, tvg-id, relative URL resolution, bounded logo downloads and backward-compatible playlist persistence.
- Dedicated Playlists navigation page for profile-scoped Audio/Video collections with type/name filters, Load, Save current queue, confirm replacement of an existing collection, Rename, Delete and export the selected collection as M3U8.
- Saved Audio/Video playlists support user-selected local cover artwork, stored as validated 512 px PNGs with 8 MiB/8192 px/20 MP input limits; covers are profile/type/name scoped and appear on Home and playlist lists, with Set/Reset actions. Named playlists also appear on Home and are preserved by profile backup. M3U export preserves tvg-id; queue reorder, remove, previous/next, repeat, persistent shuffle mode and clear.
- Playlist context menu edits channel name, group, logo URL/local path and `tvg-id`; edits persist to the active profile and refresh channel artwork.
- XMLTV EPG supports local guide files and manual HTTP(S) feed URL import/refresh. Remote downloads have a hard 20-second deadline, a 25 MB response cap and at most five HTTP(S)-only non-downgrade redirects with final-URL validation; embedded credentials/fragments are rejected. Local and remote data share one parser that does not fetch external DTDs, caps internal entity expansion, keeps only bounded current/upcoming programmes and uses strict UTC conversion. Channel matching prioritizes exact case-insensitive `tvg-id`, then a unique normalized display-name match; ambiguous duplicate names remain unmatched. Double-clicking a matched programme opens its channel.
- YouTube single-video resolution and playlist import through a separately launched, checksum-pinned yt-dlp helper with bundled Deno JavaScript runtime. Now Playing has one CC toggle for YouTube caption fetch and embedded online IPTV subtitle tracks; offline subtitle files remain a separate Load subtitle action.
- YouTube resolver requests separate bestvideo and bestaudio HTTP streams where available and passes the audio URL to libVLC as an input slave, with a muxed fallback. CI includes a best-effort split-DASH extraction/input-slave smoke with signed URLs and verbose logs redacted. Real-world DASH A/V playback, sync and caption timing still require Windows 11 acceptance.
- YouTube resolution caps through 2160p/4K and optional English/Hindi caption download; extraction retries and a 60-second hard timeout are bounded, and choosing another media item cancels a pending YouTube resolver. Account/cookie flows are not implemented.
- Local sidecar artwork lookup (same-name `.jpg/.jpeg/.png/.webp`, `cover.jpg`, `folder.jpg`, `front.jpg`) is preferred for browse cards; when absent, embedded ID3 APIC, FLAC PICTURE and MP4/M4A `covr` images are read locally through a bounded parser. Artwork is capped at 8 MiB encoded, 8,192 pixels per edge and 20 million pixels before decode, and scaled thumbnails are cached. Same-name `.lrc`, `.srt`, `.vtt` or `.txt` lyrics are supported. Manual lyrics selection works during local or online playback; LRCLIB search/fetch is also available for the currently playing track. The online client uses HTTPS, sends the user's search phrase to LRCLIB (not the media URL or provider credentials), accepts only the exact `lrclib.net` origin on the standard port, rejects user-info URLs, disables automatic redirects, identifies itself with a User-Agent, enforces a 15-second timeout and 2 MB response cap, validates JSON/status, rejects fractional or out-of-safe-range numeric record IDs, and reports Retry-After responses. Synchronized LRC is preferred; plain text remains untimed. Local LRC/SRT/WebVTT timestamps stay synchronized, UTF-8/BOM input is supported and local files are capped at 2 MB. For current-track metadata, libVLC artwork cache access remains restricted to its canonical cache roots; browse-card embedded artwork is extracted directly from the local media file with the size and image-dimension caps described above. Arbitrary local paths and remote artwork URLs from media tags are ignored.
- Persistent playback bar, compact always-on-top mini-player, searchable XMLTV guide and private libVLC diagnostics log.
- Dark/Light appearance, Full/Reduced/Solid glass surfaces and Aurora Purple/Mint/Rose accent colors.
- Settings navigation now mirrors the original General & Appearance, Music Settings and Profile & Folders tabs, with a native Video Decoder tab added separately. The Music Settings navigation item opens the matching tab; custom accent colour is selectable and persisted. Profile & Folders shows the active display name/bio and links to profile/backup and non-destructive Library folder management. Native startup opens Home. General & Appearance also supports a saved custom background colour and local wallpaper image; wallpaper imports are limited to 20 MB, 8192 px per edge and 20 MP, with a Reset background action.
- Appearance parity now also includes separately persisted primary/companion accent colours and primary/surface background colours, a Full/Subtle/Off motion setting that drives animated seek-wave surfaces and page transitions, and an On/Off locally generated UI tap sound. Wallpaper and custom background colours are cleared by Reset background.
- The colour studio also includes Quick Hue Harmony sliders for coordinated accent pairs and a two-colour Qt gradient background. Profile & Folders adds Remember recent media, a confirmed clear action for history/play counts/favourites, and an app-data size estimate. Clearing activity does not remove Library registrations or source media.
- Music Settings includes a 0–12 dB 60 Hz sub-bass control that augments the first native equalizer band, plus a Preserve Pitch setting that configures VLC audio time-stretch when the application starts; restart after changing that setting.
- The native video surface supports horizontal swipe seeking, left-side vertical brightness, right-side vertical volume, mouse-wheel volume, a transient gesture HUD, double-click fullscreen and Ctrl+Up/Down, M, E and G shortcuts. Brightness is applied through libVLC video adjustment.
- Main and mini-player transport bars expose previous/next and 10-second back/forward controls; mini-player volume is synchronized with the main player and its slider registration is removed safely on close.
- Native video is rendered inside a clipped viewport. The 4-Side Stretch panel independently scales and translates top, bottom, left and right edges from -50.0% to +100.0% in 0.1% increments; zoom and edge preferences persist and Reset restores the defaults. Geometry is isolated in `VideoViewportTransform` and has a dedicated CTest target for zoom, asymmetric edges, clamping and empty viewports.
- Native Screen Mode offers Fit (source/manual aspect), Fill (crop to the current viewport ratio) and Stretch (force the viewport ratio without crop). The selected mode persists; resize/fullscreen updates the target ratio, while explicit Aspect/Crop preferences are retained and used again in Fit mode.
- Persisted stereo balance is available in the decoded-PCM native audio path; the control is disabled with the ten-band libVLC fallback. Overlapping crossfade and true gapless transitions remain unavailable in the current single-player pipeline. Four-edge video stretch is implemented through a clipped viewport with saved per-edge values; full original overlay/drawer states and OS-level PiP parity remain.
- Configurable network/HLS buffering presets: low-latency 2 s, balanced 4 s, stable 8 s.

## Latest CI validation

GitHub Actions [Native Windows CI run #975](https://github.com/avinashnewdev/Infinity-Player/actions/runs/53110621814) passed on the exact PR #66 source head `e12d9827c69efe1b5b10fd4b69c9a28219a90e9b`, subsequently merged to `native-windows` as `4876911e6288ea6c4a824d502c8e27ef08b6b895`. It passed the Qt/MSVC Release build, all 14 CTest targets, CodeQL with 0 findings and 0 high/critical findings, all 361 native source-feature contracts, synthetic HLS/AAC and alternate-audio HLS, HEVC Main/Main10, MP3/FLAC/WAV/MP4 playback smokes, best-effort YouTube extraction, dependency audit generation, installer build/install/launch/uninstall and portable ZIP build/extraction/launch. Latest dependency/licensing audit artifact #18390007893 contains the 242-file manifest and PE import map for 140 VLC modules (620 direct imports, zero unresolved direct imports and zero delay-load imports); 45,320 bytes, artifact SHA-256 `f20b78073d5a54a1616ee2a827952bb558f2019793489b0f14420312954f0c18`, expires 2027-01-15. Signing and public binary artifact uploads were intentionally skipped. Subsequent `native-windows` commits only updated text documentation and did not change the tested C++/workflow source.

The integration also fixes the earlier Windows startup crash: the IPTV proxy was constructed before the shared playlist model existed. The model is now initialized before the proxy and the startup smoke verifies normal installed-app execution.

Authenticode signing and public native artifact uploads remain disabled. Hosted CI cannot prove real provider IPTV audio, live YouTube A/V/caption sync, Bluetooth/USB output, actual GPU HEVC decoding, visual parity on the target Windows 11 PC or legal/patent clearance. The 39-case acceptance harness remains a manual Windows 11 task. CI #975 passed 14/14 CTest targets, all 361 native source-feature contracts and CodeQL with 0 findings; target-PC and legal release gates remain open.

## Remaining work and release blockers

- Finish pixel-level comparison with the original HTML design. The Home, Master Search, Audio/Video, Now Playing, Playlist, Equalizer, Settings, IPTV and Online Video workflows now have native implementations; the remaining work is visual/interaction polish, hover/overlay choreography, exact responsive spacing and the Windows 11 acceptance matrix—not missing top-level screens.
- Test IPTV/HLS on a real Windows 11 device, including alternate audio renditions, reconnect behavior, track selection and audible output.
- Test separate YouTube DASH audio/video playback, synchronization, resolution selection, playlist playback and captions on Windows 11. YouTube availability and extractor compatibility can change upstream.
- CI generates synthetic HEVC Main 8-bit and ffprobe-verified Main10 10-bit samples and exercises VLC software decode for both. Still test known-good files on Windows 11, capture CPU cost and verify the actual GPU hardware decode path separately.
- Validate LRCLIB online lyric search accuracy, timestamp synchronization against real playback positions, and malformed/empty cue handling on Windows 11; online search/fetch is implemented.
- Complete clean-machine Windows 11 install/portable acceptance with actual media playback.
- Complete the Qt, libVLC, VLC plugin, codec, yt-dlp, Deno and Microsoft runtime redistribution review, plus codec patent/territory review.

## Security and release policy

The workflow runs CodeQL with security-extended queries and blocks high/critical findings. The CI job creates installer and portable test packages, but public artifact uploads are gated by the repository variable `ALLOW_NATIVE_TEST_ARTIFACTS=true` and must remain disabled until legal clearance.

**Release status: BLOCKED. Do not publish or distribute the installer or portable ZIP.** The follow-up packaging path stages 138 production plugin candidates through VLC-PLUGIN-ALLOWLIST.json; two dummy output plugins are temporarily included for CI smoke tests and removed before packaging. The candidate is not legally approved: exact plugin/codec licensing and redistribution obligations remain open. See [LICENSING-AUDIT.md](LICENSING-AUDIT.md), [RELEASE-CLEARANCE.md](RELEASE-CLEARANCE.md) and [THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md). CI may expose a separate non-binary dependency manifest, a VLC PE direct/delay-load import dependency map and licensing notices as a 14-day workflow artifact; this artifact is publicly readable with the repository and contains no app binaries. Do not enable native installer/portable uploads until the approved minimal plugin allowlist, source/notices, relinking rights, redistribution permissions and patent review are complete.

For playback troubleshooting, open Settings → Open playback diagnostics log. Redact signed URLs, tokens and provider credentials before sharing logs.

Portable launch uses `Launch-InfinityPlayer.cmd` from the extracted folder. It checks for the Microsoft Visual C++ x64 runtime and installs the bundled signed prerequisite if missing, then launches `InfinityPlayer.exe`.

### Run manual Windows 11 acceptance

On the target Windows 11 PC, run:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\native-windows\scripts\Invoke-Windows11Acceptance.ps1
```

To record a specific installed or portable executable and final installer, pass `-PlayerPath "C:\\path\\InfinityPlayer.exe" -InstallerPath "C:\\path\\InfinityPlayerSetup.exe"` (each path is optional). The script inventories OS build, GPU, audio endpoints and Bluetooth devices, then records 39 named interactive pass/fail/skip checks covering Home/artwork, folders, search/playlists, local audio/EQ, IPTV/HLS, XMLTV/EPG, YouTube sync/CC, lyrics, video controls, HEVC decoder, Bluetooth/USB, profiles, privacy, diagnostics, installer, portable package and Authenticode signing. The report includes player EXE and installer version, SHA-256, Authenticode status and signer subject; a successful HEVC check also captures the GPU/driver/codec/decoder path. It writes a JSON report to Documents. Review the report before sharing; device names and the selected player path are included, while hardware instance IDs are omitted and URLs/common token-like values in failure notes are redacted.

### Capture and compare original/native UI screenshots

For each of the 17 UI areas, save matching PNG screenshots from the original HTML reference and the native app at the same display resolution, DPI, viewport size, scroll position and UI state. Keep the same relative filenames in both folders. Include separate variants for compact layouts and hover states, for example `Home/default.png`, `Home/compact.png`, `Home/hover.png`, `Settings/General.png`, `Settings/Profile.png`, `IPTV/Channels.png`, `IPTV/EPG.png` and `Player/MiniPlayer.png`.

Run the pixel comparison helper:

```powershell
pwsh -NoProfile -File .\native-windows\scripts\Compare-NativeUiParityScreenshots.ps1 `
  -ReferenceDirectory .\parity\reference `
  -NativeDirectory .\parity\native `
  -OutputDirectory .\parity\report
```

It requires same-named PNG pairs with identical dimensions, writes JSON/CSV metrics and per-image difference maps, and reports changed-pixel percentage plus mean absolute RGB error. It does not capture screenshots or automatically align different window sizes; capture both applications consistently first. Pixel differences include font antialiasing and theme/rendering variations, so inspect the diff images and perform human review before changing the UI. No screenshot pair or visual acceptance result is included in CI #975.

The Qt/C++ player implementation and automated build/test pipeline are in place, but the native UI parity matrix and real Windows 11 acceptance still contain open checks. Do not describe the player as release-ready until those checks and the separate licensing clearance are complete.

## UI parity and acceptance tracking

See [UI-PARITY-MATRIX.md](UI-PARITY-MATRIX.md), [ENGINEERING-AUDIT-2027-01-01.md](ENGINEERING-AUDIT-2027-01-01.md) and [NATIVE-CI975-AUDIT-RECONCILIATION.md](NATIVE-CI975-AUDIT-RECONCILIATION.md) for the 17-area source-level comparison and refreshed CI #975 hash/import evidence against the original HTML application. [LICENSING-AUDIT.md](LICENSING-AUDIT.md), [NATIVE-DEPENDENCY-SBOM-DRAFT.spdx.json](NATIVE-DEPENDENCY-SBOM-DRAFT.spdx.json), [VLC-DLL-LICENSE-MAPPING-DRAFT.json](VLC-DLL-LICENSE-MAPPING-DRAFT.json), [RELEASE-LEGAL-OBLIGATIONS-DRAFT.md](RELEASE-LEGAL-OBLIGATIONS-DRAFT.md) and [RELEASE-CLEARANCE.md](RELEASE-CLEARANCE.md) track the separate legal/release gates. This matrix is an audit record; it does not mark incomplete items as complete.

### Master Search

- Master Search can combine or isolate Library, Recently Played and Favourites sources.
- Filter by All, Audio, Video, Other or Playlists. The Playlists chip searches saved Audio/Video playlist names in the active profile; Other remains a separate non-audio/video media filter.
- Sort results by default order, name A–Z or Z–A; empty-state and result counts are shown.
- HTTP/HTTPS media suffixes are parsed from the URL path rather than query parameters, with URL-path case preserved during deduplication.

### Audio and Video folder browsing

- Audio Library and Video Library expose an All folders selector plus each indexed local parent folder.
- HTTP/HTTPS library items are grouped by host under Online streams; selecting a host filters only its entries.
- Both pages support Default order, Name A–Z and Name Z–A sorting. Folder choice is preserved when search text or sorting changes.


## License

The original Infinity Player project code remains proprietary. See [../LICENSE](../LICENSE). Third-party components retain their own licences; this notice does not clear native binary redistribution.

- Native responsive layouts now reflow the Home feature cards and Audio/Video artwork grids on resize; Master Search filter chips remain horizontally reachable at narrow widths.
- IPTV includes a searchable channel browser linked to the shared playback queue and a separate XMLTV guide card. Online Video exposes YouTube playlist import, and synchronized lyrics emphasise the current cue separately from the next cue.

## Native 20-band audio engine (PR #64 and PR #66 merged into native-windows)

PR #64 is merged into `native-windows` as `f7116a1b7c05bf8486e438fe4cb49f55182fd5f0`. Its baseline CI #948 passed the Qt/MSVC Release build, CTest 14/14, CodeQL, 346 source-feature contracts, synthetic HLS/HEVC tests, installer install/launch/uninstall and portable ZIP launch smoke tests.

PR #66 added persistent stereo balance to the native PCM path and separated the twenty EQ controls from a 64-bin logarithmic FFT feed rendered as a smooth gradient waveform. It also added the opt-in iTunes missing-art fallback and matching/safe-response checks. Native Windows CI #975 passed on PR #66 source head `e12d9827c69efe1b5b10fd4b69c9a28219a90e9b` (Release build, CTest 14/14, CodeQL with 0 findings, all 361 contracts, playback/package smoke tests). PR #66 was merged into `native-windows` as `4876911e6288ea6c4a824d502c8e27ef08b6b895`. Signing and public binary upload were skipped, and physical Windows 11 acceptance plus legal release clearance remain open.

If Qt audio output cannot initialize, the player explicitly falls back to the ten actual libVLC bands; the stereo-balance control is disabled on that fallback. Physical Windows 11 testing must still verify Bluetooth/USB routing, latency, audio sync, live spectrum response and visual match with the original HTML.
## VLC plugin staging candidate

The local build script and CI use Stage-VlcRuntimeDlls.ps1 with VLC-RUNTIME-DLL-ALLOWLIST.json (four root DLL candidates) and Stage-VlcPluginAllowlist.ps1 with VLC-PLUGIN-ALLOWLIST.json (138 production plugin candidates). The staging report records exact DLL paths, file versions, byte sizes and SHA-256 values. CI-only dummy output plugins are used only during smoke tests and removed before the final installer/portable build. This is an engineering candidate, not a licence grant or approval to redistribute. Read VLC-PLUGIN-ALLOWLIST.md, LICENSING-AUDIT.md and RELEASE-CLEARANCE.md before changing the runtime set or publishing binaries.

Qt deployment uses `windeployqt --plugindir` to populate the app-local `plugins/` directory with detected Release runtime plugins; it no longer copies the entire Qt SDK plugin tree. VLC modules are isolated under `vlc-plugins/`, and libVLC is started with the explicit app-local `--plugin-path` set to that separate directory. See [QT-RUNTIME-PRUNING-REVIEW.md](QT-RUNTIME-PRUNING-REVIEW.md) for the CI #975 evidence and pending clean-build validation.


### Current audit and release state

- PR #65 is merged into `native-windows` as `aa88cafd986949330eae3d41e55b684e52820e23`; its audit/SBOM draft set is included in the PR #66 merge.
- The engineering audit covers all 17 source-level UI areas. Visual pixel parity and physical Windows 11 acceptance remain open.
- The `native-windows` branch now carries 361 named source-feature contracts and a 39-case Windows 11 acceptance harness. PR #66 passed latest CI #975: Qt/MSVC Release build, CTest 14/14, CodeQL with 0 findings, all 361 contracts, synthetic playback smoke tests, dependency audit, installer and portable launch smoke tests. Manual Windows 11 acceptance and legal release gates remain open.
- Release status remains BLOCKED. The SPDX aggregate and per-DLL legal conclusions remain drafts; CI #975 staging SHA-256/size/version evidence is now recorded for all 142 VLC candidate DLLs, but this is not legal clearance or final installer/portable package hash reconciliation.
