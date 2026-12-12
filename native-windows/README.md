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

A Windows GitHub Actions workflow builds this branch, deploys Qt/libVLC runtime files, creates `InfinityPlayer-portable-x64.zip`, builds `InfinityPlayer-Setup-x64.exe` with Inno Setup, and uploads the output as a CI artifact. These packages are only considered usable after the workflow succeeds and a Windows 11 install/playback test is completed.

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
- Searchable Library, Recently Played and Favourites manager with add/remove/clear actions
- Profile manager with create, switch and delete (Default protected); profile-isolated library, history, favourites and playlist JSON stores
- Remote M3U/M3U8 URL import with EXTINF channel names and relative URL resolution; HLS manifests retained as stream entries
- Persistent Dark/Light appearance selection
- Persistent playlist dock with local media and M3U/M3U8 file or URL import, EXTINF titles, relative URL resolution, HLS manifest entries, add/remove, double-click playback, previous/next navigation, automatic next-track advance, repeat-playlist option, clear playlist action, M3U export, profile-specific JSON persistence and saved window/dock layout and keyboard shortcuts (Ctrl+O, Ctrl+L, Space, F, Ctrl+P)

Codec/protocol availability depends on the exact VLC runtime and plugins. Automatic hardware decode is requested; HEVC support and the actual GPU decoder have not yet been verified.

## Not release-complete
The original Infinity Player UI is only partially ported; exact visual parity, the complete settings/profile experience, full playlist editing/reordering, folder scanning, artwork, lyrics and several original animations remain outstanding. IPTV local/remote M3U import and HLS URL playback controls are present, but provider-specific HLS audio must be tested on a real Windows 11 PC. Audio track menus refresh on libVLC elementary-stream add/remove events and network streams use a 2-second cache; this is diagnostic support, not proof that every stream has audio. YouTube iframe playback is incompatible with no-WebView; native YouTube playback is not implemented. HEVC software/GPU decoding and clean-machine installation remain unverified; use Settings → Video decoding to select software-only or automatic hardware mode for comparison. CI now creates portable ZIP and Inno Setup packages, but redistribution is blocked pending the Qt/libVLC/plugin/codec audit in THIRD-PARTY-NOTICES.md.

Do not represent this scaffold as a completed native conversion.
