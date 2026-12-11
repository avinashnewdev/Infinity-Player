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

A Windows GitHub Actions workflow also builds this branch and uploads a CI artifact after a successful build.

## Scaffold functionality
- Native window and video output surface
- Local file picker and network URL input
- Play, pause, stop, seek and volume
- Audio/video/subtitle track selection
- External subtitle loading
- Playback speed presets and fullscreen
- Native 10-band audio equalizer with persistent band/enable settings
- Persistent playlist dock with local media and M3U/M3U8 import, EXTINF titles, HLS manifest entries, add/remove, double-click playback, previous/next navigation, automatic next-track advance, repeat-playlist option, clear playlist action, JSON persistence and saved window/dock layout and keyboard shortcuts (Ctrl+O, Ctrl+L, Space, F, Ctrl+P)

Codec/protocol availability depends on the exact VLC runtime and plugins. Automatic hardware decode is requested; HEVC support and the actual GPU decoder have not yet been verified.

## Not release-complete
The original Infinity Player UI has not yet been fully ported or visually matched. The playlist dock is an initial local-file implementation; full playlist formats/import/export, library indexing, profiles and the complete settings UI are not implemented. IPTV management and visualiser are also outstanding. Equalizer UI is implemented but still needs real-device audio validation. YouTube iframe is incompatible with no-WebView; no unsupported extractor is bundled. HEVC tests, installer/portable packaging, signing, clean-machine testing and licensing review remain outstanding.

Do not represent this scaffold as a completed native conversion.
