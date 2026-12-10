# Infinity Player — Native Windows (work in progress)

Initial native Windows scaffold using Qt 6 Widgets and libVLC. No WebView, Electron, Chromium or browser runtime is embedded.

## Build prerequisites
- Windows 10/11 x64
- Visual Studio 2022 C++ workload
- Qt 6.5+ MSVC 2022, Widgets component
- Matching VLC/libVLC SDK and runtime
- CMake 3.21+

Set VLC_SDK to the SDK root containing include/vlc/vlc.h and lib. Configure CMake with CMAKE_PREFIX_PATH pointing to the Qt MSVC installation, then build Release.

## Scaffold functionality
- Native Windows window and child video surface
- Open local media
- Basic play, pause, stop and volume controls
- libVLC media-location API for supported network URLs

## Not implemented or verified
- Original Infinity Player screens and exact visual/interaction parity
- Playlists, IPTV import, profiles, settings, equalizer, visualiser, subtitles and track selectors
- YouTube integration
- HEVC/H.265 availability and GPU hardware decode verification
- Installer, portable package, signing and clean-machine tests

The original web/PWA app remains untouched. This is not a finished native release.