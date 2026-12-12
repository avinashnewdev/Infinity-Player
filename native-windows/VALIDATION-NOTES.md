# Native Windows validation notes

This branch is a CI validation snapshot for the current native Windows work.

- Target: Windows 11 x64
- UI/runtime: Qt 6 Widgets + C++ + libVLC 3.0.24
- Build: CMake + Visual Studio 2022
- Current controls: playback, audio/video/subtitle tracks, external subtitles, speed, equalizer, zoom, aspect ratio and crop geometry
- Current collections: profile-specific playlists, library, recent history and favourites
- Playlist import: M3U/M3U8; HLS manifests are retained as a single stream entry
- Playlist export: M3U

A successful CI compile/package is not a substitute for real Windows 11 playback testing. IPTV/HLS audio, GPU HEVC decoding, visualizer behaviour, and clean-machine installation remain manual validation gates.
