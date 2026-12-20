# Infinity Player — Native Windows (work in progress)

Native target: Qt 6 Widgets + C++ + libVLC. No WebView, Electron, Chromium or browser runtime is embedded.

## Build requirements

- Windows 10/11 x64
- Visual Studio 2022 C++ workload
- Qt 6.5+ MSVC 2022 with Widgets and Network
- Matching VLC/libVLC SDK and runtime with plugins
- CMake 3.21+

Set `QT_ROOT` to the Qt MSVC installation, `VLC_SDK` to the SDK root containing `include\\vlc\\vlc.h` and `lib\\libvlc.lib`, and `VLC_ROOT` to the runtime root containing `libvlc.dll`, `libvlccore.dll` and `plugins\\`.

Run from the repository root in PowerShell:

```powershell
.\\native-windows\\scripts\\build-windows.ps1
```

## Implemented native functionality

- Native Qt window and libVLC video output surface; no embedded browser runtime.
- Local media picker and network URL input; play, pause, stop, seek, volume and playback speed.
- Audio, video and subtitle track selection; external subtitle loading.
- Native 10-band audio equalizer with persistent band/enable settings, seven built-in presets, persistent preamp and up to 32 saved custom EQ presets (including preamp values).
- Video zoom in 0.1x steps, aspect-ratio presets and crop-geometry presets; zoom, aspect ratio and crop selection persist across restarts.
- Automatic hardware decode request or software-only decode mode (applies to subsequently opened media).
- VLC audio spectrum visualizer toggle (runtime/plugin validation on target hardware remains pending).
- Native navigation pages for Home, Master Search, Audio, Video, Playlists, Now Playing, Library, Equalizer, Settings, IPTV and Online Video. Home shows bounded local sidecar artwork on recent media and saved-playlist rows. Home includes nine mood-to-EQ shortcuts, a randomized Daily Mix built from audio tracks in Favourites, History and Library, and a Continue Listening/Watching tile that resumes the last saved media position after restart.
- Searchable Library, Recently Played and Favourites manager; Master Search now supports All sources/Library/Recently played/Favourites scopes, pill-style All/Audio/Video/Other/Playlists filters, case-insensitive title/full-path matching, de-duplication, result counts, clear search and a no-results state. Playlists searches saved Audio/Video lists in the active profile and supports loading or deleting a selected list. Artists & Albums grouping remains pending because the native Library has not yet indexed full tag metadata. Recursive folder scanning is capped at 10,000 media files per scan; folder roots are saved per profile and can be manually rescanned or forgotten without deleting indexed media or files.
- Dedicated native navigation pages for Recently Played history and Favourites, with searchable lists and double-click / Play selected actions.
- Profile selector with create/delete controls; media Library, History and Favourites lists include play, favourite-toggle and remove actions.
- Profile manager with create, switch and delete (Default protected); profile-isolated library, history, favourites and playlist JSON stores. Continue Listening/Watching resume state is isolated by profile; legacy shared resume data migrates into Default with existing Default data preserved. Qt unit tests exercise profile key isolation and migration. Profile avatar edits validate the source file (8 MiB, 4096 px edge and 16 MP limits) and save a normalized 512 px PNG atomically; Qt unit tests cover normalization, invalid images and preservation of the previous avatar on failure. Profile bio is capped at 2048 characters. Versioned `.ipprofile` backup export/import creates a new profile without overwriting existing data; it includes library, history, favourites, playlist data, saved absolute Library folder roots, text metadata and a validated 512 px PNG avatar; folder roots are restored as registrations only (never auto-scanned), and media files themselves are not copied.
- M3U/M3U8 import with EXTINF titles, group-title, tvg-logo, tvg-id, relative URL resolution, bounded logo downloads and backward-compatible playlist persistence.
- Dedicated Playlists navigation page for profile-scoped Audio/Video collections with type/name filters, Load, Save current queue, confirm replacement of an existing collection, Rename, Delete and export the selected collection as M3U8. Named playlists also appear on Home and are preserved by profile backup. M3U export preserves tvg-id; queue reorder, remove, previous/next, repeat, persistent shuffle mode and clear.
- Playlist context menu edits channel name, group, logo URL/local path and `tvg-id`; edits persist to the active profile and refresh channel artwork.
- XMLTV current/upcoming guide maps programme channel IDs to M3U tvg-id values first, then uses normalized display-name matching only when the playlist name is unique; ambiguous duplicate names are left unmatched. XMLTV timestamps use a strict UTC parser for optional signed HHMM offsets; invalid calendar dates, out-of-range offsets and trailing garbage are rejected by dedicated Qt regression tests. Double-clicking a matched programme opens its channel.
- YouTube single-video resolution and playlist import through a separately launched, checksum-pinned yt-dlp helper with bundled Deno JavaScript runtime.
- YouTube resolver requests separate bestvideo and bestaudio HTTP streams where available and passes the audio URL to libVLC as an input slave. A muxed fallback is retained. This path is implemented but real-world DASH A/V playback and synchronization have not yet been verified on a Windows 11 device.
- YouTube resolution caps through 2160p/4K and optional English/Hindi caption download; extraction retries and a 60-second hard timeout are bounded, and choosing another media item cancels a pending YouTube resolver. Account/cookie flows are not implemented.
- Local sidecar artwork lookup (same-name image, cover.jpg, folder.jpg, front.jpg) and same-name `.lrc`, `.srt`, `.vtt` or `.txt` lyrics. Manual lyrics selection works during local or online playback; LRCLIB search/fetch is also available for the currently playing track. The online client uses HTTPS, sends the user's search phrase to LRCLIB (not the media URL or provider credentials), identifies itself with a User-Agent, enforces a 15-second timeout and 2 MB response cap, validates JSON/status, and reports Retry-After responses. Synchronized LRC is preferred; plain text remains untimed. Local LRC/SRT/WebVTT timestamps stay synchronized, UTF-8/BOM input is supported and local files are capped at 2 MB. When no sidecar exists, local embedded cover metadata is parsed through libVLC and loaded only when its canonical path is inside the VLC artwork cache roots, using bounded image decoding; arbitrary local paths and remote artwork URLs from media tags are ignored.
- Persistent playback bar, compact always-on-top mini-player, searchable XMLTV guide and private libVLC diagnostics log.
- Dark/Light appearance, Full/Reduced/Solid glass surfaces and Aurora Purple/Mint/Rose accent colors.
- Configurable network/HLS buffering presets: low-latency 2 s, balanced 4 s, stable 8 s.

## Latest CI validation

The latest integrated native baseline includes nine registered CTest targets, including profile-folder, multi-format lyrics, strict XMLTV time parsing, diagnostic redaction and the LRCLIB online-lyrics client. The online-lyrics feature branch passed its Windows Release build and all nine CTest targets. CI also performs CodeQL, native feature-contract checks, synthetic HLS/AAC and HEVC software-decode smoke tests, resolver/runtime verification and installer/portable launch smoke tests. These checks run on GitHub-hosted Windows Server 2022; they are not Windows 11 hardware acceptance.

Subsequent Home/Audio/Video visual parity, Master Search chip styling and alternate-audio HLS CI coverage are tracked in their own pull requests and must pass their current CI runs before merge. A successful CI build does not prove audible audio output, real IPTV provider behaviour, real YouTube DASH/caption synchronization, Bluetooth/USB hotplug routing or actual GPU decoding.

The workflow has optional Authenticode signing for the executable and installer. Signing remains skipped until a trusted code-signing certificate and its protected repository secrets are configured. Installer and portable ZIP upload remains disabled by the release gate; no downloadable native Windows binary has been published. The current release gate is blocked by third-party redistribution and codec patent review; see `LICENSING-AUDIT.md`.

## Remaining work and release blockers

- Complete original UI parity: Home artwork/hero details, artist/album metadata indexing, grouped Search results, Now Playing layout, settings/profile dialogs and original visual effects.
- Validate IPTV/HLS on a real Windows 11 device, including audible audio, two or more alternate audio renditions, subtitles, reconnect recovery and channel changes.
- Validate separate YouTube DASH audio/video synchronization, quality selection, playlist playback and caption timing on Windows 11. The resolver and audio-slave merge are implemented; real-world acceptance remains pending.
- Validate LRCLIB search and synchronized lyric timing against real playback, plain-text fallback and provider rate-limit/error cases on Windows 11.
- Test HEVC Main/Main10 software decoding and actual GPU hardware decoding separately; record GPU, driver, profile, bit depth, chroma format and decoder path.
- Verify Bluetooth/USB output selection and hotplug recovery with physical Windows audio devices.
- Complete clean-machine Windows 11 installer and portable acceptance with actual local and network media playback.
- Complete the exact dependency/plugin allowlist, Qt/libVLC/yt-dlp source and notice/relink obligations, MSVC REDIST review and territory-specific H.264/HEVC/AAC patent review before signing or publishing binaries.

## Security and release policy

The workflow runs CodeQL with security-extended queries and blocks high/critical findings. The CI job creates installer and portable test packages, but public artifact uploads are gated by the repository variable `ALLOW_NATIVE_TEST_ARTIFACTS=true`.

**Release status: BLOCKED. Do not publish or distribute the installer or portable ZIP.** The current workflow copies the complete VLC plugins directory; the exact plugin/codec licensing and redistribution obligations have not been cleared. See [RELEASE-CLEARANCE.md](RELEASE-CLEARANCE.md) and [THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md). Do not enable artifact uploads until the approved minimal plugin allowlist, source/notices, relinking rights, redistribution permissions and patent review are complete.

For playback troubleshooting, open Settings → Open playback diagnostics log. Redact signed URLs, tokens and provider credentials before sharing logs.

Portable launch uses `Launch-InfinityPlayer.cmd` from the extracted folder. It checks for the Microsoft Visual C++ x64 runtime and installs the bundled signed prerequisite if missing, then launches `InfinityPlayer.exe`.

Do not represent this scaffold as a completed native conversion or release-ready player.

## UI parity and acceptance tracking

See [UI-PARITY-MATRIX.md](UI-PARITY-MATRIX.md) for the screen-by-screen comparison against the original HTML application and the remaining Windows 11, playback, GPU and release acceptance gates. This matrix is an audit record; it does not mark incomplete items as complete.

### Master Search

- Master Search can combine or isolate Library, Recently Played and Favourites sources.
- Filter by All media, Audio, Video or Other/playlists; search matches case-insensitive file names and full paths.
- Sort results by default order, name A–Z or Z–A; empty-state and result counts are shown.
- HTTP/HTTPS media suffixes are parsed from the URL path rather than query parameters, with URL-path case preserved during deduplication.

### Audio and Video folder browsing

- Audio Library and Video Library expose an All folders selector plus each indexed local parent folder.
- HTTP/HTTPS library items are grouped by host under Online streams; selecting a host filters only its entries.
- Both pages support Default order, Name A–Z and Name Z–A sorting. Folder choice is preserved when search text or sorting changes.
