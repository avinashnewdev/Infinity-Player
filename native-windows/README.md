# Infinity Player — Native Windows (work in progress)

Native target: Qt 6 Widgets + C++ + libVLC. No WebView, Electron, Chromium or browser runtime is embedded.

## Prerequisites
- Windows 10/11 x64
- Visual Studio 2022 C++ workload
- Qt 6.5+ MSVC 2022 with Widgets
- Matching VLC/libVLC SDK and runtime with plugins
- CMake 3.21+

Set QT_ROOT to the Qt MSVC installation, VLC_SDK to the SDK root containing include\vlc\vlc.h and lib\libvlc.lib, and VLC_ROOT to the runtime root containing libvlc.dll, libvlccore.dll and plugins\.

Run from repository root in PowerShell:
    .\native-windows\scripts\build-windows.ps1

A Windows GitHub Actions workflow builds this branch, runs CodeQL C++ security analysis, deploys Qt/libVLC runtime files, creates a portable ZIP and an Inno Setup installer, then performs a silent install/launch/uninstall smoke test on the Windows runner. Artifact uploads are deliberately gated by the repository variable `ALLOW_NATIVE_TEST_ARTIFACTS=true` and remain disabled until the third-party licensing audit is cleared. A green build alone does not prove Windows 11 playback.

## Scaffold functionality
- Native window and video output surface
- Local file picker and network URL input
- Play, pause, stop, seek and volume
- Audio/video/subtitle track selection
- External subtitle loading
- Playback speed presets and fullscreen
- Native 10-band audio equalizer with persistent band/enable settings
- Native video zoom (automatic/1x–4x), aspect-ratio presets and crop-geometry presets
- Selectable automatic hardware decode or software-only decode mode (change applies to subsequently opened media)
- VLC audio spectrum visualizer toggle (applies to subsequent media; runtime/plugin validation pending)
- Native left navigation with Home, Master Search, Audio, Video, Now Playing, Library, Equalizer, Settings, IPTV and Online Video pages
- Searchable Library, Recently Played and Favourites manager with add/remove/clear actions, plus recursive folder scanning (up to 10,000 media files per scan)
- Profile manager with create, switch and delete (Default protected); profile-isolated library, history, favourites and playlist JSON stores
- Remote M3U/M3U8 URL import with EXTINF channel names, group-title, tvg-logo, relative URL resolution, bounded logo thumbnails and backward-compatible playlist persistence; imported channels are shown in the Now Playing playlist dock
- Native YouTube single-video URL resolution and flat playlist import through the separately launched, checksum-pinned yt-dlp helper with bundled Deno JavaScript runtime; selected video streams are handed to libVLC without WebView/Electron
- IPTV/Online Video navigation returns to the visible playback surface when a stream is opened, with explicit Show Channels / Show Playlist actions
- Persistent Dark/Light appearance selection, Full/Reduced/Solid glass surfaces and Aurora Purple/Mint/Rose accent colors
- Configurable network/HLS buffering presets: low-latency 2 s, balanced 4 s, stable 8 s
- Persistent playlist dock with local media and M3U/M3U8 file or URL import, EXTINF titles, relative URL resolution, HLS manifest entries, add/remove, double-click playback, drag-and-drop playlist reordering, previous/next navigation, automatic next-track advance, repeat-playlist option, clear playlist action, M3U export, profile-specific JSON persistence and saved window/dock layout and keyboard shortcuts (Ctrl+O, Ctrl+L, Space, F, Ctrl+P)

Codec/protocol availability depends on the exact VLC runtime and plugins. Automatic hardware decode is requested; HEVC support and the actual GPU decoder have not yet been verified.

## Not release-complete
The Windows executable is explicitly built with the GUI subsystem so it does not require a Command Prompt window. The native app now includes a persistent playback bar across all pages, a compact always-on-top mini-player, searchable XMLTV current/upcoming guide and a private libVLC diagnostics log. The original Infinity Player UI is only partially ported; exact visual parity, the complete settings/profile experience, advanced playlist editing, artwork, lyrics and several original animations remain outstanding. IPTV local/remote M3U import and HLS URL playback controls are present, but provider-specific HLS audio must be tested on a real Windows 11 PC. Audio track menus refresh on libVLC elementary-stream add/remove events and network streams default to a configurable 4-second cache (2/4/8-second presets); this is diagnostic support, not proof that every stream has audio. YouTube single-video and flat playlist links are resolved through the separately launched yt-dlp helper with bundled Deno. Optional English/Hindi subtitles can be fetched separately without downloading the video; account/cookie flows and separate video/audio DASH merging are not yet implemented, and quality selection applies to available muxed formats. YouTube availability and extractor compatibility can change upstream. HEVC software/GPU decoding and clean-machine installation remain unverified; use Settings → Video decoding to select software-only or automatic hardware mode for comparison. CI builds the portable ZIP and Inno Setup packages, but artifact uploads are gated and redistribution is blocked pending the Qt/libVLC/plugin/codec/helper audit in THIRD-PARTY-NOTICES.md.

Do not represent this scaffold as a completed native conversion.


Playback diagnostics: libVLC warnings/errors are written to a private local log, available from Settings → Open playback diagnostics log. The app retries audio/video/subtitle track discovery for several seconds after opening streams to accommodate delayed HLS renditions.


Portable launch: use `Launch-InfinityPlayer.cmd` from the extracted folder. It checks the Microsoft Visual C++ x64 runtime and installs the signed bundled prerequisite if missing, then launches `InfinityPlayer.exe`.
