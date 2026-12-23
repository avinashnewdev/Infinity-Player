# Infinity Player — Native Windows Port

## Non-negotiable requirements

- Preserve the original Infinity Player visual identity and supported workflows.
- No WebView, Chromium, Electron or embedded browser in the Windows app.
- Keep the original web/PWA main branch unchanged.
- Target Windows 11 x64 using Qt 6 Widgets + C++ + libVLC.
- Do not publish native binaries until third-party licensing and codec patent questions are cleared.
- A private TXT completion report is due only after real implementation and testing are complete.

## Audit findings from the original app

The original HTML application contains Home, Master Search, Audio, Video, Now Playing, Equalizer, Settings, IPTV, Online Video, a library sidebar, a recent-played rail, a mini-player, profile dialogs, playlists, folder imports, lyrics, custom visual effects and video zoom/stretch controls.

Its browser implementation uses HTML media APIs, HLS.js and a YouTube iframe path. Those browser-specific pieces cannot be copied directly into a no-WebView native app. The YouTube iframe route is intentionally not embedded in the native target.

## Implemented on native-windows

- Qt 6 Widgets / C++ native Windows shell, CMake build and libVLC media controller.
- Native left navigation pages: Home, Search, Audio, Video, Now Playing, Library, Equalizer, Settings, IPTV and Online Video.
- Native local-file and supported network playback with play/pause/stop, seek, volume, fullscreen and playback speed.
- Audio/video/subtitle track selection, external subtitle loading and track-menu refresh when libVLC reports elementary-stream add/remove events.
- libVLC 10-band equalizer with enable/disable, reset, persistent preamp/band settings and up to 32 saved custom presets storing preamp plus all bands.
- VLC spectrum visualizer option for subsequent media.
- Video zoom, aspect-ratio and crop-geometry controls.
- A clipped native video viewport with saved 0.1%-precision independent Top/Bottom/Left/Right stretch controls, persistent zoom and a one-click reset; swipe gestures operate in viewport coordinates even when the video is overscanned. The geometry is a pure tested helper with its own CTest target.
- Persistent Fit/Fill/Stretch display modes: Fit keeps the source or user's manual aspect/crop; Fill crops to the viewport aspect ratio; Stretch forces that ratio without crop. Screen mode is reapplied on viewport resize/fullscreen and when opening media.
- Persistent Dark/Light theme setting, glass surface intensity (full/reduced/solid) and Aurora Purple/Mint/Rose accent selection.
- Dual-colour appearance studio with separately persisted primary/companion accent colours and primary/surface background colours; validated local wallpaper import; Full/Subtle/Off animated waveform seek and page-fade modes; optional locally generated UI click sound.
- Quick Hue Harmony sliders create saved accent pairs and a two-colour background gradient; Profile & Folders includes a per-profile Remember recent preference, safe clearing of history/play counts/favourites, and an app-data usage estimate. Source media is never deleted by activity clearing.
- Native 60 Hz sub-bass boost (0–12 dB) layered onto the first libVLC equalizer band, plus saved Preserve Pitch configuration through VLC audio time-stretch at instance startup.
- Native player gestures: horizontal seek, left-side brightness, right-side volume, wheel volume, transient HUD, double-click fullscreen and volume/mute/brightness keyboard shortcuts.
- Native main and mini-player transport bars expose Previous/Next and 10-second seek controls; mini-player volume shares the synchronized master volume control.
- Automatic hardware decode or software-only decode mode selection for subsequently opened media. The selected mode is not proof of the actual GPU path.
- Searchable Media Library, Recently Played and Favourites management with add/remove/clear actions, plus recursive folder indexing capped at 10,000 media files per scan.
- Profile manager: a named, themed native modal lists consistent avatar rows and exposes distinct Create/Use/Edit/Delete actions; the editor uses a matching themed dialog. Create, switch and delete remain profile-scoped; Default is protected. Library, history, favourites and playlists are isolated by profile. Versioned profile backup export/import restores library, history, favourites, playlist data, text metadata and a validated PNG avatar into a new profile without overwriting an existing one.
- Migration of the earlier shared library JSON into the Default profile.
- Persistent playlist dock, local M3U/M3U8 import, remote HTTP(S) M3U/M3U8 import, EXTINF channel names, relative URL resolution, HLS manifest entries, saved Audio/Video playlists with create/load/rename/delete, add/remove, drag-and-drop reorder, previous/next, repeat, persistent shuffle mode, automatic next-track and M3U export.
- Remote playlist import has a transfer timeout, response-size limit and rejects remote playlist references to local file URLs; the Network Manager is initialized and imported entries are shown in the visible Now Playing playlist dock.
- IPTV EXTINF title/group-title/tvg-logo metadata is preserved in profile playlist storage, with bounded logo downloads and backward compatibility for earlier URL-only playlist JSON.
- XMLTV EPG supports local files and manual HTTP(S) feed import/refresh through one shared parser. Remote downloads enforce a hard 20-second deadline, a 25 MB response cap and at most five redirects, reject URL credentials/fragments, and validate final HTTP(S) URLs without allowing HTTPS downgrade. External DTDs are not fetched, internal entity expansion is capped, channels/programmes are bounded, and timestamps use the strict UTC helper; parser regression tests cover offsets, malformed XML, DTD behavior, entity limits and document size.
- YouTube single-video URLs and flat playlist URLs are resolved through a separate yt-dlp process with a pinned binary and bundled Deno JavaScript runtime; no WebView/Electron is embedded.
- Configurable network/live buffering presets (2/4/8 seconds) are persisted and applied to subsequently opened network streams.
- Home includes a native, transparent animated Aurora backdrop behind its content; Full/Subtle/Off motion preference controls animation cadence, and primary/companion accent colours tint the backdrop. The Windows 11 visual contrast and performance check remains in TEST-MATRIX.md.
- Native Home uses the time-aware greeting and has a Saved Playlists header with New Playlist action plus one horizontal single-click rail for profile-scoped playlists, Create Playlist and mood-to-EQ shortcuts. Most Played is followed by vertically stacked Recently Added and Recently Played sections; the original Import actions and a separate horizontal profile-scoped saved-playlist chip rail with Audio/Video type icons and track counts are placed below them. Continue displays a proportional saved-playback progress bar beside bounded resume artwork.
- Native Home Daily Mix card includes a dynamic 2×2 local artwork mosaic, ordered from Most Played, Favourites, History and Library with duplicate removal and bounded decode budget; artwork lookup prefers safe sidecar images then extracts embedded ID3 APIC, FLAC PICTURE or MP4 covr covers within 8 MiB encoded-image, 8,192-edge and 20-million-pixel limits. Continue card shows saved media title, a visual progress bar and local resume artwork.
- The native shell uses the original Infinity Player SVG logo, rounded translucent glass-inspired Qt theme, persistent playback bar, and five-second fullscreen control/cursor auto-hide; the Windows executable is built with the GUI subsystem and CI verifies the PE subsystem value.
- Network/live stream caching and generic libVLC stream error reporting.
- Windows GitHub Actions build, Qt/libVLC deployment, portable ZIP, Inno Setup installer and runtime dependency SHA-256 manifest; public artifact upload is gated until the dependency licensing audit is cleared.
- Local same-name `.lrc`, `.srt`, `.vtt` and `.txt` lyrics; a manual picker; and LRCLIB online search/fetch for the current track. The online client uses HTTPS, a descriptive User-Agent, bounded requests/responses, response validation and Retry-After messaging. Synchronized LRC is preferred; plain text remains untimed. Local parser and online-client Qt regression tests are registered.
- Third-party notices and a manual test matrix are included in the package.

## Remaining implementation work

1. **Visual parity:** native UI now includes the first native settings studio, animated wave seek surfaces, motion levels, click sound, dual-colour theme controls, main player swipe gestures, a top-of-Home horizontal Saved Playlists chip row, and a dynamic 2×2 Daily Mix sidecar-artwork mosaic. It is still not pixel-perfect: the original combined saved-playlist/mood chip composition, full artwork sourcing/mosaic layout, exact responsive spacing, aurora background motion, richer hover choreography, full overlay/drawer states, OS-level PiP and remaining profile/folder dialog styling still need visual acceptance on Windows 11. Four-edge stretch is implemented but still needs clipping/alignment acceptance on Windows 11.
2. **Library/Profiles:** cancellable background folder indexing and versioned profile backup export/import are implemented; profile-specific preferences and complete embedded artwork/metadata management remain.
3. **IPTV/HLS:** Local and remote XMLTV ingestion, bounded feed parsing and exact tvg-id/unique-name matching are implemented; actual provider feed correctness, local timezone display and guide-to-channel playback still require Windows 11 validation. Bounded HLS reconnect retries and libVLC elementary-stream add/remove track refresh are implemented. CI generates and plays a two-language alternate-audio HLS master playlist; real provider audio, audible rendition switching, timing and reconnect recovery still require Windows 11 validation.
4. **Audio/visualizer:** sub-bass and pitch-preservation controls are implemented; verify sub-bass level, speech/music pitch at all playback rates, spectrum module and audio output against real local/network audio. Stereo balance, overlapping crossfade and true gapless playback remain unsupported by this single-player pipeline.
5. **Video controls:** verify zoom, crop, aspect ratio, fullscreen and remaining original player functions on target hardware.
6. **Online video:** separate bestvideo/bestaudio DASH resolution with libVLC input-slave merge, a muxed fallback, resolution caps through 2160p/4K, optional English/Hindi VTT caption download, playlist import and bounded resolver timeout/cancellation are implemented. A best-effort CI probe attempts separate HTTP(S) DASH extraction and libVLC input-slave playback with signed URLs/logs redacted. Remaining work is real Windows 11 A/V sync, quality and caption timing acceptance plus handling upstream extractor changes. The external yt-dlp/Deno runtime is not an official YouTube API integration; licensing obligations are tracked in LICENSING-AUDIT.md.
7. **Lyrics acceptance:** validate LRCLIB search, correct recording selection, synchronized LRC at real playback positions, plain-text fallback, instrumental/no-match responses and provider rate limits on Windows 11; compare cue edge cases with the original HTML player.
8. **HEVC:** CI generates synthetic HEVC Main 8-bit and ffprobe-validated Main10 10-bit samples and exercises both through VLC with hardware acceleration disabled. Still test known-good files in software-only and automatic hardware modes on Windows 11; record GPU, driver, bit depth, chroma format and actual decoder path.
9. **Windows 11:** install the final installer on a clean Windows 11 x64 machine, launch it, play local and network media, verify uninstall and test the portable ZIP from a non-admin folder.
10. **Licensing:** use the exact runtime SHA-256 manifest and the new dumpbin-generated VLC PE import map to build a dependency-aware plugin allowlist. The import map covers direct PE imports only; resolve delay-load/runtime LoadLibrary dependencies and attach exact plugin source/licence evidence before excluding or retaining modules. Follow LICENSING-AUDIT.md, and review Qt/libVLC/yt-dlp/MSVC obligations plus H.264/HEVC/AAC patent questions by distribution territory.
11. **Release:** only after all above gates pass, create signed release packages and the private TXT completion report.

## Acceptance criteria

- No browser runtime; original main branch unchanged.
- Original screens and supported workflows visually and functionally matched without silent feature removal.
- IPTV audio, multi-track selection, subtitles, equalizer and fullscreen tested with real streams.
- HEVC software and hardware decode paths verified and recorded.
- Installer and portable ZIP launch on a clean Windows 11 x64 machine.
- Exact dependency licences, source offers/relinking rights and codec patent review completed.

## Current status

The native project now has a broader working UI shell, profile-aware library/playlist storage, remote M3U import, HLS track event handling, software/hardware decode selection and package automation. Earlier expanded source snapshots compiled and reached package creation; the current feature branch has a 12-target CTest suite (12/12 passed in run #50985419200). The post-merge Run #716 passed on the PR #53 head; the follow-up PR #56 adds Home Aurora motion, themed profile/saved-playlist dialogs, delay-load PE imports and a 34-case Windows 11 acceptance harness with player EXE hash/signature evidence, and requires its own fresh final-head CI run. CI includes CodeQL C++ analysis, but no current Windows 11 hardware acceptance run has been completed. The interactive acceptance harness now contains 34 named checks, requires both Authenticode signatures to be Valid before SIGN-01 can pass, and records player EXE/installer version/hash/signature plus GPU/driver/decoder details when HEVC passes; run it on a real Windows 11 target PC before marking manual acceptance complete. Artifact upload remains gated until licensing clearance. This is not yet a completed native conversion or a cleared public release.

See:
- README.md — implemented feature overview and current limitations.
- TEST-MATRIX.md — manual HLS, IPTV, HEVC and Windows 11 acceptance tests.
- THIRD-PARTY-NOTICES.md — current dependency licensing blockers.
